#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stddef.h>
#include <stdint.h>

#define TELEMETRY_VERSION 1u
#define TELEMETRY_MAX_PAYLOAD 128u
#define TELEMETRY_RAW_MAX (6u + TELEMETRY_MAX_PAYLOAD + 2u)
#define TELEMETRY_ENCODED_MAX (TELEMETRY_RAW_MAX + 1u)
#define TELEMETRY_WIRE_MAX (TELEMETRY_ENCODED_MAX + 1u)

typedef struct {
    uint8_t type;
    uint16_t sequence;
    uint16_t length;
    uint8_t payload[TELEMETRY_MAX_PAYLOAD];
} telemetry_frame;

typedef enum {
    TELEMETRY_MORE,
    TELEMETRY_FRAME,
    TELEMETRY_REJECTED
} telemetry_result;

typedef struct {
    uint8_t encoded[TELEMETRY_ENCODED_MAX];
    size_t used;
    int discarding;
} telemetry_parser;

uint16_t telemetry_crc16(const uint8_t *data, size_t length);
/* Return wire length including delimiter, or 0 on invalid arguments/capacity. */
size_t telemetry_encode(const telemetry_frame *frame, uint8_t *wire, size_t capacity);
void telemetry_parser_init(telemetry_parser *parser);
/* Output is modified only on TELEMETRY_FRAME. Call from a single consumer. */
telemetry_result telemetry_feed(telemetry_parser *parser, uint8_t byte, telemetry_frame *out);

#endif
