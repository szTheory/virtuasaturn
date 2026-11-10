#include "virtuasaturn/core.h"

#include <inttypes.h>
#include <stdio.h>

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            (void)fprintf(stderr, "lifecycle_contract:%d: check failed: %s\n", __LINE__, #condition); \
            return 1; \
        } \
    } while (0)

static int check_state(const vs_instance *instance, uint64_t expected_generation)
{
    vs_instance_state state = {UINT64_MAX};

    if (vs_instance_get_state(instance, &state) != VS_OK ||
        state.reset_generation != expected_generation) {
        (void)fprintf(stderr,
                      "lifecycle_contract: expected generation %" PRIu64 ", got %" PRIu64 "\n",
                      expected_generation,
                      state.reset_generation);
        return 1;
    }
    return 0;
}

int main(void)
{
    const uint64_t sentinel = UINT64_C(0x5a5aa5a55a5aa5a5);
    vs_instance_state observation = {sentinel};
    vs_instance *instance_a = NULL;
    vs_instance *instance_b = NULL;
    vs_instance *duplicate_slot;
    vs_instance *unsupported_slot = NULL;
    unsigned int cycle;

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, NULL) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_create((vs_profile_id)0, &unsupported_slot) == VS_UNSUPPORTED);
    CHECK(unsupported_slot == NULL);
    CHECK(vs_instance_reset(NULL) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_get_state(NULL, &observation) == VS_INVALID_ARGUMENT);
    CHECK(observation.reset_generation == sentinel);
    CHECK(vs_instance_get_state(NULL, NULL) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_destroy(NULL) == VS_INVALID_ARGUMENT);

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_a) == VS_OK);
    CHECK(instance_a != NULL);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_b) == VS_OK);
    CHECK(instance_b != NULL);
    CHECK(instance_a != instance_b);
    CHECK(check_state(instance_a, UINT64_C(0)) == 0);
    CHECK(check_state(instance_b, UINT64_C(0)) == 0);

    duplicate_slot = instance_a;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &duplicate_slot) == VS_INVALID_ARGUMENT);
    CHECK(duplicate_slot == instance_a);
    observation.reset_generation = sentinel;
    CHECK(vs_instance_get_state(NULL, &observation) == VS_INVALID_ARGUMENT);
    CHECK(observation.reset_generation == sentinel);
    CHECK(vs_instance_get_state(instance_a, NULL) == VS_INVALID_ARGUMENT);
    CHECK(check_state(instance_a, UINT64_C(0)) == 0);

    CHECK(vs_instance_reset(instance_a) == VS_OK);
    CHECK(check_state(instance_a, UINT64_C(1)) == 0);
    CHECK(check_state(instance_b, UINT64_C(0)) == 0);
    CHECK(vs_instance_reset(instance_b) == VS_OK);
    CHECK(check_state(instance_a, UINT64_C(1)) == 0);
    CHECK(check_state(instance_b, UINT64_C(1)) == 0);

    CHECK(vs_instance_destroy(&instance_a) == VS_OK);
    CHECK(instance_a == NULL);
    CHECK(vs_instance_destroy(&instance_a) == VS_OK);
    CHECK(check_state(instance_b, UINT64_C(1)) == 0);
    CHECK(vs_instance_reset(instance_b) == VS_OK);
    CHECK(check_state(instance_b, UINT64_C(2)) == 0);
    CHECK(vs_instance_destroy(&instance_b) == VS_OK);
    CHECK(instance_b == NULL);
    CHECK(vs_instance_destroy(&instance_b) == VS_OK);

    for (cycle = 0; cycle < 64U; ++cycle) {
        vs_instance *repeated = NULL;

        CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &repeated) == VS_OK);
        CHECK(repeated != NULL);
        CHECK(check_state(repeated, UINT64_C(0)) == 0);
        CHECK(vs_instance_reset(repeated) == VS_OK);
        CHECK(check_state(repeated, UINT64_C(1)) == 0);
        CHECK(vs_instance_destroy(&repeated) == VS_OK);
        CHECK(repeated == NULL);
        CHECK(vs_instance_destroy(&repeated) == VS_OK);
    }

    return 0;
}
