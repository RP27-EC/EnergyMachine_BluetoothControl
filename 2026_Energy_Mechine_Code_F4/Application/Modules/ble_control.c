#include "ble_control.h"
#include "../../../Common/power_rune_ble.h"
#include "CAN_receive.h"
#include "Device_control.h"
#include "Motor.h"
#include "WS2812.h"
#include "ble_uart.h"
#include "control_state.h"
#include "motor_control.h"
#include "rp_config.h"
#include "score_display.h"

static uint8_t mode = RUNE_MODE_STANDBY;
static uint8_t profile;
static uint8_t command_seen;
static RuneParser parser;

static uint8_t IsGameMode(void)
{
    return mode == RUNE_MODE_SMALL || mode == RUNE_MODE_BIG;
}

uint8_t BleControl_GameRunning(void)
{
    return IsGameMode() && motor_state.motor_control;
}

static void ApplyBoardMode(void)
{
    uint8_t board_mode = ENERGY_MODE_DISABLE;
    if (mode == RUNE_MODE_RGB_TEST)
        board_mode = ENERGY_MODE_RGB_TEST;
    else if (BleControl_GameRunning())
        board_mode = (mode == RUNE_MODE_SMALL && profile == RUNE_PROFILE_SMALL_SINGLE)
                         ? ENERGY_MODE_SINGLE_SCORE
                         : ENERGY_MODE_NORMAL;

    for (unsigned i = 0; i < ENERGY_BOARD_COUNT; ++i)
    {
        Board_Order_info[i].mode = board_mode;
        Board_Order_info[i].Set_Color = game_state.color;
        if (!BleControl_GameRunning())
        {
            Board_Order_info[i].Board_Work = OFF;
            Board_Order_info[i].enable_ready = OFF;
        }
    }
}

static void ApplyProfile(void)
{
    game_state.timeout_enabled = mode != RUNE_MODE_SMALL || profile == RUNE_PROFILE_SMALL_TIMED;
    game_state.advance_on_hit = mode != RUNE_MODE_SMALL || profile != RUNE_PROFILE_SMALL_SINGLE;
    game_state.dual_target_enabled = mode != RUNE_MODE_BIG || profile != RUNE_PROFILE_BIG_SINGLE;
    ApplyBoardMode();
}

static void ResetRound(void)
{
    ScoreDisplay_Reset();
    game_state.Reset = 1;
    game_state.reflash_cntt = 0;
}

static void Stop(void)
{
    MotorControl_Stop();
    mode = RUNE_MODE_STANDBY;
    profile = 0;
    game_state.is_small = 0;
    game_state.is_big = 0;
    game_state.Reset = 0;
    ring_mode = 0;
    ApplyBoardMode();
    ScoreDisplay_Reset();
}

static void ApplyCommand(uint8_t command, uint8_t value)
{
    switch (command)
    {
    case RUNE_CMD_MODE:
        if (mode == value || (value == RUNE_MODE_RGB_TEST && motor_state.motor_control))
            break;
        mode = value;
        profile = 0;
        game_state.is_small = mode == RUNE_MODE_SMALL;
        game_state.is_big = mode == RUNE_MODE_BIG;
        if (!game_state.is_big)
            ring_mode = 0;
        ApplyProfile();
        if (IsGameMode())
            ResetRound();
        break;
    case RUNE_CMD_START:
        if (IsGameMode() && !motor_state.motor_control)
        {
            MotorControl_Start();
            ApplyBoardMode();
            ResetRound();
        }
        break;
    case RUNE_CMD_DIRECTION:
        motor_state.change_direction = value;
        break;
    case RUNE_CMD_PROFILE:
        if (IsGameMode() && (mode == RUNE_MODE_SMALL || value <= RUNE_PROFILE_BIG_SINGLE) &&
            value != profile)
        {
            profile = value;
            ApplyProfile();
            ResetRound();
        }
        break;
    case RUNE_CMD_COLOR:
        game_state.color = value;
        WS_Write_R(value == RED ? 60 : 0, 0, value == BLUE ? 60 : 0);
        ApplyBoardMode();
        break;
    case RUNE_CMD_RING_MASK:
        if (mode == RUNE_MODE_BIG)
            ring_mode = value;
        break;
    case RUNE_CMD_RESET_ROUND:
        if (IsGameMode())
            ResetRound();
        break;
    default:
        break;
    }
}

void BleControl_Poll(void)
{
    enum
    {
        POLL_BUDGET = 128
    };
    /* Count includes a frame that was partially received during the previous poll. */
    uint8_t commands[POLL_BUDGET / RUNE_COMMAND_SIZE + 1][2];
    unsigned count = 0;
    for (unsigned i = 0; i < POLL_BUDGET; ++i)
    {
        uint8_t byte;
        int received = BleUart_Read(&byte);
        if (received == 0)
            break;
        if (received < 0)
        {
            parser.used = 0;
            break;
        }
        if (!Rune_Push(&parser, byte, RUNE_COMMAND_HEADER_0, RUNE_COMMAND_HEADER_1,
                       RUNE_COMMAND_SIZE) ||
            !Rune_CommandValid(parser.bytes))
            continue;

        command_seen = 1;
        if (parser.bytes[2] == RUNE_CMD_STOP)
        {
            /* Stop takes priority over all controls already collected for this tick. */
            Stop();
            /* Discard the remainder of this batch, including any partial frame. */
            for (++i; i < POLL_BUDGET && BleUart_Read(&byte) == 1; ++i)
            {
            }
            parser.used = 0;
            return;
        }
        commands[count][0] = parser.bytes[2];
        commands[count][1] = parser.bytes[3];
        ++count;
    }
    for (unsigned i = 0; i < count; ++i)
        ApplyCommand(commands[i][0], commands[i][1]);
}

void BleControl_Report(uint32_t now)
{
    static uint32_t last_report;
    if (now - last_report < 300u)
        return;
    last_report = now;

    uint8_t flags = profile << RUNE_STATUS_PROFILE_SHIFT;
    if (motor_state.motor_control)
        flags |= RUNE_STATUS_RUNNING;
    if (MotorFeedback_IsFresh())
        flags |= RUNE_STATUS_RPM_VALID;
    if (command_seen)
        flags |= RUNE_STATUS_COMMAND_SEEN;
    if (BleControl_GameRunning() && game_state.Reset)
        flags |= RUNE_STATUS_RESETTING;
    if (game_state.color == BLUE)
        flags |= RUNE_STATUS_COLOR_BLUE;

    BleUart_SendStatus(mode, motor_state.change_direction, motor_speed[0].measured_rpm, flags);
}
