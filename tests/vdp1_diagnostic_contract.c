#include "virtuasaturn/core.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Independent baseline marker assertion, before the diagnostic exists. */
int main(void)
{
    vs_instance *machine = NULL;
    uint8_t actual[4];
    const uint8_t expected[] = {0x56, 0x53, 0x44, 0x31};
    int ok = vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &machine) == VS_OK &&
        vs_instance_read_memory(machine, 0x06020200, actual, sizeof actual) == VS_OK &&
        memcmp(actual, expected, sizeof actual) == 0;
    puts("TAP version 13\n1..1");
    printf("%s 1 - diagnostic baseline independent marker\n", ok ? "ok" : "not ok");
    vs_instance_destroy(&machine);
    return ok ? 0 : 1;
}
