#include "virtuasaturn/core.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static const char *failure_detail = "no detail";
static char result_detail[256];

static int create_instance(vs_instance **instance)
{
    return vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, instance) == VS_OK;
}

static int destroy_instance(vs_instance **instance)
{
    return vs_instance_destroy(instance) == VS_OK && *instance == NULL;
}

static int result_is(const vs_advance_result *result,
                     uint64_t requested,
                     uint64_t consumed,
                     uint64_t total,
                     vs_advance_stop_reason reason)
{
    return result->requested_ticks == requested && result->consumed_ticks == consumed &&
           result->total_ticks == total && result->stop_reason == reason;
}

static int test_copied_image_and_waiting(void)
{
    static const uint8_t words[] = {
        UINT8_C(0xe0), UINT8_C(0x07), /* MOV #7,R0 */
        UINT8_C(0xe1), UINT8_C(0x40), /* MOV #64,R1 */
        UINT8_C(0x21), UINT8_C(0x02), /* MOV.L R0,@R1 */
        UINT8_C(0x00), UINT8_C(0x1b)  /* SLEEP */
    };
    uint8_t caller_image[sizeof(words)];
    uint8_t observation[4] = {UINT8_C(0xaa), UINT8_C(0xaa), UINT8_C(0xaa), UINT8_C(0xaa)};
    vs_advance_result result;
    vs_instance *instance = NULL;
    int passed = 0;

    (void)memcpy(caller_image, words, sizeof(words));
    if (!create_instance(&instance)) {
        failure_detail = "instance creation failed";
        return 0;
    }
    if (vs_instance_load(instance, caller_image, sizeof(caller_image), 0U, 0U) != VS_OK) {
        failure_detail = "copied image load was refused";
        goto done;
    }
    caller_image[0] = UINT8_C(0xff);
    if (vs_instance_advance(instance, UINT64_C(8), &result) != VS_OK ||
        !result_is(&result, UINT64_C(8), UINT64_C(4), UINT64_C(4),
                   VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT)) {
        failure_detail = "expected four synthetic dispatch ticks and a SLEEP waiting stop";
        goto done;
    }
    if (vs_instance_read_memory(instance, UINT32_C(64), observation, sizeof(observation)) != VS_OK ||
        observation[0] != UINT8_C(0) || observation[1] != UINT8_C(0) ||
        observation[2] != UINT8_C(0) || observation[3] != UINT8_C(7)) {
        failure_detail = "expected copied instruction bytes to store big-endian 00 00 00 07";
        goto done;
    }
    if (vs_instance_advance(instance, UINT64_C(8), &result) != VS_OK ||
        !result_is(&result, UINT64_C(8), UINT64_C(0), UINT64_C(4),
                   VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT)) {
        failure_detail = "waiting advance should consume zero and preserve total ticks";
        goto done;
    }
    passed = 1;
done:
    (void)destroy_instance(&instance);
    return passed;
}

