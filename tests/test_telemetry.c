#include "telemetry.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t state = 0x5eed1234u;

static uint32_t random_word(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static telemetry_result feed_wire(telemetry_parser *parser, const uint8_t *wire,
                                  size_t size, telemetry_frame *out)
{
    telemetry_result result = TELEMETRY_MORE;
    for (size_t i = 0; i < size; ++i) {
        result = telemetry_feed(parser, wire[i], out);
        if (i + 1 < size) {
            assert(result == TELEMETRY_MORE);
        }
    }
    return result;
}

static void assert_equal(const telemetry_frame *a, const telemetry_frame *b)
{
    assert(a->type == b->type);
    assert(a->sequence == b->sequence);
    assert(a->length == b->length);
    assert(memcmp(a->payload, b->payload, a->length) == 0);
}

int main(void)
{
    assert(telemetry_crc16((const uint8_t *)"123456789", 9) == 0x29b1u);
    telemetry_parser parser;
    telemetry_parser_init(&parser);
    telemetry_frame output = {0};
    assert(telemetry_feed(&parser, 0, &output) == TELEMETRY_MORE);

    uint8_t wire[TELEMETRY_WIRE_MAX];
    telemetry_frame input = {0};
    /* Cross-check independent golden wire vector (CRC-16/CCITT-FALSE). */
    input.type = 0x42;
    input.sequence = 0x1234;
    input.length = 3;
    input.payload[0] = 0xaa;
    input.payload[1] = 0;
    input.payload[2] = 0xbb;
    size_t wire_length = telemetry_encode(&input, wire, sizeof wire);
    const uint8_t golden[] = {6, 1, 0x42, 0x34, 0x12, 3, 2, 0xaa, 4, 0xbb, 0x97, 1, 0};
    assert(wire_length == sizeof golden);
    assert(memcmp(wire, golden, sizeof golden) == 0);
    assert(feed_wire(&parser, wire, wire_length, &output) == TELEMETRY_FRAME);
    assert_equal(&input, &output);
    assert(telemetry_encode(&input, wire, wire_length - 1) == 0);
    assert(telemetry_encode(NULL, wire, sizeof wire) == 0);
    assert(telemetry_encode(&input, NULL, sizeof wire) == 0);
    input.length = TELEMETRY_MAX_PAYLOAD + 1;
    assert(telemetry_encode(&input, wire, sizeof wire) == 0);

    /* Exhaustively flip each individual bit of this independent wire vector. */
    for (size_t position = 0; position + 1 < sizeof golden; ++position) {
        for (unsigned bit = 0; bit < 8; ++bit) {
            memcpy(wire, golden, sizeof golden);
            wire[position] ^= (uint8_t)(1u << bit);
            for (size_t i = 0; i < sizeof golden; ++i) {
                assert(telemetry_feed(&parser, wire[i], &output) != TELEMETRY_FRAME);
            }
            assert(feed_wire(&parser, golden, sizeof golden, &output) == TELEMETRY_FRAME);
        }
    }

    /* A lost delimiter can destroy its adjacent frames; the next delimiter resyncs. */
    for (size_t i = 0; i + 1 < sizeof golden; ++i) {
        assert(telemetry_feed(&parser, golden[i], &output) == TELEMETRY_MORE);
    }
    assert(feed_wire(&parser, golden, sizeof golden, &output) == TELEMETRY_REJECTED);
    assert(feed_wire(&parser, golden, sizeof golden, &output) == TELEMETRY_FRAME);

    /* Independent Python binascii.crc_hqx and zero-split COBS vectors.
       Both malformed headers have valid CRCs, so CRC alone cannot reject them. */
    const uint8_t bad_version[] = {6, 2, 0x42, 0x34, 0x12, 3, 2, 0xaa, 4, 0xbb, 0xd3, 0x2c, 0};
    const uint8_t bad_length[] = {6, 1, 0x42, 0x34, 0x12, 4, 2, 0xaa, 4, 0xbb, 0x43, 0x66, 0};
    telemetry_frame previous = output;
    assert(feed_wire(&parser, bad_version, sizeof bad_version, &output) == TELEMETRY_REJECTED);
    assert_equal(&previous, &output);
    assert(feed_wire(&parser, bad_length, sizeof bad_length, &output) == TELEMETRY_REJECTED);
    assert_equal(&previous, &output);

    const uint8_t empty_golden[] = {2, 1, 1, 1, 1, 1, 3, 0xb0, 0x4b, 0};
    const telemetry_frame empty = {0};
    assert(telemetry_encode(&empty, wire, sizeof wire) == sizeof empty_golden);
    assert(memcmp(wire, empty_golden, sizeof empty_golden) == 0);
    assert(feed_wire(&parser, empty_golden, sizeof empty_golden, &output) == TELEMETRY_FRAME);
    assert_equal(&empty, &output);

    const uint8_t zeros_golden[] = {2, 1, 4, 0xff, 0xff, 3, 1, 1, 1, 3, 0x4d, 0xec, 0};
    const telemetry_frame zeros = {.sequence = 0xffffu, .length = 3};
    assert(telemetry_encode(&zeros, wire, sizeof wire) == sizeof zeros_golden);
    assert(memcmp(wire, zeros_golden, sizeof zeros_golden) == 0);
    assert(feed_wire(&parser, zeros_golden, sizeof zeros_golden, &output) == TELEMETRY_FRAME);
    assert_equal(&zeros, &output);

    input.length = TELEMETRY_MAX_PAYLOAD;
    input.sequence = 0xffffu;
    memset(input.payload, 0, sizeof input.payload);
    assert(telemetry_encode(&input, wire, sizeof wire) == sizeof wire);
    assert(feed_wire(&parser, wire, sizeof wire, &output) == TELEMETRY_FRAME);
    assert_equal(&input, &output);
    memset(input.payload, 0xff, sizeof input.payload);
    input.sequence = 0;
    assert(telemetry_encode(&input, wire, sizeof wire) == sizeof wire);
    assert(feed_wire(&parser, wire, sizeof wire, &output) == TELEMETRY_FRAME);
    assert_equal(&input, &output);

    for (unsigned sample = 0; sample < 10000; ++sample) {
        input.type = (uint8_t)random_word();
        input.sequence = (uint16_t)random_word();
        input.length = (uint16_t)(sample % (TELEMETRY_MAX_PAYLOAD + 1u));
        for (size_t i = 0; i < input.length; ++i) {
            input.payload[i] = (uint8_t)random_word();
        }
        wire_length = telemetry_encode(&input, wire, sizeof wire);
        assert(wire_length == 10u + input.length);
        assert(feed_wire(&parser, wire, wire_length, &output) == TELEMETRY_FRAME);
        assert_equal(&input, &output);
    }

    /* One corrupted nonzero byte must not deliver a stale or damaged frame. */
    wire[2] ^= 0x80u;
    assert(wire[2] != 0);
    telemetry_frame saved = output;
    assert(feed_wire(&parser, wire, wire_length, &output) == TELEMETRY_REJECTED);
    assert_equal(&saved, &output);
    wire_length = telemetry_encode(&input, wire, sizeof wire);
    for (size_t i = 0; i < TELEMETRY_ENCODED_MAX + 20u; ++i) {
        assert(telemetry_feed(&parser, 0x11, &output) == TELEMETRY_MORE);
    }
    assert(telemetry_feed(&parser, 0, &output) == TELEMETRY_REJECTED);
    assert(feed_wire(&parser, wire, wire_length, &output) == TELEMETRY_FRAME);
    assert_equal(&input, &output);

    const uint8_t invalid[] = {5, 1, 0};
    assert(feed_wire(&parser, invalid, sizeof invalid, &output) == TELEMETRY_REJECTED);
    /* Arbitrary byte streams exercise bounds and recovery under sanitizers. */
    for (unsigned i = 0; i < 1000000; ++i) {
        (void)telemetry_feed(&parser, (uint8_t)random_word(), &output);
    }
    (void)telemetry_feed(&parser, 0, &output);
    assert(feed_wire(&parser, wire, wire_length, &output) == TELEMETRY_FRAME);
    assert_equal(&input, &output);
    puts("PASS: independent valid/malformed wire vectors, 96 single-bit corruptions, delimiter loss, 10000 round trips, 1000000 noise bytes, recovery");
    return 0;
}
