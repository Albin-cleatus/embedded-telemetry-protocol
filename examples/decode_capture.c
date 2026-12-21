#include "telemetry.h"

#include <stdio.h>

static void print_frame(const telemetry_frame *frame)
{
    printf("%u,%u,%u,", (unsigned)frame->type,
           (unsigned)frame->sequence, (unsigned)frame->length);
    for (uint16_t i = 0; i < frame->length; ++i) {
        printf("%02x", (unsigned)frame->payload[i]);
    }
    putchar('\n');
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s capture.bin\n", argv[0]);
        return 1;
    }
    FILE *input = fopen(argv[1], "rb");
    if (!input) {
        perror(argv[1]);
        return 1;
    }
    telemetry_parser parser;
    telemetry_parser_init(&parser);
    telemetry_frame frame;
    size_t accepted = 0;
    size_t rejected = 0;
    int byte;
    puts("type,sequence,length,payload_hex");
    while ((byte = fgetc(input)) != EOF) {
        telemetry_result result = telemetry_feed(&parser, (uint8_t)byte, &frame);
        if (result == TELEMETRY_FRAME) {
            print_frame(&frame);
            ++accepted;
        } else if (result == TELEMETRY_REJECTED) {
            ++rejected;
        }
    }
    if (parser.used || parser.discarding) {
        ++rejected;
        fprintf(stderr, "Incomplete frame at end of capture\n");
    }
    int read_error = ferror(input);
    int close_error = fclose(input);
    if (read_error || close_error || fflush(stdout) == EOF || ferror(stdout)) {
        fprintf(stderr, "Capture read or CSV write failed\n");
        return 1;
    }
    fprintf(stderr, "accepted=%zu rejected=%zu\n", accepted, rejected);
    return rejected ? 2 : 0;
}
