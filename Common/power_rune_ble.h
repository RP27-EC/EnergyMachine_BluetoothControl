#ifndef POWER_RUNE_BLE_H
#define POWER_RUNE_BLE_H

#include <stddef.h>
#include <stdint.h>

enum
{
    RUNE_COMMAND_HEADER_0 = 0xAA,
    RUNE_COMMAND_HEADER_1 = 0x55,
    RUNE_STATUS_HEADER_0 = 0xBB,
    RUNE_STATUS_HEADER_1 = 0x66,
    RUNE_TAIL = 0x0D,
    RUNE_COMMAND_SIZE = 7,
    RUNE_STATUS_SIZE = 9,
};

enum
{
    RUNE_CMD_STOP = 1,
    RUNE_CMD_MODE,
    RUNE_CMD_START,
    RUNE_CMD_DIRECTION,
    RUNE_CMD_PROFILE,
    RUNE_CMD_COLOR,
    RUNE_CMD_RING_MASK,
    RUNE_CMD_RESET_ROUND,
};

enum
{
    RUNE_MODE_STANDBY,
    RUNE_MODE_SMALL,
    RUNE_MODE_BIG,
    RUNE_MODE_RGB_TEST,
};

enum
{
    RUNE_DIR_CW,
    RUNE_DIR_CCW,
};

enum
{
    RUNE_PROFILE_SMALL_TIMED,
    RUNE_PROFILE_SMALL_UNTIMED,
    RUNE_PROFILE_SMALL_SINGLE,
};

enum
{
    RUNE_PROFILE_BIG_DUAL,
    RUNE_PROFILE_BIG_SINGLE,
};

enum
{
    RUNE_STATUS_RUNNING = 1u << 0,
    RUNE_STATUS_RPM_VALID = 1u << 1,
    RUNE_STATUS_COMMAND_SEEN = 1u << 2,
    RUNE_STATUS_RESETTING = 1u << 3,
    RUNE_STATUS_COLOR_BLUE = 1u << 4,
    RUNE_STATUS_PROFILE_SHIFT = 5,
    RUNE_STATUS_PROFILE_MASK = 3u << RUNE_STATUS_PROFILE_SHIFT,
};

typedef struct
{
    uint8_t bytes[RUNE_STATUS_SIZE];
    uint8_t used;
} RuneParser;

static inline uint8_t Rune_Checksum(const uint8_t *frame, size_t size)
{
    uint8_t checksum = 0;
    for (size_t i = 2; i < size - 2; ++i)
        checksum ^= frame[i];
    return checksum;
}

static inline int Rune_FrameValid(const uint8_t *frame, uint8_t h0, uint8_t h1, size_t size)
{
    return frame[0] == h0 && frame[1] == h1 && frame[size - 1] == RUNE_TAIL &&
           frame[size - 2] == Rune_Checksum(frame, size);
}

static inline int Rune_CommandValid(const uint8_t frame[RUNE_COMMAND_SIZE])
{
    if (!Rune_FrameValid(frame, RUNE_COMMAND_HEADER_0, RUNE_COMMAND_HEADER_1, RUNE_COMMAND_SIZE) ||
        frame[4] != 0)
        return 0;

    switch (frame[2])
    {
    case RUNE_CMD_STOP:
    case RUNE_CMD_START:
    case RUNE_CMD_RESET_ROUND:
        return frame[3] == 0;
    case RUNE_CMD_MODE:
        return frame[3] >= RUNE_MODE_SMALL && frame[3] <= RUNE_MODE_RGB_TEST;
    case RUNE_CMD_DIRECTION:
    case RUNE_CMD_COLOR:
        return frame[3] <= 1;
    case RUNE_CMD_PROFILE:
    case RUNE_CMD_RING_MASK:
        return frame[3] <= 2;
    default:
        return 0;
    }
}

static inline void Rune_EncodeCommand(uint8_t frame[RUNE_COMMAND_SIZE], uint8_t command, uint8_t p1,
                                      uint8_t p2)
{
    frame[0] = RUNE_COMMAND_HEADER_0;
    frame[1] = RUNE_COMMAND_HEADER_1;
    frame[2] = command;
    frame[3] = p1;
    frame[4] = p2;
    frame[5] = Rune_Checksum(frame, RUNE_COMMAND_SIZE);
    frame[6] = RUNE_TAIL;
}

static inline void Rune_EncodeStatus(uint8_t frame[RUNE_STATUS_SIZE], uint8_t mode,
                                     uint8_t direction, int16_t rpm, uint8_t flags)
{
    uint16_t rpm_bits = (uint16_t)rpm;
    frame[0] = RUNE_STATUS_HEADER_0;
    frame[1] = RUNE_STATUS_HEADER_1;
    frame[2] = mode;
    frame[3] = direction;
    frame[4] = (uint8_t)rpm_bits;
    frame[5] = (uint8_t)(rpm_bits >> 8);
    frame[6] = flags;
    frame[7] = Rune_Checksum(frame, RUNE_STATUS_SIZE);
    frame[8] = RUNE_TAIL;
}

/* On success bytes[] holds one frame until the next push. Retain a possible
 * new header within a damaged frame so a dropped byte cannot swallow it. */
static inline int Rune_Push(RuneParser *parser, uint8_t byte, uint8_t h0, uint8_t h1, uint8_t size)
{
    if (parser->used == 0)
    {
        if (byte == h0)
            parser->bytes[parser->used++] = byte;
        return 0;
    }
    if (parser->used == 1 && byte != h1)
    {
        parser->used = (byte == h0);
        return 0;
    }

    parser->bytes[parser->used++] = byte;
    if (parser->used < size)
        return 0;

    parser->used = 0;
    if (Rune_FrameValid(parser->bytes, h0, h1, size))
        return 1;

    for (uint8_t i = 1; i < size; ++i)
    {
        if (parser->bytes[i] != h0 || (i + 1 < size && parser->bytes[i + 1] != h1))
            continue;
        parser->used = size - i;
        for (uint8_t j = 0; j < parser->used; ++j)
            parser->bytes[j] = parser->bytes[i + j];
        break;
    }
    return 0;
}

#endif
