#include "../src/core.c"

#include <stdio.h>

static int result_is_sentinel(const vs_advance_result *result)
{
    return result->requested_ticks == UINT64_C(0x11) &&
           result->consumed_ticks == UINT64_C(0x22) &&
           result->total_ticks == UINT64_C(0x33) &&
           result->stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
           result->fault_kind == VS_GUEST_FAULT_UNKNOWN_OPCODE &&
           result->fault_pc == UINT32_C(0x44) &&
           result->fault_opcode == UINT32_C(0x55) &&
           result->fault_address == UINT32_C(0x66) &&
           result->fault_pc_valid == UINT32_C(0x77) &&
           result->fault_opcode_valid == UINT32_C(0x88) &&
           result->fault_address_valid == UINT32_C(0x99);
}

static vs_advance_result sentinel_result(void)
{
    return (vs_advance_result){
        UINT64_C(0x11), UINT64_C(0x22), UINT64_C(0x33), VS_ADVANCE_STOP_GUEST_FAULT,
        VS_GUEST_FAULT_UNKNOWN_OPCODE, UINT32_C(0x44), UINT32_C(0x55), UINT32_C(0x66),
        UINT32_C(0x77), UINT32_C(0x88), UINT32_C(0x99), 0, 0, 0, 0, 0
    };
}

static int test_running_overflow(void)
{
    static const uint8_t words[] = {UINT8_C(0xe0), UINT8_C(0x01)}; /* MOV #1,R0 */
    vs_instance *instance = NULL;
    vs_advance_result result = sentinel_result();
    uint64_t total_before;
    uint32_t pc_before;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance) != VS_OK ||
        vs_instance_load(instance, words, sizeof(words), 0U, 0U) != VS_OK) {
        goto done;
    }
    instance->diagnostic_ticks = UINT64_MAX - UINT64_C(2);
    total_before = instance->diagnostic_ticks;
    pc_before = instance->cpus[0].pc;
    if (vs_instance_advance(instance, UINT64_C(3), &result) != VS_OVERFLOW ||
        !result_is_sentinel(&result) || instance->diagnostic_ticks != total_before ||
        instance->cpus[0].pc != pc_before || instance->cpus[0].registers[0] != UINT32_C(0)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL) {
        (void)vs_instance_destroy(&instance);
    }
    return passed;
}

static int test_waiting_overflow(void)
{
    static const uint8_t words[] = {UINT8_C(0x00), UINT8_C(0x1b)}; /* SLEEP */
    vs_instance *instance = NULL;
    vs_advance_result result;
    uint64_t total_before;
    uint32_t pc_before;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance) != VS_OK ||
        vs_instance_load(instance, words, sizeof(words), 0U, 0U) != VS_OK ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        result.stop_reason != VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) {
        goto done;
    }
    instance->diagnostic_ticks = UINT64_MAX - UINT64_C(2);
    total_before = instance->diagnostic_ticks;
    pc_before = instance->cpus[0].pc;
    result = sentinel_result();
    if (vs_instance_advance(instance, UINT64_C(3), &result) != VS_OVERFLOW ||
        !result_is_sentinel(&result) || instance->diagnostic_ticks != total_before ||
        instance->cpus[0].pc != pc_before || !instance->cpus[0].waiting_for_interrupt) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL) {
        (void)vs_instance_destroy(&instance);
    }
    return passed;
}

static int test_faulted_overflow(void)
{
    static const uint8_t words[] = {UINT8_C(0xff), UINT8_C(0xff)};
    vs_instance *instance = NULL;
    vs_advance_result result;
    uint64_t total_before;
    uint32_t pc_before;
    vs_guest_fault fault_before;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance) != VS_OK ||
        vs_instance_load(instance, words, sizeof(words), 0U, 0U) != VS_OK ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        result.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT) {
        goto done;
    }
    instance->diagnostic_ticks = UINT64_MAX - UINT64_C(2);
    total_before = instance->diagnostic_ticks;
    pc_before = instance->cpus[0].pc;
    fault_before = instance->fault;
    result = sentinel_result();
    if (vs_instance_advance(instance, UINT64_C(3), &result) != VS_OVERFLOW ||
        !result_is_sentinel(&result) || instance->diagnostic_ticks != total_before ||
        instance->cpus[0].pc != pc_before || instance->fault.kind != fault_before.kind ||
        instance->fault.pc != fault_before.pc || instance->fault.opcode != fault_before.opcode ||
        instance->fault.opcode_valid != fault_before.opcode_valid) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL) {
        (void)vs_instance_destroy(&instance);
    }
    return passed;
}

