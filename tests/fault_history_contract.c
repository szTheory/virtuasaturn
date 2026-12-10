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

/* Hand-encoded guest program (the literal-pool idiom used by the graphics
 * contract) that drives a malformed VDP1 sprite command. That refusal is a
 * device fault, which has no CPU program counter. */
static uint8_t guest[512];
static size_t gp;

static void op(uint16_t value)
{
    guest[gp++] = (uint8_t)(value >> 8);
    guest[gp++] = (uint8_t)value;
}

static void imm(unsigned reg, uint32_t value)
{
    if ((gp & 3U) != 0U) op(9);
    op((uint16_t)(0xd000U | (reg << 8) | 1U));
    op(0xa003U);
    op(9);
    op(9);
    op((uint16_t)(value >> 16));
    op((uint16_t)value);
}

static void put(uint32_t address, uint32_t value, unsigned width)
{
    imm(1, address);
    imm(0, value);
    op((uint16_t)(0x2100U | width));
}

static void sprite(unsigned record, uint16_t source, uint16_t size, uint16_t x, uint16_t y)
{
    const uint32_t at = 0x05c00000U + record * 32U;
    put(at + 4U, 0x0028U, 1);
    put(at + 8U, source, 1);
    put(at + 10U, size, 1);
    put(at + 12U, x, 1);
    put(at + 14U, y, 1);
}

static size_t build_device_fault_program(void)
{
    gp = 0;
    sprite(0, 0x100, 0x0101, 0, 0);
    put(0x05c00002U, 1, 1); /* nonzero forbidden command word */
    put(0x05d00004U, 1, 1); /* start drawing */
    op(0x001bU);            /* SLEEP */
    return gp;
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

    /* A device-side graphics fault has no CPU PC: the ring must agree with the
     * advance result and report pc_valid = 0. */
    {
        vs_instance *device = NULL;
        const size_t size = build_device_fault_program();
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &device) == VS_OK);
        CHECK(vs_instance_load_direct(device, guest, size, base, base) == VS_OK);
        CHECK(vs_instance_advance(device, UINT64_C(4096), &result) == VS_OK);
        CHECK(result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
        CHECK(result.fault_kind == VS_GUEST_FAULT_GRAPHICS_COMMAND);
        CHECK(result.fault_pc_valid == 0U);
        CHECK(vs_instance_fault_history_get(device, &history) == VS_OK);
        CHECK(history.count == 1U);
        CHECK(history.events[0].kind == VS_GUEST_FAULT_GRAPHICS_COMMAND);
        CHECK(history.events[0].stage == VS_FAULT_STAGE_GRAPHICS);
        CHECK(history.events[0].pc_valid == 0U);
        CHECK(history.events[0].pc == 0U);
        CHECK(vs_instance_destroy(&device) == VS_OK);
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
