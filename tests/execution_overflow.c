#include "../src/core.c"
#include "../src/onchip.c"
#include "../src/vdp2.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"

#include <stdio.h>
#include <stdlib.h>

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
    /* Heap snapshot: the instance is several MiB, too large for a stack copy. */
    vs_instance *before=malloc(sizeof *before);
    vs_instance *instance=NULL;
    int passed=0;
    if (before==NULL) return 0;
    for (unsigned int state=0;state<4;++state) {
        for (unsigned int counter=0;counter<2;++counter) {
            vs_advance_result result,sentinel;
            if (vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&instance)!=VS_OK ||
                vs_instance_load_shared(instance,image,sizeof(image),0,0)!=VS_OK) goto done;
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
            (void)memcpy(before,instance,sizeof *before);
            (void)memset(&result,0xa5,sizeof(result));
            (void)memcpy(&sentinel,&result,sizeof(sentinel));
            if (vs_instance_advance(instance,3,&result)!=VS_OVERFLOW ||
                memcmp(before,instance,sizeof *before)!=0 ||
                memcmp(&sentinel,&result,sizeof(result))!=0) goto done;
            if (vs_instance_advance(instance,0,&result)!=VS_OK ||
                result.stop_reason!=VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
                result.fault_cpu_valid || result.consumed_ticks ||
                memcmp(before,instance,sizeof *before)!=0) goto done;
            (void)vs_instance_destroy(&instance);
        }
    }
    vs_advance_result result;
    if (vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&instance)!=VS_OK ||
        vs_instance_load_shared(instance,image,sizeof(image),0,0)!=VS_OK) goto done;
    instance->diagnostic_ticks=UINT64_MAX-3;
    instance->instructions=UINT64_MAX-6;
    if (vs_instance_advance(instance,3,&result)!=VS_OK ||
        result.total_ticks!=UINT64_MAX || result.total_instructions!=UINT64_MAX ||
        result.consumed_instructions!=6 || result.stop_reason!=VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) goto done;
    passed=1;
done:
    if (instance!=NULL) (void)vs_instance_destroy(&instance);
    free(before);
    return passed;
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

static int test_media_counter_limits(void)
{
    static const uint8_t image[]={0,9,0,0x1b};
    const vs_media_track track={0,8};
    const vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{0x41},&track,1};
    const vs_input_event event={4,5};
    const vs_scu_transfer transfer={5,0x06000000,0x05c00000,4};
    vs_instance *m=NULL;
    /* Heap snapshot: the instance is several MiB, too large for a stack copy. */
    vs_instance *before=malloc(sizeof *before);
    vs_media_ticket ready,pending,out,sentinel={{0xa5},11,22,33,44};
    uint8_t bytes[2048],readback[2048];
    size_t size=77;
    int passed=0;
    (void)memset(bytes,0x5a,sizeof(bytes));
    if(before==NULL ||
       vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&m)!=VS_OK ||
       vs_instance_load_shared(m,image,sizeof(image),0,0)!=VS_OK ||
       vs_instance_schedule_input(m,&event,1)!=VS_OK ||
       vs_instance_schedule_scu_transfer(m,&transfer)!=VS_OK) goto done;
    m->media.mount_generation=UINT64_MAX-1;
    if(vs_instance_media_replace(m,&d)!=VS_OK || m->media.mount_generation!=UINT64_MAX) goto done;
    if(vs_instance_media_request(m,0,1,&ready)!=VS_OK ||
       vs_instance_media_supply(m,&ready,bytes,sizeof(bytes))!=VS_OK ||
       vs_instance_media_request(m,1,1,&pending)!=VS_OK) goto done;
    (void)memcpy(before,m,sizeof *before);
    /* Mounted generation exhaustion preserves old layout plus BOTH work slots. */
    if(vs_instance_media_replace(m,&d)!=VS_OVERFLOW || memcmp(before,m,sizeof *before) ||
       vs_instance_media_eject(m)!=VS_OVERFLOW || memcmp(before,m,sizeof *before)) goto done;
    if(vs_instance_media_read(m,&ready,readback,sizeof(readback),&size)!=VS_OK || size!=2048 ||
       memcmp(bytes,readback,sizeof(bytes)) ||
       vs_instance_media_supply(m,&pending,bytes,sizeof(bytes))!=VS_OK) goto done;
    m->last_request_id=UINT64_MAX-1;
    if(vs_instance_media_request(m,2,1,&pending)!=VS_OK || pending.request_id!=UINT64_MAX ||
       vs_instance_media_supply(m,&pending,bytes,sizeof(bytes))!=VS_OK) goto done;
    out=sentinel;
    (void)memcpy(before,m,sizeof *before);
    if(vs_instance_media_request(m,3,1,&out)!=VS_OVERFLOW || memcmp(before,m,sizeof *before) ||
       memcmp(out.media_id,sentinel.media_id,16) || out.mount_generation!=11 ||
       out.request_id!=22 || out.first_sector!=33 || out.sector_count!=44) goto done;
    m->reset_generation=UINT64_MAX;
    if(vs_instance_reset(m)!=VS_OK || m->reset_generation!=0 ||
       m->last_request_id!=UINT64_MAX || m->media.mount_generation!=UINT64_MAX ||
       !m->media.mounted || m->media.track_count!=1 || m->media.tracks[0].sector_count!=8 ||
       m->media_pending || m->media_ready) goto done;
    if(vs_instance_load_shared(m,image,sizeof(image),0,0)!=VS_OK ||
       m->last_request_id!=UINT64_MAX || m->media.mount_generation!=UINT64_MAX || !m->media.mounted) goto done;
    /* No transition is needed when already absent, even at exhausted generation. */
    m->media=(vs_media_info){0}; m->media.mount_generation=UINT64_MAX;
    (void)memcpy(before,m,sizeof *before);
    if(vs_instance_media_eject(m)!=VS_OK || memcmp(before,m,sizeof *before)) goto done;
    passed=1;