static int test_instruction_semantics_and_guest_stores(void)
{
    static const uint8_t words[] = {
        UINT8_C(0xe1), UINT8_C(0xff), /* MOV #-1,R1 */
        UINT8_C(0xe0), UINT8_C(0x40), /* MOV #64,R0 */
        UINT8_C(0x20), UINT8_C(0x12), /* MOV.L R1,@R0 */
        UINT8_C(0x71), UINT8_C(0x01), /* ADD #1,R1 */
        UINT8_C(0xe0), UINT8_C(0x44), /* MOV #68,R0 */
        UINT8_C(0x20), UINT8_C(0x12), /* MOV.L R1,@R0 */
        UINT8_C(0xe2), UINT8_C(0x7f), /* MOV #127,R2 */
        UINT8_C(0x63), UINT8_C(0x23), /* MOV R2,R3 */
        UINT8_C(0xe0), UINT8_C(0x48), /* MOV #72,R0 */
        UINT8_C(0x20), UINT8_C(0x32), /* MOV.L R3,@R0 */
        UINT8_C(0x72), UINT8_C(0x01), /* ADD #1,R2 */
        UINT8_C(0xe0), UINT8_C(0x4c), /* MOV #76,R0 */
        UINT8_C(0x20), UINT8_C(0x22), /* MOV.L R2,@R0 */
        UINT8_C(0x64), UINT8_C(0x02), /* MOV.L @R0,R4 */
        UINT8_C(0xe0), UINT8_C(0x50), /* MOV #80,R0 */
        UINT8_C(0x20), UINT8_C(0x42), /* MOV.L R4,@R0 */
        UINT8_C(0x00), UINT8_C(0x09), /* NOP */
        UINT8_C(0x00), UINT8_C(0x1b)  /* SLEEP */
    };
    static const uint8_t expected[5][4] = {
        {UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff)},
        {UINT8_C(0x00), UINT8_C(0x00), UINT8_C(0x00), UINT8_C(0x00)},
        {UINT8_C(0x00), UINT8_C(0x00), UINT8_C(0x00), UINT8_C(0x7f)},
        {UINT8_C(0x00), UINT8_C(0x00), UINT8_C(0x00), UINT8_C(0x80)},
        {UINT8_C(0x00), UINT8_C(0x00), UINT8_C(0x00), UINT8_C(0x80)}
    };
    static const uint32_t addresses[5] = {64U, 68U, 72U, 76U, 80U};
    uint8_t observed[4];
    vs_advance_result result;
    vs_instance *instance = NULL;
    vs_status status;
    int passed = 0;

    if (!create_instance(&instance)) {
        failure_detail = "instance creation failed";
        return 0;
    }
    if (vs_instance_load(instance, words, sizeof(words), 0U, 0U) != VS_OK) {
        failure_detail = "literal diagnostic image load failed";
        goto done;
    }
    result = (vs_advance_result){0};
    status = vs_instance_advance(instance, UINT64_C(64), &result);
    if (status != VS_OK ||
        !result_is(&result, UINT64_C(64), UINT64_C(18), UINT64_C(18),
                   VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT)) {
        (void)snprintf(result_detail, sizeof(result_detail),
                       "expected wait after 18 dispatches; status=%d stop=%d fault=%d pc=%" PRIu32
                       " opcode=0x%04" PRIx32 " consumed=%" PRIu64 " total=%" PRIu64,
                       (int)status, (int)result.stop_reason, (int)result.fault_kind,
                       result.fault_pc, result.fault_opcode, result.consumed_ticks, result.total_ticks);
        failure_detail = result_detail;
        goto done;
    }
    for (size_t index = 0; index < 5U; ++index) {
        if (vs_instance_read_memory(instance, addresses[index], observed, sizeof(observed)) != VS_OK ||
            observed[0] != expected[index][0] || observed[1] != expected[index][1] ||
            observed[2] != expected[index][2] || observed[3] != expected[index][3]) {
            failure_detail = "literal SH-2 arithmetic or load/store result bytes differed";
            goto done;
        }
    }
    passed = 1;
done:
    (void)destroy_instance(&instance);
    return passed;
}

static int test_exact_and_chunked_budgets(void)
{
    static const uint8_t words[] = {
        UINT8_C(0xe1), UINT8_C(0x07), /* MOV #7,R1 */
        UINT8_C(0xe2), UINT8_C(0x40), /* MOV #64,R2 */
        UINT8_C(0x22), UINT8_C(0x12), /* MOV.L R1,@R2 */
        UINT8_C(0x00), UINT8_C(0x1b)  /* SLEEP */
    };
    uint8_t exact_observation[4];
    uint8_t chunked_observation[4];
    vs_advance_result exact;
    vs_advance_result chunk;
    vs_instance *exact_instance = NULL;
    vs_instance *chunked_instance = NULL;
    int passed = 0;

    if (!create_instance(&exact_instance) || !create_instance(&chunked_instance)) {
        failure_detail = "instance creation failed";
        goto done;
    }
    if (vs_instance_load(exact_instance, words, sizeof(words), 0U, 0U) != VS_OK ||
        vs_instance_load(chunked_instance, words, sizeof(words), 0U, 0U) != VS_OK) {
        failure_detail = "image load failed";
        goto done;
    }
    if (vs_instance_advance(exact_instance, UINT64_C(4), &exact) != VS_OK ||
        !result_is(&exact, UINT64_C(4), UINT64_C(4), UINT64_C(4),
                   VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT)) {
        failure_detail = "exact budget should stop after SLEEP with four ticks";
        goto done;
    }
    if (vs_instance_advance(chunked_instance, UINT64_C(1), &chunk) != VS_OK ||
        !result_is(&chunk, UINT64_C(1), UINT64_C(1), UINT64_C(1),
                   VS_ADVANCE_STOP_BUDGET_EXHAUSTED)) {
        failure_detail = "first chunk should consume exactly one instruction";
        goto done;
    }
    if (vs_instance_advance(chunked_instance, UINT64_C(2), &chunk) != VS_OK ||
        !result_is(&chunk, UINT64_C(2), UINT64_C(2), UINT64_C(3),
                   VS_ADVANCE_STOP_BUDGET_EXHAUSTED)) {
        failure_detail = "second chunk should reach the completed store";
        goto done;
    }
    if (vs_instance_advance(chunked_instance, UINT64_C(1), &chunk) != VS_OK ||
        !result_is(&chunk, UINT64_C(1), UINT64_C(1), UINT64_C(4),
                   VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT)) {
        failure_detail = "last chunk should match the exact SLEEP stop";
        goto done;
    }
    if (vs_instance_read_memory(exact_instance, 64U, exact_observation, sizeof(exact_observation)) != VS_OK ||
        vs_instance_read_memory(chunked_instance, 64U, chunked_observation,
                                sizeof(chunked_observation)) != VS_OK ||
        exact_observation[0] != chunked_observation[0] ||
        exact_observation[1] != chunked_observation[1] ||
        exact_observation[2] != chunked_observation[2] ||
        exact_observation[3] != chunked_observation[3] || exact_observation[3] != UINT8_C(7)) {
        failure_detail = "exact and chunked execution should expose identical stores";
        goto done;
    }
    passed = 1;
done:
    if (exact_instance != NULL) {
        (void)destroy_instance(&exact_instance);
    }
    if (chunked_instance != NULL) {
        (void)destroy_instance(&chunked_instance);
    }
    return passed;
}

