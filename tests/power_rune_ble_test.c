#include "../Common/power_rune_ble.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    const uint8_t stop[] = {0xAA, 0x55, 1, 0, 0, 1, 0x0D};
    uint8_t command[RUNE_COMMAND_SIZE];
    Rune_EncodeCommand(command, RUNE_CMD_STOP, 0, 0);
    assert(memcmp(command, stop, sizeof(stop)) == 0);
    assert(Rune_CommandValid(command));
    command[3] = 1;
    command[5] = 0;
    assert(!Rune_CommandValid(command));

    RuneParser rx = {0};
    const uint8_t noise_and_bad[] = {0x01, 0xAA, 0xAA, 0x55, 1, 0, 0xAA, 0x55, 1};
    for (unsigned i = 0; i < sizeof(noise_and_bad); ++i)
        assert(!Rune_Push(&rx, noise_and_bad[i], RUNE_COMMAND_HEADER_0, RUNE_COMMAND_HEADER_1,
                          RUNE_COMMAND_SIZE));
    for (unsigned i = 3; i < sizeof(stop); ++i)
        assert(Rune_Push(&rx, stop[i], RUNE_COMMAND_HEADER_0, RUNE_COMMAND_HEADER_1,
                         RUNE_COMMAND_SIZE) == (i + 1 == sizeof(stop)));
    assert(Rune_CommandValid(rx.bytes));
    for (unsigned k = 0; k < 2; ++k)
        for (unsigned i = 0; i < sizeof(stop); ++i)
            assert(Rune_Push(&rx, stop[i], RUNE_COMMAND_HEADER_0, RUNE_COMMAND_HEADER_1,
                             RUNE_COMMAND_SIZE) == (i + 1 == sizeof(stop)));

    const uint8_t expected_status[] = {0xBB, 0x66, 2, 1, 0x4A, 0xF9, 3, 0xB3, 0x0D};
    uint8_t status[RUNE_STATUS_SIZE];
    Rune_EncodeStatus(status, RUNE_MODE_BIG, RUNE_DIR_CCW, -1718,
                      RUNE_STATUS_RUNNING | RUNE_STATUS_RPM_VALID);
    assert(memcmp(status, expected_status, sizeof(status)) == 0);
    for (unsigned i = 0; i < sizeof(status); ++i)
        assert(Rune_Push(&rx, status[i], RUNE_STATUS_HEADER_0, RUNE_STATUS_HEADER_1,
                         RUNE_STATUS_SIZE) == (i + 1 == sizeof(status)));
    assert(memcmp(rx.bytes, status, sizeof(status)) == 0);
    status[RUNE_STATUS_SIZE - 1] = 0;
    assert(!Rune_FrameValid(status, RUNE_STATUS_HEADER_0, RUNE_STATUS_HEADER_1, RUNE_STATUS_SIZE));
}