done:
    if(m!=NULL) (void)vs_instance_destroy(&m);
    free(before);
    return passed;
}

static int test_direct_load_preflight_preserves_all_execution_states(void)
{
    static const uint8_t nop[] = {0x00, 0x09};
    static const uint8_t sleep[] = {0x00, 0x1b};
    static const uint8_t unknown[] = {0xff, 0xff};
    const uint8_t *images[] = {NULL, nop, sleep, unknown, nop};
    const size_t sizes[] = {0U, sizeof(nop), sizeof(sleep), sizeof(unknown), sizeof(nop)};

    for (unsigned int mode = 0; mode < 5U; ++mode) {
        for (unsigned int counter = 0; counter < 2U; ++counter) {
            vs_instance *instance = NULL;
            vs_instance *before = malloc(sizeof(*before));
            vs_advance_result result = sentinel_result();
            vs_advance_result result_before = result;
            int passed = 0;

            if (before == NULL || vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) != VS_OK)
                goto done;
            if (mode != 0U &&
                vs_instance_load_direct(instance, images[mode], sizes[mode],
                                        VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                        VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) goto done;
            if (mode == 2U) instance->cpus[0].waiting_for_interrupt = UINT32_C(1);
            if (mode == 3U) {
                instance->fault.kind = VS_GUEST_FAULT_UNKNOWN_OPCODE;
                instance->fault.pc = VS_DIRECT_LOAD_DEFAULT_ADDRESS;
                instance->fault.opcode = UINT32_C(0xffff);
                instance->fault.opcode_valid = UINT32_C(1);
            }
            if (mode == 4U) {
                instance->cpus[0].delay_pending = UINT32_C(1);
                instance->cpus[0].delay_target = VS_DIRECT_LOAD_DEFAULT_ADDRESS + UINT32_C(0x20);
            }
            if (counter == 0U) instance->diagnostic_ticks = UINT64_MAX - UINT64_C(2);
            else instance->instructions = UINT64_MAX - UINT64_C(2);
            (void)memcpy(before, instance, sizeof(*before));
            if (vs_instance_advance(instance, UINT64_C(3), &result) != VS_OVERFLOW ||
                memcmp(&result, &result_before, sizeof(result)) != 0 ||
                memcmp(before, instance, sizeof(*before)) != 0) goto done;
            if (vs_instance_advance(instance, UINT64_C(0), &result) != VS_OK ||
                result.requested_ticks != 0 || result.consumed_ticks != 0 ||
                result.total_ticks != (counter == 0U ? UINT64_MAX - UINT64_C(2) : 0U) ||
                result.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED || result.fault_kind != 0 ||
                result.consumed_instructions != 0 ||
                result.total_instructions != instance->instructions ||
                memcmp(before, instance, sizeof(*before)) != 0) goto done;
            passed = 1;
done:
            if (instance != NULL) (void)vs_instance_destroy(&instance);
            free(before);
            if (!passed) return 0;
        }
    }
    return 1;
}

