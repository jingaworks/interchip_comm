// cobs.c
#include "cobs.h"

size_t cobs_encode(const uint8_t *input, size_t length, uint8_t *output)
{
    size_t read_idx = 0;
    size_t write_idx = 1;
    size_t code_idx = 0;
    uint8_t code = 1;

    while (read_idx < length)
    {
        uint8_t byte = input[read_idx++];
        if (byte == 0)
        {
            output[code_idx] = code;
            code = 1;
            code_idx = write_idx++;
        }
        else
        {
            output[write_idx++] = byte;
            if (++code == 0xFF)
            {
                output[code_idx] = code;
                code = 1;
                code_idx = write_idx++;
            }
        }
    }

    output[code_idx] = code;
    return write_idx;
}

size_t cobs_decode(const uint8_t *input, size_t length, uint8_t *output)
{
    if (length == 0) return 0;

    size_t read_idx = 0;
    size_t write_idx = 0;

    while (read_idx < length)
    {
        uint8_t code = input[read_idx++];
        if (code == 0) break;  // normal end

        if (read_idx + code - 1 > length) return 0; // truncated

        for (uint8_t i = 1; i < code; i++)
            output[write_idx++] = input[read_idx++];

        if (code < 0xFF && read_idx < length)
            output[write_idx++] = 0;
    }

    return write_idx;
}