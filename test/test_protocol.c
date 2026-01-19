#include <unity.h>
#include <string.h>
#include "protocol_types.h"
// #include "protocol.h"  // For ack_manager, but note: requires mocks for full testing
#include "internal.h"

// Mock callbacks (stubs)
static uint8_t mock_success_called = 0;
static uint8_t mock_nack_called = 0;
static uint8_t mock_timeout_called = 0;

static void mock_on_success(uint8_t seq, void *ctx) { mock_success_called++; }
static void mock_on_nack(uint8_t seq, uint8_t err, void *ctx) { mock_nack_called++; }
static void mock_on_timeout(uint8_t seq, uint8_t retries, void *ctx) { mock_timeout_called++; }

// Test ACK manager basics (pure logic, no tasks)

void test_ack_manager_init(void) {
    ack_manager_init();
    TEST_ASSERT_NULL(pending_list);
    // current_seq is random, just check it's set
    TEST_ASSERT_NOT_EQUAL(0, current_seq);  // Unlikely to be 0
}

void test_ack_manager_add_and_process_ack(void) {
    ack_manager_init();

    // Add pending
    pending_ack_t *p = malloc(sizeof(pending_ack_t));
    p->seq = 42;
    p->on_success = mock_on_success;
    p->on_nack = mock_on_nack;
    p->next = NULL;
    pending_list = p;

    // Process ACK
    ack_manager_process_ack(42, ERR_OK);
    TEST_ASSERT_EQUAL(1, mock_success_called);
    TEST_ASSERT_EQUAL(0, mock_nack_called);
    TEST_ASSERT_NULL(pending_list);  // Removed

    free(p);  // Cleanup (in real test, handle properly)
}

void test_ack_manager_process_nack(void) {
    ack_manager_init();

    pending_ack_t *p = malloc(sizeof(pending_ack_t));
    p->seq = 42;
    p->on_success = mock_on_success;
    p->on_nack = mock_on_nack;
    p->next = NULL;
    pending_list = p;

    ack_manager_process_ack(42, ERR_UNKNOWN_TYPE);
    TEST_ASSERT_EQUAL(0, mock_success_called);
    TEST_ASSERT_EQUAL(1, mock_nack_called);
    TEST_ASSERT_NULL(pending_list);

    free(p);
}

void test_ack_manager_no_match(void) {
    ack_manager_init();

    pending_ack_t *p = malloc(sizeof(pending_ack_t));
    p->seq = 42;
    p->on_success = mock_on_success;
    p->next = NULL;
    pending_list = p;

    ack_manager_process_ack(99, ERR_OK);  // Wrong seq
    TEST_ASSERT_EQUAL(0, mock_success_called);
    TEST_ASSERT_NOT_NULL(pending_list);  // Still there

    free(p);
}

// Note: For full testing, mock esp_timer_get_time() and vTaskDelay to simulate timeouts/retries.
// This requires more setup (e.g., CMock for FreeRTOS/ESP deps).

void setUp(void) {
    mock_success_called = 0;
    mock_nack_called = 0;
    mock_timeout_called = 0;
}

void tearDown(void) {
    // Cleanup pending_list if needed
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_ack_manager_init);
    RUN_TEST(test_ack_manager_add_and_process_ack);
    RUN_TEST(test_ack_manager_process_nack);
    RUN_TEST(test_ack_manager_no_match);
    return UNITY_END();
}