static int test_direct_load_instruction_overflow_and_exact_maximum(void)
{
    static const uint8_t nop[] = {0x00, 0x09};
    static const uint8_t loop[] = {0xaf, 0xfe, 0x00, 0x09};
    vs_instance *instance = NULL;
    vs_instance *before = NULL;
    vs_advance_result result = sentinel_result();
    vs_advance_result result_before;
    int passed = 0;

    before = malloc(sizeof(*before));
    if (before == NULL || vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) != VS_OK ||
        vs_instance_load_direct(instance, nop, sizeof(nop), VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) goto done;
    instance->instructions = UINT64_MAX - UINT64_C(2);
    (void)memcpy(before, instance, sizeof(*before));
    result_before = result;
    if (vs_instance_advance(instance, UINT64_C(3), &result) != VS_OVERFLOW ||
        memcmp(&result, &result_before, sizeof(result)) != 0 ||
        memcmp(before, instance, sizeof(*before)) != 0) goto done;

    if (vs_instance_load_direct(instance, loop, sizeof(loop), VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) goto done;
    instance->diagnostic_ticks = UINT64_MAX - UINT64_C(3);
    instance->instructions = UINT64_MAX - UINT64_C(3);
    if (vs_instance_advance(instance, UINT64_C(3), &result) != VS_OK ||
        result.requested_ticks != UINT64_C(3) || result.consumed_ticks != UINT64_C(3) ||
        result.total_ticks != UINT64_MAX || result.consumed_instructions != UINT64_C(3) ||
        result.total_instructions != UINT64_MAX ||
        result.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
        instance->cpus[0].delay_pending != UINT32_C(1) ||
        instance->cpus[0].delay_target != VS_DIRECT_LOAD_DEFAULT_ADDRESS) goto done;
    (void)memcpy(before, instance, sizeof(*before));
    result = sentinel_result();
    result_before = result;
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OVERFLOW ||
        memcmp(&result, &result_before, sizeof(result)) != 0 ||
        memcmp(before, instance, sizeof(*before)) != 0) goto done;
    passed = 1;
done:
    if (instance != NULL) (void)vs_instance_destroy(&instance);
    free(before);
    return passed;
}

static int test_direct_load_faulting_slot_keeps_branch_state_only(void)
{
    static const uint8_t program[] = {0xb0, 0x00, 0x61, 0x02}; /* BSR; MOV.L @R0,R1 */
    const uint32_t base = VS_DIRECT_LOAD_DEFAULT_ADDRESS;
    vs_instance *instance = NULL;
    vs_instance *before = NULL;
    vs_advance_result result = {0};
    int passed = 0;

    before = malloc(sizeof(*before));
    if (before == NULL || vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) != VS_OK ||
        vs_instance_load_direct(instance, program, sizeof(program), base, base) != VS_OK) goto done;
    instance->cpus[0].registers[1] = UINT32_C(0x12345678);
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        result.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
        result.consumed_ticks != UINT64_C(1) || result.total_ticks != UINT64_C(1) ||
        result.consumed_instructions != UINT64_C(1) || result.total_instructions != UINT64_C(1) ||
        instance->cpus[0].pc != base + UINT32_C(2) ||
        instance->cpus[0].pr != base + UINT32_C(4) ||
        instance->cpus[0].delay_pending != UINT32_C(1) ||
        instance->cpus[0].delay_target != base + UINT32_C(4) ||
        instance->cpus[0].registers[1] != UINT32_C(0x12345678)) goto done;
    (void)memcpy(before, instance, sizeof(*before));
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        result.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT ||
        result.consumed_ticks != UINT64_C(1) || result.total_ticks != UINT64_C(2) ||
        result.consumed_instructions != UINT64_C(1) || result.total_instructions != UINT64_C(2) ||
        result.fault_kind != VS_GUEST_FAULT_DATA_RANGE || result.fault_pc != base + UINT32_C(2) ||
        result.fault_opcode != UINT32_C(0x6102) || result.fault_address != 0 ||
        result.fault_pc_valid != 1U || result.fault_opcode_valid != 1U ||
        result.fault_address_valid != 1U || result.fault_cpu_valid != 0U) goto done;

    {
        const uint64_t fault_tick = before->diagnostic_ticks;
        before->diagnostic_ticks += UINT64_C(1);
        before->instructions += UINT64_C(1);
        before->fault = (vs_guest_fault){VS_GUEST_FAULT_DATA_RANGE, base + UINT32_C(2),
                                        UINT32_C(0x6102), 0, 1, 1};
        /* The fault ring appends one event at the tick the fault occurred. */
        before->fault_event_count = 1U;
        before->fault_events[0] = (vs_fault_event){
            fault_tick, VS_GUEST_FAULT_DATA_RANGE, VS_FAULT_STAGE_DATA,
            base + UINT32_C(2), 0U, 1U, 1U
        };
    }
    if (memcmp(before, instance, sizeof(*before)) != 0) goto done;
    passed = 1;