static int test_no_image_and_advance_preflight(void)
{
    vs_instance *instance = NULL;
    vs_advance_result result = {
        UINT64_C(0x11), UINT64_C(0x22), UINT64_C(0x33), VS_ADVANCE_STOP_GUEST_FAULT,
        VS_GUEST_FAULT_UNKNOWN_OPCODE, UINT32_C(0x44), UINT32_C(0x55), UINT32_C(0x66),
        UINT32_C(0x77), UINT32_C(0x88), UINT32_C(0x99), 0, 0, 0, 0, 0
    };
    vs_advance_result expected = result;
    int passed = 0;

    if (!create_instance(&instance)) {
        failure_detail = "instance creation failed";
        return 0;
    }
    if (vs_instance_advance(instance, UINT64_C(0), &result) != VS_OK ||
        !result_is(&result, 0U, 0U, 0U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED)) {
        failure_detail = "zero budget must be a no-op even without an image";
        goto done;
    }
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !result_is(&result, 1U, 0U, 0U, VS_ADVANCE_STOP_NO_IMAGE)) {
        failure_detail = "positive budget without an image must report NO_IMAGE and consume zero";
        goto done;
    }
    result = expected;
    if (vs_instance_advance(instance, VS_DIAGNOSTIC_TICKS_PER_CALL + UINT64_C(1), &result) !=
            VS_LIMIT_EXCEEDED ||
        result.requested_ticks != expected.requested_ticks ||
        result.consumed_ticks != expected.consumed_ticks || result.total_ticks != expected.total_ticks ||
        result.stop_reason != expected.stop_reason || result.fault_kind != expected.fault_kind ||
        result.fault_pc != expected.fault_pc || result.fault_opcode != expected.fault_opcode ||
        result.fault_address != expected.fault_address || result.fault_pc_valid != expected.fault_pc_valid ||
        result.fault_opcode_valid != expected.fault_opcode_valid ||
        result.fault_address_valid != expected.fault_address_valid) {
        failure_detail = "oversized budget should refuse without touching result storage";
        goto done;
    }
    if (vs_instance_advance(instance, UINT64_MAX, &result) != VS_LIMIT_EXCEEDED ||
        result.requested_ticks != expected.requested_ticks || result.consumed_ticks != expected.consumed_ticks ||
        result.total_ticks != expected.total_ticks || result.stop_reason != expected.stop_reason) {
        failure_detail = "UINT64_MAX budget should be refused before result mutation";
        goto done;
    }
    if (vs_instance_advance(instance, 1U, NULL) != VS_INVALID_ARGUMENT ||
        vs_instance_advance(NULL, 1U, &result) != VS_INVALID_ARGUMENT) {
        failure_detail = "null instance or result should be refused";
        goto done;
    }
    passed = 1;
