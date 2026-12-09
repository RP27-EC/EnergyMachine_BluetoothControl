#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "nvs_flash.h"
#include "os/os_mbuf.h"
#include "power_rune_ble.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#define BRIDGE_UART UART_NUM_2

static const char *TAG = "power_rune";
static const char device_name[] = "RM_PowerRune";

/* NimBLE represents 128-bit UUIDs in little-endian byte order. */
#define NUS_UUID(id)                                                                               \
    BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0, 0x93, 0xf3, 0xa3, 0xb5, id,   \
                     0x00, 0x40, 0x6e)

static const ble_uuid128_t nus_service = NUS_UUID(0x01);
static const ble_uuid128_t nus_rx = NUS_UUID(0x02);
static const ble_uuid128_t nus_tx = NUS_UUID(0x03);

static QueueHandle_t command_queue;
static QueueHandle_t status_queue;
static struct ble_npl_event status_event;

/* Connection and subscription state are owned by the NimBLE host task. */
static uint16_t connection = BLE_HS_CONN_HANDLE_NONE;
static uint16_t tx_handle;
static bool subscribed;
static uint8_t address_type;

static int gatt_access(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)attr;
    (void)arg;
    if (conn != connection || ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR ||
        ble_uuid_cmp(ctxt->chr->uuid, &nus_rx.u) != 0)
        return BLE_ATT_ERR_WRITE_NOT_PERMITTED;
    if (OS_MBUF_PKTLEN(ctxt->om) != RUNE_COMMAND_SIZE)
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;

    uint8_t frame[RUNE_COMMAND_SIZE];
    if (os_mbuf_copydata(ctxt->om, 0, sizeof(frame), frame) != 0 || !Rune_CommandValid(frame))
        return BLE_ATT_ERR_UNLIKELY;

    if (frame[2] == RUNE_CMD_STOP)
    {
        xQueueReset(command_queue);
        return xQueueSendToFront(command_queue, frame, 0) == pdPASS ? 0
                                                                    : BLE_ATT_ERR_INSUFFICIENT_RES;
    }

    return xQueueSend(command_queue, frame, 0) == pdPASS ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static const struct ble_gatt_chr_def characteristics[] = {
    {
        .uuid = &nus_rx.u,
        .access_cb = gatt_access,
        .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
    },
    {
        .uuid = &nus_tx.u,
        .access_cb = gatt_access,
        .val_handle = &tx_handle,
        .flags = BLE_GATT_CHR_F_NOTIFY,
    },
    {0},
};

static const struct ble_gatt_svc_def services[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &nus_service.u,
        .characteristics = characteristics,
    },
    {0},
};

static void start_advertising(void);

static int gap_event(struct ble_gap_event *event, void *arg)
{
    (void)arg;
    switch (event->type)
    {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status != 0)
            start_advertising();
        else
        {
            connection = event->connect.conn_handle;
            subscribed = false;
            ESP_LOGI(TAG, "BLE connected");
        }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        subscribed = false;
        connection = BLE_HS_CONN_HANDLE_NONE;
        ESP_LOGI(TAG, "BLE disconnected; advertising resumes");
        start_advertising();
        break;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        if (connection == BLE_HS_CONN_HANDLE_NONE)
            start_advertising();
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.conn_handle == connection && event->subscribe.attr_handle == tx_handle)
            subscribed = event->subscribe.cur_notify;
        break;
    default:
        break;
    }
    return 0;
}

static void start_advertising(void)
{
    /* The name and full NUS UUID together exceed a legacy advertising payload. */
    const struct ble_hs_adv_fields adv = {
        .flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP,
        .uuids128 = &nus_service,
        .num_uuids128 = 1,
        .uuids128_is_complete = 1,
    };
    const struct ble_hs_adv_fields scan = {
        .name = (const uint8_t *)device_name,
        .name_len = sizeof(device_name) - 1,
        .name_is_complete = 1,
    };
    int rc = ble_gap_adv_set_fields(&adv);
    if (rc == 0)
        rc = ble_gap_adv_rsp_set_fields(&scan);

    const struct ble_gap_adv_params parameters = {
        .conn_mode = BLE_GAP_CONN_MODE_UND,
        .disc_mode = BLE_GAP_DISC_MODE_GEN,
    };
    if (rc == 0)
        rc = ble_gap_adv_start(address_type, NULL, BLE_HS_FOREVER, &parameters, gap_event, NULL);
    if (rc != 0)
        ESP_LOGE(TAG, "Unable to start advertising (%d)", rc);
}

