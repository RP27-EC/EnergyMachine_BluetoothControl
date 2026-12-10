"""Replay BLE commands against the F4 control and motor modules on the host."""
import shutil
import subprocess
import tempfile
from pathlib import Path

from test_refactor import ROOT, board_directory, clean, read


def check_control():
    root = f"{board_directory('F4')}/Application/"
    code = """
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
"""
    headers = [
        "Common/energy_protocol.h",
        "Common/power_rune_ble.h",
        root + "rp_config.h",
        root + "Modules/control_state.h",
        root + "Modules/motor_control.h",
        root + "Device/Motor.h",
        root + "Driver/ble_uart.h",
    ]
    code += "\n".join(clean(read(path)) for path in headers)
    code += """
Board_Order_info_t Board_Order_info[ENERGY_BOARD_COUNT];
GameState game_state;
motor_speed_t motor_speed[2];
float usTms;
int ring_mode;
static int16_t torque;
static uint8_t pending[256];
static unsigned read_pos, write_pos, reports;
static uint8_t tx[RUNE_STATUS_SIZE];

void MotorSpeedControl_Reset(void) {}
uint8_t MotorFeedback_IsFresh(void) { return 1; }
int16_t MotorSpeedControl_CalcCurrent(float target, int16_t rpm) { return (int16_t)(target - rpm); }
void CAN_cmd_motor(int16_t a, int16_t b, int16_t c, int16_t d)
{
    assert(b == 0 && c == 0 && d == 0);
    torque = a;
}
void ScoreDisplay_Reset(void) {}
void WS_Write_R(uint8_t r, uint8_t g, uint8_t b) { (void)r; (void)g; (void)b; }
int BleUart_Read(uint8_t *byte)
{
    if (read_pos == write_pos)
    {
        read_pos = write_pos = 0;
        return 0;
    }
    *byte = pending[read_pos++];
    return 1;
}
void BleUart_SendStatus(uint8_t mode, uint8_t direction, int16_t rpm, uint8_t flags)
{
    Rune_EncodeStatus(tx, mode, direction, rpm, flags);
    ++reports;
}
"""
    for name in ["Modules/ble_control.c", "Modules/motor_control.c"]:
        code += "\n" + clean(read(root + name))
    code += """
static void inject(uint8_t command, uint8_t value)
{
    assert(write_pos + RUNE_COMMAND_SIZE < sizeof(pending));
    Rune_EncodeCommand(pending + write_pos, command, value, 0);
    write_pos += RUNE_COMMAND_SIZE;
}

int main(void)
{
    BleControl_Poll();
    MotorControl_Step();
    assert(!BleControl_GameRunning() && torque == 0);
    inject(RUNE_CMD_START, 0);
    BleControl_Poll();
    assert(!BleControl_GameRunning());

    inject(RUNE_CMD_MODE, RUNE_MODE_SMALL);
    inject(RUNE_CMD_PROFILE, RUNE_PROFILE_SMALL_SINGLE);
    BleControl_Poll();
    assert(!BleControl_GameRunning());
    inject(RUNE_CMD_START, 0);
    pending[write_pos - 2] ^= 1;
    BleControl_Poll();
    assert(!BleControl_GameRunning());

    inject(RUNE_CMD_START, 0);
    BleControl_Poll();
    assert(BleControl_GameRunning());
    assert(Board_Order_info[0].mode == ENERGY_MODE_SINGLE_SCORE);

    for (uint32_t now = 5; now <= 9000; now += 5)
    {
        BleControl_Poll();
        MotorControl_Step();
        BleControl_Report(now);
        assert(BleControl_GameRunning() && torque == 950);
    }
    assert(reports == 30);
    assert(tx[2] == RUNE_MODE_SMALL && tx[6] & RUNE_STATUS_RUNNING);

    inject(RUNE_CMD_MODE, RUNE_MODE_RGB_TEST);
    BleControl_Poll();
    MotorControl_Step();
    assert(BleControl_GameRunning() && torque == 950);

    inject(RUNE_CMD_DIRECTION, RUNE_DIR_CCW);
    BleControl_Poll();
    MotorControl_Step();
    assert(torque == -950);

    inject(RUNE_CMD_MODE, RUNE_MODE_BIG);
    inject(RUNE_CMD_STOP, 0);
    inject(RUNE_CMD_MODE, RUNE_MODE_SMALL);
    inject(RUNE_CMD_START, 0);
    BleControl_Poll();
    MotorControl_Step();
    assert(!BleControl_GameRunning() && torque == 0 && motor_speed[0].target_rpm == 0);
    BleControl_Report(9300);
    assert(tx[2] == RUNE_MODE_STANDBY && !(tx[6] & RUNE_STATUS_RUNNING));

    inject(RUNE_CMD_MODE, RUNE_MODE_RGB_TEST);
    inject(RUNE_CMD_START, 0);
    BleControl_Poll();
    MotorControl_Step();
    assert(!BleControl_GameRunning() && torque == 0);
    assert(Board_Order_info[0].mode == ENERGY_MODE_RGB_TEST);
}
"""
    with tempfile.TemporaryDirectory(prefix="energy-ble-control-") as directory:
        source = Path(directory) / "ble_control_test.c"
        source.write_text(code, encoding="utf-8")
        binary = source.with_suffix(".exe")
        subprocess.run(
            [shutil.which("gcc"), "-std=c99", "-Wall", "-Wextra", "-Werror",
             str(source), "-lm", "-o", str(binary)],
            cwd=ROOT, check=True,
        )
        subprocess.run([str(binary)], check=True)
    print("F4 BLE: boot standby, bad-frame rejection, retained running, STOP priority and RGB self-test passed")


if __name__ == "__main__":
    check_control()