done:
    (void)destroy_instance(&instance);
    return passed;
}

static int test_invalid_load_and_read_preservation(void)
{
    static const uint8_t old_image[] = {
        UINT8_C(0xe0), UINT8_C(0x09), /* MOV #9,R0 */
        UINT8_C(0x00), UINT8_C(0x1b)  /* SLEEP */
    };
    static const uint8_t replacement[] = {UINT8_C(0xe0), UINT8_C(0x07)};
    uint8_t too_large[VS_DIAGNOSTIC_IMAGE_CAPACITY + 1U] = {0};
    uint8_t sentinel[4] = {UINT8_C(0xaa), UINT8_C(0xbb), UINT8_C(0xcc), UINT8_C(0xdd)};
    uint8_t observation[4];
    vs_advance_result result;
    vs_instance *instance = NULL;
    int passed = 0;

    if (!create_instance(&instance) || vs_instance_load(instance, old_image, sizeof(old_image), 0U, 0U) != VS_OK) {
        failure_detail = "valid original image setup failed";
        goto done;
    }
    if (vs_instance_load(instance, NULL, sizeof(replacement), 0U, 0U) != VS_INVALID_ARGUMENT ||
        vs_instance_load(instance, replacement, 0U, 0U, 0U) != VS_INVALID_ARGUMENT ||
        vs_instance_load(instance, replacement, 1U, 0U, 0U) != VS_INVALID_ARGUMENT ||
        vs_instance_load(instance, replacement, sizeof(replacement), 1U, 0U) != VS_INVALID_ARGUMENT ||
        vs_instance_load(instance, replacement, sizeof(replacement), 0U, 1U) != VS_INVALID_ARGUMENT ||
        vs_instance_load(instance, replacement, sizeof(replacement), 0U, 2U) != VS_INVALID_ARGUMENT ||
        vs_instance_load(instance, replacement, sizeof(replacement), UINT32_MAX - 1U, UINT32_MAX - 1U) !=
            VS_INVALID_ARGUMENT ||
        vs_instance_load(instance, too_large, sizeof(too_large), 0U, 0U) != VS_LIMIT_EXCEEDED) {
        failure_detail = "malformed, out-of-range, or over-capacity image was not refused with its typed status";
        goto done;
    }
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !result_is(&result, 1U, 1U, 1U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED)) {
        failure_detail = "invalid replacement changed the prior runnable image";
        goto done;
    }
    if (vs_instance_read_memory(instance, UINT32_MAX, sentinel, sizeof(sentinel)) != VS_INVALID_ARGUMENT ||
        sentinel[0] != UINT8_C(0xaa) || sentinel[1] != UINT8_C(0xbb) ||
        sentinel[2] != UINT8_C(0xcc) || sentinel[3] != UINT8_C(0xdd) ||
        vs_instance_read_memory(instance, 4096U, sentinel, 1U) != VS_INVALID_ARGUMENT ||
        vs_instance_read_memory(instance, UINT32_MAX - 1U, sentinel, 8U) != VS_INVALID_ARGUMENT ||
        vs_instance_read_memory(instance, 0U, NULL, 1U) != VS_INVALID_ARGUMENT ||
        vs_instance_read_memory(instance, 4096U, NULL, 0U) != VS_OK ||
        vs_instance_read_memory(instance, UINT32_MAX, NULL, 0U) != VS_INVALID_ARGUMENT) {
        failure_detail = "invalid read ranges or null output modified/accepted caller storage";
        goto done;
    }
    if (vs_instance_read_memory(instance, 0U, observation, sizeof(observation)) != VS_OK ||
        vs_instance_advance(instance, 0U, &result) != VS_OK || result.total_ticks != 1U ||
        vs_instance_read_memory(instance, 0U, observation, sizeof(observation)) != VS_OK) {
        failure_detail = "valid read should be observational and zero-budget advance should preserve time";
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL) {
        (void)destroy_instance(&instance);
    }
    return passed;
}

