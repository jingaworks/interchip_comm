#include <unity.h>
#include "cobs.h"

// Test cases for COBS encode/decode

void test_cobs_encode_empty(void) {
    uint8_t input[] = {};
    uint8_t output[10];
    size_t len = cobs_encode(input, 0, output);
    TEST_ASSERT_EQUAL(1, len);
    TEST_ASSERT_EQUAL(1, output[0]);  // Code 1 for empty
}

void test_cobs_encode_single_zero(void) {
    uint8_t input[] = {0};
    uint8_t output[10];
    size_t len = cobs_encode(input, 1, output);
    TEST_ASSERT_EQUAL(2, len);
    TEST_ASSERT_EQUAL(1, output[0]);
    TEST_ASSERT_EQUAL(1, output[1]);
}

void test_cobs_encode_no_zeros(void) {
    uint8_t input[] = {1, 2, 3};
    uint8_t output[10];
    size_t len = cobs_encode(input, 3, output);
    TEST_ASSERT_EQUAL(4, len);
    TEST_ASSERT_EQUAL(4, output[0]);  // Code 4 (3 bytes + implicit end)
    TEST_ASSERT_EQUAL(1, output[1]);
    TEST_ASSERT_EQUAL(2, output[2]);
    TEST_ASSERT_EQUAL(3, output[3]);
}

void test_cobs_encode_with_zeros(void) {
    uint8_t input[] = {11, 22, 0, 33, 0, 0, 44};
    uint8_t output[20];
    size_t len = cobs_encode(input, 7, output);
    TEST_ASSERT_EQUAL(9, len);
    TEST_ASSERT_EQUAL(3, output[0]);  // First chunk: 11,22 (code 3)
    TEST_ASSERT_EQUAL(11, output[1]);
    TEST_ASSERT_EQUAL(22, output[2]);
    TEST_ASSERT_EQUAL(2, output[3]);  // Next: 33 (code 2)
    TEST_ASSERT_EQUAL(33, output[4]);
    TEST_ASSERT_EQUAL(1, output[5]);  // Zero (code 1)
    TEST_ASSERT_EQUAL(2, output[6]);  // 44 (code 2)
    TEST_ASSERT_EQUAL(44, output[7]);
    TEST_ASSERT_EQUAL(1, output[8]);  // End
}

void test_cobs_decode_empty(void) {
    uint8_t input[] = {1};
    uint8_t output[10];
    size_t len = cobs_decode(input, 1, output);
    TEST_ASSERT_EQUAL(0, len);
}

void test_cobs_decode_single_zero(void) {
    uint8_t input[] = {1, 1};
    uint8_t output[10];
    size_t len = cobs_decode(input, 2, output);
    TEST_ASSERT_EQUAL(1, len);
    TEST_ASSERT_EQUAL(0, output[0]);
}

void test_cobs_decode_no_zeros(void) {
    uint8_t input[] = {4, 1, 2, 3};
    uint8_t output[10];
    size_t len = cobs_decode(input, 4, output);
    TEST_ASSERT_EQUAL(3, len);
    TEST_ASSERT_EQUAL(1, output[0]);
    TEST_ASSERT_EQUAL(2, output[1]);
    TEST_ASSERT_EQUAL(3, output[2]);
}

void test_cobs_decode_with_zeros(void) {
    uint8_t input[] = {3, 11, 22, 2, 33, 1, 2, 44, 1};
    uint8_t output[20];
    size_t len = cobs_decode(input, 9, output);
    TEST_ASSERT_EQUAL(7, len);
    TEST_ASSERT_EQUAL(11, output[0]);
    TEST_ASSERT_EQUAL(22, output[1]);
    TEST_ASSERT_EQUAL(0, output[2]);
    TEST_ASSERT_EQUAL(33, output[3]);
    TEST_ASSERT_EQUAL(0, output[4]);
    TEST_ASSERT_EQUAL(0, output[5]);
    TEST_ASSERT_EQUAL(44, output[6]);
}

void test_cobs_decode_truncated(void) {
    uint8_t input[] = {4, 1, 2};  // Claims 3 bytes but only 2 provided
    uint8_t output[10];
    size_t len = cobs_decode(input, 3, output);
    TEST_ASSERT_EQUAL(0, len);  // Should return 0 on error
}

void setUp(void) {}
void tearDown(void) {}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cobs_encode_empty);
    RUN_TEST(test_cobs_encode_single_zero);
    RUN_TEST(test_cobs_encode_no_zeros);
    RUN_TEST(test_cobs_encode_with_zeros);
    RUN_TEST(test_cobs_decode_empty);
    RUN_TEST(test_cobs_decode_single_zero);
    RUN_TEST(test_cobs_decode_no_zeros);
    RUN_TEST(test_cobs_decode_with_zeros);
    RUN_TEST(test_cobs_decode_truncated);
    return UNITY_END();
}