done:
    if (instance != NULL) (void)vs_instance_destroy(&instance);
    free(before);
    return passed;
}

static int test_direct_load_pending_fetch_fault_preserves_branch_state(void)
{
    static const uint8_t nop[] = {0x00, 0x09};
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    uint32_t target = VS_DIRECT_LOAD_DEFAULT_ADDRESS + UINT32_C(0x20);
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) != VS_OK ||
        vs_instance_load_direct(instance, nop, sizeof(nop), VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) goto done;
    instance->cpus[0].pc = VS_DIRECT_LOAD_STACK_TOP;
    instance->cpus[0].pr = UINT32_C(0x06004044);
    instance->cpus[0].delay_pending = UINT32_C(1);
    instance->cpus[0].delay_target = target;
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        result.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT ||
        result.consumed_ticks != UINT64_C(1) || result.total_ticks != UINT64_C(1) ||
        result.consumed_instructions != UINT64_C(1) || result.total_instructions != UINT64_C(1) ||
        result.fault_kind != VS_GUEST_FAULT_FETCH_RANGE ||
        result.fault_pc != VS_DIRECT_LOAD_STACK_TOP || result.fault_opcode_valid != 0U ||
        result.fault_address != VS_DIRECT_LOAD_STACK_TOP || result.fault_address_valid != 1U ||
        instance->cpus[0].pc != VS_DIRECT_LOAD_STACK_TOP ||
        instance->cpus[0].pr != UINT32_C(0x06004044) ||
        instance->cpus[0].delay_pending != UINT32_C(1) ||
        instance->cpus[0].delay_target != target) goto done;
    passed = 1;
done:
    if (instance != NULL) (void)vs_instance_destroy(&instance);
    return passed;
}

int main(void)
{
    int running = test_running_overflow();
    int waiting = test_waiting_overflow();
    int faulted = test_faulted_overflow();
    int shared = test_shared_preflight();
    int fetch = test_shared_fetch_permissions();
    int media = test_media_counter_limits();
    int direct_states = test_direct_load_preflight_preserves_all_execution_states();
    int direct_counters = test_direct_load_instruction_overflow_and_exact_maximum();
    int direct_slot_fault = test_direct_load_faulting_slot_keeps_branch_state_only();
    int direct_fetch_fault = test_direct_load_pending_fetch_fault_preserves_branch_state();

    (void)puts("TAP version 13");
    (void)puts("1..10");
    report("running total overflow preserves result and machine", running, 1U);
    report("waiting total overflow checks the full request", waiting, 2U);
    report("faulted total overflow checks the full request", faulted, 3U);
    report("shared counter overflow preserves full state in every terminal mode", shared, 4U);
    report("shared instruction fetch excludes data windows and misalignment", fetch, 5U);
    report("private media counters refuse exhaustion with full state preserved",media,6U);
    report("direct-load overflow preflight preserves no-image, running, waiting, fault and slot states",
           direct_states, 7U);
    report("direct-load instruction counter overflow and exact UINT64_MAX totals", direct_counters, 8U);
    report("faulting delay slot commits no state and retains completed BSR link/target",
           direct_slot_fault, 9U);
    report("pending-slot fetch fault retains branch state and exact fault address",
           direct_fetch_fault, 10U);
    return running && waiting && faulted && shared && fetch && media && direct_states &&
           direct_counters && direct_slot_fault && direct_fetch_fault ? 0 : 1;
}