static int test_sticky_guest_fault_and_prior_commit(void)
{
    static const uint8_t words[] = {
        UINT8_C(0xe0), UINT8_C(0x07), /* MOV #7,R0 */
        UINT8_C(0xe1), UINT8_C(0x40), /* MOV #64,R1 */
        UINT8_C(0x21), UINT8_C(0x02), /* MOV.L R0,@R1 */
        UINT8_C(0xff), UINT8_C(0xff)  /* unsupported opcode */
    };
    uint8_t observation[4];
    vs_advance_result result;
    vs_instance *instance = NULL;
    int passed = 0;

    if (!create_instance(&instance) || vs_instance_load(instance, words, sizeof(words), 0U, 0U) != VS_OK) {
        failure_detail = "fault diagnostic setup failed";
        goto done;
    }
    if (vs_instance_advance(instance, UINT64_C(8), &result) != VS_OK ||
        !result_is(&result, 8U, 4U, 4U, VS_ADVANCE_STOP_GUEST_FAULT) ||
        result.fault_kind != VS_GUEST_FAULT_UNKNOWN_OPCODE || result.fault_pc != 6U ||
        result.fault_pc_valid != 1U || result.fault_opcode != UINT32_C(0xffff) ||
        result.fault_opcode_valid != 1U || result.fault_address_valid != 0U) {
        failure_detail = "unsupported opcode must charge one attempt and identify its unadvanced PC/opcode";
        goto done;
    }
    if (vs_instance_read_memory(instance, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[0] != UINT8_C(0) || observation[1] != UINT8_C(0) ||
        observation[2] != UINT8_C(0) || observation[3] != UINT8_C(7)) {
        failure_detail = "guest fault must retain prior successful store commits";
        goto done;
    }
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !result_is(&result, 1U, 0U, 4U, VS_ADVANCE_STOP_GUEST_FAULT) ||
        result.fault_kind != VS_GUEST_FAULT_UNKNOWN_OPCODE || result.fault_pc != 6U) {
        failure_detail = "sticky fault should consume zero on subsequent advance";
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL) {
        (void)destroy_instance(&instance);
    }
    return passed;
}

