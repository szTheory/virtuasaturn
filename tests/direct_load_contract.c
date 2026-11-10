#include "virtuasaturn/core.h"

#include <stdio.h>

static int fail_status(const char *operation, vs_status expected, vs_status actual)
{
    (void)fprintf(stderr, "%s: expected status %d, got %d\n",
                  operation, (int)expected, (int)actual);
    return 0;
}

static int test_new_profile_is_queryable(void)
{
    const vs_profile_id direct_load_profile = (vs_profile_id)3;
    vs_instance *instance = NULL;
    vs_profile_info info = {0};
    vs_status status;

    status = vs_instance_create(direct_load_profile, &instance);
    if (status != VS_OK) return fail_status("create direct-load profile", VS_OK, status);
    status = vs_profile_get(direct_load_profile, &info);
    if (status != VS_OK) {
        (void)vs_instance_destroy(&instance);
        return fail_status("query direct-load profile", VS_OK, status);
    }
    (void)vs_instance_destroy(&instance);
    return 1;
}

int main(void)
{
    if (!test_new_profile_is_queryable()) return 1;
    (void)puts("direct-load contract passed");
    return 0;
}