static void on_sync(void)
{
    if (ble_hs_util_ensure_addr(0) == 0 && ble_hs_id_infer_auto(0, &address_type) == 0)
        start_advertising();
    else
        ESP_LOGE(TAG, "Unable to configure BLE device address");
}

static void on_reset(int reason)
{
    subscribed = false;
    connection = BLE_HS_CONN_HANDLE_NONE;
    ESP_LOGW(TAG, "NimBLE reset (%d)", reason);
}

static void notify_status(struct ble_npl_event *event)
{
    (void)event;
    uint8_t frame[RUNE_STATUS_SIZE];
    if (xQueueReceive(status_queue, frame, 0) != pdPASS || !subscribed ||
        connection == BLE_HS_CONN_HANDLE_NONE)
        return;

    struct os_mbuf *notification = ble_hs_mbuf_from_flat(frame, sizeof(frame));
    if (notification != NULL)
    {
        int rc = ble_gatts_notify_custom(connection, tx_handle, notification);
        if (rc != 0)
            ESP_LOGD(TAG, "Notification skipped (%d)", rc);
    }
}

static void bridge_uart_task(void *arg)
{
    (void)arg;
    RuneParser parser = {0};
    uint8_t bytes[64];
    uint8_t command[RUNE_COMMAND_SIZE];
    for (;;)
    {
        /* At most one command is in flight outside the queue when STOP arrives. */
        if (xQueueReceive(command_queue, command, 0) == pdPASS &&
            uart_write_bytes(BRIDGE_UART, command, sizeof(command)) != sizeof(command))
            ESP_LOGW(TAG, "UART command transmission failed");

        int count = uart_read_bytes(BRIDGE_UART, bytes, sizeof(bytes), pdMS_TO_TICKS(10));
        if (count < 0)
        {
            parser.used = 0;
            continue;
        }
        for (int i = 0; i < count; ++i)
        {
            if (Rune_Push(&parser, bytes[i], RUNE_STATUS_HEADER_0, RUNE_STATUS_HEADER_1,
                          RUNE_STATUS_SIZE))
            {
                xQueueOverwrite(status_queue, parser.bytes);
                ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &status_event);
            }
        }
    }
}

static void nimble_host_task(void *arg)
{
    (void)arg;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    const uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(BRIDGE_UART, 256, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(BRIDGE_UART, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(BRIDGE_UART, GPIO_NUM_17, GPIO_NUM_16, UART_PIN_NO_CHANGE,
                                 UART_PIN_NO_CHANGE));

    command_queue = xQueueCreate(8, RUNE_COMMAND_SIZE);
    status_queue = xQueueCreate(1, RUNE_STATUS_SIZE);
    ESP_ERROR_CHECK(command_queue && status_queue ? ESP_OK : ESP_ERR_NO_MEM);

    ESP_ERROR_CHECK(nimble_port_init());
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = on_reset;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ESP_ERROR_CHECK(ble_svc_gap_device_name_set(device_name) == 0 ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(ble_gatts_count_cfg(services) == 0 ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(ble_gatts_add_svcs(services) == 0 ? ESP_OK : ESP_FAIL);
    ble_npl_event_init(&status_event, notify_status, NULL);

    ESP_ERROR_CHECK(xTaskCreate(bridge_uart_task, "bridge_uart", 3072, NULL, 5, NULL) == pdPASS
                        ? ESP_OK
                        : ESP_ERR_NO_MEM);
    nimble_port_freertos_init(nimble_host_task);
}
