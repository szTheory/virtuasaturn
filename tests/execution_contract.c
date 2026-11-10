#include "virtuasaturn/core.h"

#include <inttypes.h>
#include <stdio.h>

static const char *failure_reason = "none";
static vs_status observed_status = VS_OK;

static int copied_image_executes_stores_and_waits(void)
{
    static const uint8_t authored_image[] = {
        UINT8_C(0xe0), UINT8_C(0x07), /* MOV #7,R0 */
        UINT8_C(0xe1), UINT8_C(0x40), /* MOV #64,R1 */
        UINT8_C(0x21), UINT8_C(0x02), /* MOV.L R0,@R1 */
        UINT8_C(0x00), UINT8_C(0x1b)  /* SLEEP */
    };
    uint8_t caller_image[sizeof(authored_image)];
    uint8_t observation[4] = {UINT8_C(0xaa), UINT8_C(0xaa), UINT8_C(0xaa), UINT8_C(0xaa)};
    vs_advance_result result;
    vs_instance *instance = NULL;
    vs_status status;

    for (size_t index = 0; index < sizeof(authored_image); ++index) {
        caller_image[index] = authored_image[index];
    }
    status = vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance);
    if (status != VS_OK) {
        failure_reason = "instance creation";
        observed_status = status;
        return 1;
    }
    status = vs_instance_load(instance, caller_image, sizeof(caller_image), UINT32_C(0), UINT32_C(0));
    if (status != VS_OK) {
        failure_reason = "vs_instance_load";
        observed_status = status;
        (void)vs_instance_destroy(&instance);
        return 1;
    }
    caller_image[0] = UINT8_C(0xff);
    status = vs_instance_advance(instance, UINT64_C(8), &result);
    if (status != VS_OK || result.stop_reason != VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT ||
        result.requested_ticks != UINT64_C(8) || result.consumed_ticks != UINT64_C(4) ||
        result.total_ticks != UINT64_C(4)) {
        failure_reason = "vs_instance_advance result";
        observed_status = status;
        (void)vs_instance_destroy(&instance);
        return 1;
    }
    status = vs_instance_read_memory(instance, UINT32_C(64), observation, sizeof(observation));
    if (status != VS_OK || observation[0] != UINT8_C(0) || observation[1] != UINT8_C(0) ||
        observation[2] != UINT8_C(0) || observation[3] != UINT8_C(7)) {
        failure_reason = "guest memory observation";
        observed_status = status;
        (void)vs_instance_destroy(&instance);
        return 1;
    }
    (void)vs_instance_destroy(&instance);
    return 0;
}

int main(void)
{
    int passed;

    passed = copied_image_executes_stores_and_waits();
    (void)puts("TAP version 13");
    (void)puts("1..1");
    if (passed != 0) {
        (void)puts("not ok 1 - copied image executes real SH-2 stores and waits on SLEEP");
        (void)puts("# expected: copied load, stored big-endian value 7, and waiting stop");
        (void)printf("# actual: %s returned status %d\n", failure_reason, (int)observed_status);
        return 1;
    }
    (void)puts("ok 1 - copied image executes real SH-2 stores and waits on SLEEP");
    return 0;
}