static int test_data_faults_are_atomic(void)
{
    static const uint8_t unaligned[] = {
        UINT8_C(0xe0), UINT8_C(0x41), /* MOV #65,R0 */
        UINT8_C(0xe1), UINT8_C(0x07), /* MOV #7,R1 */
        UINT8_C(0x20), UINT8_C(0x12)  /* MOV.L R1,@R0 */
    };
    static const uint8_t out_of_range[] = {
        UINT8_C(0xe0), UINT8_C(0xfc), /* MOV #-4,R0 */
        UINT8_C(0xe1), UINT8_C(0x07), /* MOV #7,R1 */
        UINT8_C(0x20), UINT8_C(0x12)  /* MOV.L R1,@R0 */
    };
    uint8_t observation[4] = {UINT8_C(0xaa), UINT8_C(0xaa), UINT8_C(0xaa), UINT8_C(0xaa)};
    vs_advance_result result;
    vs_instance *instance = NULL;
    int passed = 0;

    if (!create_instance(&instance) || vs_instance_load(instance, unaligned, sizeof(unaligned), 0U, 0U) != VS_OK) {
        failure_detail = "unaligned data fault setup failed";
        goto done;
    }
    if (vs_instance_advance(instance, 8U, &result) != VS_OK ||
        !result_is(&result, 8U, 3U, 3U, VS_ADVANCE_STOP_GUEST_FAULT) ||
        result.fault_kind != VS_GUEST_FAULT_DATA_ALIGNMENT || result.fault_pc != 4U ||
        result.fault_opcode != UINT32_C(0x2012) || result.fault_address != 65U ||
        result.fault_address_valid != 1U) {
        failure_detail = "misaligned MOV.L should fault after charging without advancing its PC";
        goto done;
    }
    if (vs_instance_read_memory(instance, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[0] != UINT8_C(0) || observation[1] != UINT8_C(0) ||
        observation[2] != UINT8_C(0) || observation[3] != UINT8_C(0)) {
        failure_detail = "faulting store partially changed guest memory";
        goto done;
    }
    if (vs_instance_load(instance, out_of_range, sizeof(out_of_range), 0U, 0U) != VS_OK ||
        vs_instance_advance(instance, 8U, &result) != VS_OK ||
        !result_is(&result, 8U, 3U, 3U, VS_ADVANCE_STOP_GUEST_FAULT) ||
        result.fault_kind != VS_GUEST_FAULT_DATA_RANGE || result.fault_address != UINT32_C(0xfffffffc) ||
        result.fault_address_valid != 1U) {
        failure_detail = "out-of-range MOV.L must be a distinct atomic guest fault";
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL) {
        (void)destroy_instance(&instance);
    }
    return passed;
}

static int test_fetch_range_fault_is_charged(void)
{
    static const uint8_t last_word[] = {UINT8_C(0xe0), UINT8_C(0x01)}; /* MOV #1,R0 */
    vs_advance_result result;
    vs_instance *instance = NULL;
    int passed = 0;

    if (!create_instance(&instance) ||
        vs_instance_load(instance, last_word, sizeof(last_word), UINT32_C(4094), UINT32_C(4094)) != VS_OK) {
        failure_detail = "last-address fetch setup failed";
        goto done;
    }
    if (vs_instance_advance(instance, 2U, &result) != VS_OK ||
        !result_is(&result, 2U, 2U, 2U, VS_ADVANCE_STOP_GUEST_FAULT) ||
        result.fault_kind != VS_GUEST_FAULT_FETCH_RANGE || result.fault_pc != UINT32_C(4096) ||
        result.fault_opcode_valid != 0U || result.fault_address != UINT32_C(4096) ||
        result.fault_address_valid != 1U) {
        failure_detail = "first instruction should commit; following out-of-range fetch charges one fault tick";
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL) {
        (void)destroy_instance(&instance);
    }
    return passed;
}

static int test_nop_preserves_memory_and_charges_one_tick(void)
{
    static const uint8_t words[] = {
        UINT8_C(0xe0), UINT8_C(0x03), /* MOV #3,R0 */
        UINT8_C(0x00), UINT8_C(0x09), /* NOP */
        UINT8_C(0x00), UINT8_C(0x1b)  /* SLEEP */
    };
    uint8_t before[4];
    uint8_t after[4];
    vs_advance_result result;
    vs_instance *instance = NULL;
    int passed = 0;

    if (!create_instance(&instance) || vs_instance_load(instance, words, sizeof(words), 0U, 0U) != VS_OK ||
        vs_instance_read_memory(instance, 128U, before, sizeof(before)) != VS_OK ||
        vs_instance_advance(instance, 1U, &result) != VS_OK ||
        !result_is(&result, 1U, 1U, 1U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED)) {
        failure_detail = "NOP diagnostic setup or preceding MOV failed";
        goto done;
    }
    if (vs_instance_advance(instance, 1U, &result) != VS_OK ||
        !result_is(&result, 1U, 1U, 2U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED) ||
        vs_instance_read_memory(instance, 128U, after, sizeof(after)) != VS_OK ||
        before[0] != after[0] || before[1] != after[1] || before[2] != after[2] || before[3] != after[3]) {
        failure_detail = "NOP should change no memory and consume exactly one synthetic dispatch tick";
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL) {
        (void)destroy_instance(&instance);
    }
    return passed;
}

static int test_reset_replacement_and_instance_isolation(void)
{
    static const uint8_t writes_nine[] = {
        UINT8_C(0xe0), UINT8_C(0x09), /* MOV #9,R0 */
        UINT8_C(0xe1), UINT8_C(0x40), /* MOV #64,R1 */
        UINT8_C(0x21), UINT8_C(0x02), /* MOV.L R0,@R1 */
        UINT8_C(0x00), UINT8_C(0x1b)  /* SLEEP */
    };
    static const uint8_t writes_five[] = {
        UINT8_C(0xe0), UINT8_C(0x05), /* MOV #5,R0 */
        UINT8_C(0xe1), UINT8_C(0x40), /* MOV #64,R1 */
        UINT8_C(0x21), UINT8_C(0x02), /* MOV.L R0,@R1 */
        UINT8_C(0x00), UINT8_C(0x1b)  /* SLEEP */
    };
    static const uint8_t store_zero_register[] = {
        UINT8_C(0xe0), UINT8_C(0x40), /* MOV #64,R0 */
        UINT8_C(0x20), UINT8_C(0x12)  /* MOV.L R1,@R0; load/replacement starts with zero registers */
    };
    static const uint8_t unsupported[] = {UINT8_C(0xff), UINT8_C(0xff)};
    uint8_t observation[4];
    vs_advance_result result;
    vs_instance_state state;
    vs_instance *instance_a = NULL;
    vs_instance *instance_b = NULL;
    int passed = 0;

    if (!create_instance(&instance_a) || !create_instance(&instance_b) ||
        vs_instance_load(instance_a, writes_nine, sizeof(writes_nine), 0U, 0U) != VS_OK ||
        vs_instance_load(instance_b, writes_five, sizeof(writes_five), 0U, 0U) != VS_OK) {
        failure_detail = "two-instance setup failed";
        goto done;
    }
    if (vs_instance_advance(instance_a, 4U, &result) != VS_OK ||
        vs_instance_read_memory(instance_a, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[3] != UINT8_C(9) ||
        vs_instance_read_memory(instance_b, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[0] != UINT8_C(0) || observation[3] != UINT8_C(0)) {
        failure_detail = "advance and guest RAM in one instance affected the other";
        goto done;
    }
    if (vs_instance_advance(instance_b, 4U, &result) != VS_OK ||
        vs_instance_read_memory(instance_b, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[3] != UINT8_C(5) ||
        vs_instance_read_memory(instance_a, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[3] != UINT8_C(9)) {
        failure_detail = "guest RAM stores did not remain isolated across instances";
        goto done;
    }
    if (vs_instance_reset(instance_a) != VS_OK || vs_instance_get_state(instance_a, &state) != VS_OK ||
        state.reset_generation != UINT64_C(1) ||
        vs_instance_read_memory(instance_a, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[0] != 0U || observation[1] != 0U || observation[2] != 0U || observation[3] != 0U ||
        vs_instance_advance(instance_a, 1U, &result) != VS_OK ||
        !result_is(&result, 1U, 0U, 0U, VS_ADVANCE_STOP_NO_IMAGE)) {
        failure_detail = "reset should clear RAM, image, wait/fault and total ticks while preserving generation";
        goto done;
    }
    if (vs_instance_load(instance_a, unsupported, sizeof(unsupported), 0U, 0U) != VS_OK ||
        vs_instance_advance(instance_a, 1U, &result) != VS_OK ||
        result.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT ||
        vs_instance_reset(instance_a) != VS_OK || vs_instance_get_state(instance_a, &state) != VS_OK ||
        state.reset_generation != UINT64_C(2) ||
        vs_instance_advance(instance_a, 1U, &result) != VS_OK ||
        !result_is(&result, 1U, 0U, 0U, VS_ADVANCE_STOP_NO_IMAGE)) {
        failure_detail = "reset should clear a sticky guest fault and restart total ticks";
        goto done;
    }
    if (vs_instance_load(instance_b, store_zero_register, sizeof(store_zero_register), 0U, 0U) != VS_OK ||
        vs_instance_read_memory(instance_b, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[3] != UINT8_C(0) ||
        vs_instance_advance(instance_b, 2U, &result) != VS_OK ||
        !result_is(&result, 2U, 2U, 2U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED) ||
        vs_instance_read_memory(instance_b, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[0] != UINT8_C(0) || observation[1] != UINT8_C(0) ||
        observation[2] != UINT8_C(0) || observation[3] != UINT8_C(0)) {
        failure_detail = "successful replacement should clear memory/registers/wait/fault and restart total ticks";
        goto done;
    }
    if (vs_instance_load(instance_b, writes_five, sizeof(writes_five), 0U, 0U) != VS_OK ||
        vs_instance_advance(instance_b, 4U, &result) != VS_OK ||
        !result_is(&result, 4U, 4U, 4U, VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) ||
        vs_instance_destroy(&instance_a) != VS_OK || instance_a != NULL ||
        vs_instance_advance(instance_b, 1U, &result) != VS_OK ||
        !result_is(&result, 1U, 0U, 4U, VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) ||
        vs_instance_read_memory(instance_b, 64U, observation, sizeof(observation)) != VS_OK ||
        observation[3] != UINT8_C(5)) {
        failure_detail = "destroying one instance should leave the other waiting with independent RAM";
        goto done;
    }
    passed = 1;
done:
    if (instance_a != NULL) {
        (void)destroy_instance(&instance_a);
    }
    if (instance_b != NULL) {
        (void)destroy_instance(&instance_b);
    }
    return passed;
}

static int test_direct_tst_literals(void)
{
    /* Literal 0xc800/01/80/ff, independent of assembler and encoder. */
    static const uint16_t opcodes[]={0xc800,0xc801,0xc801,0xc880,0xc880,0xc8ff,0xc8ff};
    static const uint32_t operands[]={0xffffffff,0x100,1,0x80,0xffffff00,0x100,0xff};
    static const uint32_t expected_t[]={1,1,0,0,1,1,0};
    for(size_t k=0;k<sizeof opcodes/sizeof opcodes[0];k++) {
        uint8_t image[40]={0},observed[8]; vs_instance *m=NULL; vs_advance_result result;
        uint16_t instructions[]={0xd007,0xd108,opcodes[k],0xe200,0x8b01,0xe201,0x0009,
                                 0x2102,0x7104,0x2122,0xaffe,0x0009};
        for(size_t j=0;j<sizeof instructions/sizeof instructions[0];j++) {
            image[j*2]=(uint8_t)(instructions[j]>>8); image[j*2+1]=(uint8_t)instructions[j];
        }
        for(size_t j=0;j<4;j++)image[32+j]=(uint8_t)(operands[k]>>(24-j*8));
        image[36]=6; image[37]=2; /* result address 0x06020000 */
        int ok=vs_instance_create(VS_PROFILE_DIRECT_LOAD,&m)==VS_OK &&
            vs_instance_load_direct(m,image,sizeof image,0x06004000,0x06004000)==VS_OK &&
            vs_instance_advance(m,20,&result)==VS_OK && result.consumed_ticks==20 &&
            result.fault_kind==VS_GUEST_FAULT_NONE &&
            vs_instance_read_memory(m,0x06020000,observed,sizeof observed)==VS_OK &&
            memcmp(observed,image+32,4)==0 && observed[4]==0 && observed[5]==0 &&
            observed[6]==0 && observed[7]==expected_t[k];
        vs_instance_destroy(&m);
        if(!ok) {failure_detail="literal TST must zero-extend, preserve R0 and branch on both T outcomes";return 0;}
    }
    for(unsigned profile=1;profile<=2;profile++) {
        const uint8_t image[]={0xe0,0,0xc8,0}; vs_instance *m=NULL; vs_advance_result result;
        int ok=vs_instance_create((vs_profile_id)profile,&m)==VS_OK;
        ok=ok && (profile==1?vs_instance_load(m,image,sizeof image,0,0):
                            vs_instance_load_shared(m,image,sizeof image,0,0))==VS_OK;
        ok=ok && vs_instance_advance(m,8,&result)==VS_OK && result.fault_kind==VS_GUEST_FAULT_UNKNOWN_OPCODE;
        vs_instance_destroy(&m);
        if(!ok) {failure_detail="TST must remain unadmitted in profiles 1 and 2";return 0;}
    }
    return 1;
}

static void report(const char *name, int passed)
{
    static unsigned int test_number = 0U;

    test_number += 1U;
    (void)printf("%s %u - %s\n", passed ? "ok" : "not ok", test_number, name);
    if (!passed) {
        (void)printf("# actual: %s\n", failure_detail);
    }
}

int main(void)
{
    int failures = 0;
    int passed;

    (void)puts("TAP version 13");
    (void)puts("1..11");
#define RUN_TEST(name, function) \
    do { \
        failure_detail = "no detail"; \
        passed = function(); \
        report((name), passed); \
        failures += passed ? 0 : 1; \
    } while (0)
    RUN_TEST("copied image stores a value and SLEEP remains waiting", test_copied_image_and_waiting);
    RUN_TEST("signed immediates, wrapping ADD, MOV and MOV.L produce guest results",
             test_instruction_semantics_and_guest_stores);
    RUN_TEST("exact and chunked budgets produce the same completed stores", test_exact_and_chunked_budgets);
    RUN_TEST("zero/no-image stops and advance refusals preserve outputs", test_no_image_and_advance_preflight);
    RUN_TEST("invalid load/read ranges preserve the runnable image and caller bytes",
             test_invalid_load_and_read_preservation);
    RUN_TEST("guest faults charge once, stay sticky and retain earlier stores",
             test_sticky_guest_fault_and_prior_commit);
    RUN_TEST("misaligned and out-of-range stores fault without partial writes", test_data_faults_are_atomic);
    RUN_TEST("out-of-range fetch charges one fault tick", test_fetch_range_fault_is_charged);
    RUN_TEST("NOP preserves memory while consuming one dispatch tick", test_nop_preserves_memory_and_charges_one_tick);
    RUN_TEST("reset, replacement and instance RAM remain independent", test_reset_replacement_and_instance_isolation);
    RUN_TEST("direct-load TST literals preserve R0 and earlier profiles", test_direct_tst_literals);
#undef RUN_TEST
    return failures == 0 ? 0 : 1;
}
