#include "telemetry.h"

#include <string.h>

uint16_t telemetry_crc16(const uint8_t *data, size_t length)
{
    uint16_t crc = 0xffffu;
    for (size_t i = 0; i < length; ++i) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for (unsigned bit = 0; bit < 8; ++bit) {
            uint16_t polynomial = (crc & 0x8000u) ? 0x1021u : 0u;
            crc = (uint16_t)((uint16_t)(crc << 1) ^ polynomial);
        }
    }
    return crc;
}

static void write_u16(uint8_t *target, uint16_t value)
{
    target[0] = (uint8_t)value;
    target[1] = (uint8_t)(value >> 8);
}

static uint16_t read_u16(const uint8_t *source)
{
    return (uint16_t)((uint16_t)source[0] | ((uint16_t)source[1] << 8));
}

size_t telemetry_encode(const telemetry_frame *frame, uint8_t *wire, size_t capacity)
{
    if (!frame || !wire || frame->length > TELEMETRY_MAX_PAYLOAD) {
        return 0;
    }
    uint8_t raw[TELEMETRY_RAW_MAX];
    size_t size = 6u + frame->length;
    if (capacity < size + 4u) {
        return 0;
    }
    raw[0] = TELEMETRY_VERSION;
    raw[1] = frame->type;
    write_u16(raw + 2, frame->sequence);
    write_u16(raw + 4, frame->length);
    memcpy(raw + 6, frame->payload, frame->length);
    write_u16(raw + size, telemetry_crc16(raw, size));
    size += 2;

    /* Raw frames are shorter than 254 bytes, so no full COBS block is needed. */
    size_t code_index = 0;
    size_t next = 1;
    uint8_t code = 1;
    for (size_t i = 0; i < size; ++i) {
        if (raw[i] == 0) {
            wire[code_index] = code;
            code_index = next++;
            code = 1;
        } else {
            wire[next++] = raw[i];
            ++code;
        }
    }
    wire[code_index] = code;
    wire[next++] = 0;
    return next;
}

void telemetry_parser_init(telemetry_parser *parser)
{
    memset(parser, 0, sizeof(*parser));
}

static telemetry_result decode(const uint8_t *encoded, size_t length, telemetry_frame *out)
{
    uint8_t raw[TELEMETRY_RAW_MAX];
    size_t position = 0;
    size_t used = 0;
    while (position < length) {
        uint8_t code = encoded[position++];
        size_t count = (size_t)code - 1u;
        if (code == 0 || count > length - position || count > sizeof(raw) - used) {
            return TELEMETRY_REJECTED;
        }
        memcpy(raw + used, encoded + position, count);
        position += count;
        used += count;
        if (code != 255 && position < length) {
            if (used == sizeof(raw)) {
                return TELEMETRY_REJECTED;
            }
            raw[used++] = 0;
        }
    }
    if (used < 8 || raw[0] != TELEMETRY_VERSION) {
        return TELEMETRY_REJECTED;
    }
    uint16_t payload_length = read_u16(raw + 4);
    if (payload_length > TELEMETRY_MAX_PAYLOAD || used != 8u + payload_length) {
        return TELEMETRY_REJECTED;
    }
    if (telemetry_crc16(raw, used - 2) != read_u16(raw + used - 2)) {
        return TELEMETRY_REJECTED;
    }
    telemetry_frame verified = {0};
    verified.type = raw[1];
    verified.sequence = read_u16(raw + 2);
    verified.length = payload_length;
    memcpy(verified.payload, raw + 6, payload_length);
    *out = verified;
    return TELEMETRY_FRAME;
}

telemetry_result telemetry_feed(telemetry_parser *parser, uint8_t byte, telemetry_frame *out)
{
    if (byte == 0) {
        if (parser->discarding) {
            parser->discarding = 0;
            parser->used = 0;
            return TELEMETRY_REJECTED;
        }
        if (parser->used == 0) {
            return TELEMETRY_MORE;
        }
        size_t length = parser->used;
        parser->used = 0;
        return decode(parser->encoded, length, out);
    }
    if (!parser->discarding) {
        if (parser->used == sizeof(parser->encoded)) {
            parser->discarding = 1;
        } else {
            parser->encoded[parser->used++] = byte;
        }
    }
    return TELEMETRY_MORE;
}
