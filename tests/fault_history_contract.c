/* Public-API contract for the bounded fault stage/event ring (Phase 32).
 *
 * A fresh direct-load instance has an empty history. A typed DATA_RANGE fault
 * appends exactly one event carrying the matching kind, stage, pc and address.
 * A refused getter leaves the caller storage unchanged. This is a software
 * model observation, not Saturn hardware evidence.
 */
#include "virtuasaturn/core.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            (void)fprintf(stderr, "fault_history_contract:%d: check failed: %s\n", \
                          __LINE__, #condition); \
            return 1; \
        } \
    } while (0)

static int storage_unchanged(const vs_fault_history *sentinel, const vs_fault_history *storage)
{
    return memcmp(sentinel, storage, sizeof(*sentinel)) == 0;
}

int main(void)
{
    /* MOV.B @R0,R0 with R0 = 0 reads outside the direct-load WorkRAM window. */
    static const uint8_t range_program[] = {UINT8_C(0x60), UINT8_C(0x00)};
    const uint32_t base = VS_DIRECT_LOAD_DEFAULT_ADDRESS;
    vs_instance *instance = NULL;
    vs_fault_history history;
    vs_fault_history sentinel;
    vs_fault_history storage;
    vs_fault_history zero;
    vs_advance_result result;

    (void)memset(&zero, 0, sizeof zero);

    /* Zero events before any fault, including after a load. The whole copy is
     * zeroed, so the unused event tail carries no indeterminate stack bytes. */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK);
    (void)memset(&history, 0xA5, sizeof history);
    CHECK(vs_instance_fault_history_get(instance, &history) == VS_OK);
    CHECK(history.count == 0U);
    CHECK(memcmp(&history, &zero, sizeof history) == 0);
    CHECK(vs_instance_load_direct(instance, range_program, sizeof range_program, base, base) == VS_OK);
    (void)memset(&history, 0xA5, sizeof history);
    CHECK(vs_instance_fault_history_get(instance, &history) == VS_OK);
    CHECK(history.count == 0U);
    CHECK(memcmp(&history, &zero, sizeof history) == 0);

    /* One typed DATA_RANGE event after the faulting advance. */
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(result.fault_kind == VS_GUEST_FAULT_DATA_RANGE);
    CHECK(vs_instance_fault_history_get(instance, &history) == VS_OK);
    CHECK(history.count == 1U);
    CHECK(history.events[0].kind == VS_GUEST_FAULT_DATA_RANGE);
    CHECK(history.events[0].stage == VS_FAULT_STAGE_DATA);
    CHECK(history.events[0].pc == base);
    CHECK(history.events[0].pc_valid == 1U);
    CHECK(history.events[0].address == 0U);
    CHECK(history.events[0].address_valid == 1U);
    /* Events beyond count stay zero; the getter never copies a stale tail. */
    for (uint32_t index = 1U; index < VS_FAULT_EVENT_RING_CAPACITY; ++index) {
        CHECK(memcmp(&history.events[index], &zero.events[index],
                     sizeof history.events[index]) == 0);
    }

    /* A refusal preserves the caller storage. */
    (void)memset(&sentinel, 0xA5, sizeof sentinel);
    storage = sentinel;
    CHECK(vs_instance_fault_history_get(NULL, &storage) == VS_INVALID_ARGUMENT);
    CHECK(storage_unchanged(&sentinel, &storage));
    CHECK(vs_instance_fault_history_get(instance, NULL) == VS_INVALID_ARGUMENT);
    CHECK(storage_unchanged(&sentinel, &storage));

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    printf("fault_history_contract: PASS\n");
    return 0;
}