static void report(const char *name, int passed, unsigned int number)
{
    (void)printf("%s %u - %s\n", passed ? "ok" : "not ok", number, name);
}

static int test_shared_preflight(void)
{
    static const uint8_t image[]={0,9,0,9,0,0x1b};
    for (unsigned int state=0;state<4;++state) {
        for (unsigned int counter=0;counter<2;++counter) {
            vs_instance *instance=NULL;
            vs_instance before;
            vs_advance_result result,sentinel;
            if (vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&instance)!=VS_OK ||
                vs_instance_load_shared(instance,image,sizeof(image),0,0)!=VS_OK) return 0;
            if (state==0) instance->image_loaded=0;
            if (state==2) {
                instance->cpus[0].waiting_for_interrupt=1;
                instance->cpus[1].waiting_for_interrupt=1;
            }
            if (state==3) {
                instance->fault.kind=VS_GUEST_FAULT_UNKNOWN_OPCODE;
                instance->fault_cpu=1;
            }
            /* Even terminal states preflight the entire request, with two
             * conservative instruction slots per requested timestamp. */
            instance->diagnostic_ticks=counter==0?UINT64_MAX-2:0;
            instance->instructions=counter==1?UINT64_MAX-5:0;
            (void)memcpy(&before,instance,sizeof(before));
            (void)memset(&result,0xa5,sizeof(result));
            (void)memcpy(&sentinel,&result,sizeof(sentinel));
            if (vs_instance_advance(instance,3,&result)!=VS_OVERFLOW ||
                memcmp(&before,instance,sizeof(before))!=0 ||
                memcmp(&sentinel,&result,sizeof(result))!=0) return 0;
            if (vs_instance_advance(instance,0,&result)!=VS_OK ||
                result.stop_reason!=VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
                result.fault_cpu_valid || result.consumed_ticks ||
                memcmp(&before,instance,sizeof(before))!=0) return 0;
            (void)vs_instance_destroy(&instance);
        }
    }
    vs_instance *instance=NULL;
    vs_advance_result result;
    if (vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&instance)!=VS_OK ||
        vs_instance_load_shared(instance,image,sizeof(image),0,0)!=VS_OK) return 0;
    instance->diagnostic_ticks=UINT64_MAX-3;
    instance->instructions=UINT64_MAX-6;
    if (vs_instance_advance(instance,3,&result)!=VS_OK ||
        result.total_ticks!=UINT64_MAX || result.total_instructions!=UINT64_MAX ||
        result.consumed_instructions!=6 || result.stop_reason!=VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) return 0;
    (void)vs_instance_destroy(&instance);
    return 1;
}

static int test_shared_fetch_permissions(void)
{
    const uint32_t addresses[]={1,0x06000000,0x05c00000,0x01000000};
    static const uint8_t sleep[]={0,0x1b};
    for(size_t i=0;i<4;++i) {
        vs_instance *instance=NULL;
        vs_advance_result result;
        if (vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&instance)!=VS_OK ||
            vs_instance_load_shared(instance,sleep,2,0,0)!=VS_OK) return 0;
        instance->cpus[0].pc=addresses[i];
        if (vs_instance_advance(instance,1,&result)!=VS_OK ||
            result.fault_kind!=(i==0?VS_GUEST_FAULT_FETCH_ALIGNMENT:VS_GUEST_FAULT_FETCH_RANGE) ||
            result.fault_cpu!=0 || !result.fault_cpu_valid || result.consumed_instructions!=1 ||
            instance->cpus[1].waiting_for_interrupt) return 0;
        (void)vs_instance_destroy(&instance);
    }
    return 1;
}

int main(void)
{
    int running = test_running_overflow();
    int waiting = test_waiting_overflow();
    int faulted = test_faulted_overflow();
    int shared = test_shared_preflight();
    int fetch = test_shared_fetch_permissions();

    (void)puts("TAP version 13");
    (void)puts("1..5");
    report("running total overflow preserves result and machine", running, 1U);
    report("waiting total overflow checks the full request", waiting, 2U);
    report("faulted total overflow checks the full request", faulted, 3U);
    report("shared counter overflow preserves full state in every terminal mode", shared, 4U);
    report("shared instruction fetch excludes data windows and misalignment", fetch, 5U);
    return running && waiting && faulted && shared && fetch ? 0 : 1;
}
