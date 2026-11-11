#include "virtuasaturn/core.h"
#include <stdio.h>
#include <string.h>

/* Literal MOV.L destination; MOV #42; MOV.B; SLEEP; destination literal. */
static int literal_marker(void)
{
    const uint8_t image[] = {0xd1,1,0xe0,0x2a,0x21,0,0,0x1b,6,2,0,0};
    vs_instance *machine = NULL;
    vs_advance_result result;
    uint8_t marker = 0;
    if (vs_instance_create((vs_profile_id)4, &machine) != VS_OK) return 0;
    const int passed =
        vs_instance_load_direct(machine,image,sizeof image,0x06004000,0x06004000)==VS_OK &&
        vs_instance_advance(machine,4096,&result)==VS_OK &&
        result.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT &&
        vs_instance_read_memory(machine,0x06020000,&marker,1)==VS_OK && marker==42;
    (void)vs_instance_destroy(&machine);
    return passed;
}

int main(void)
{
    const int passed = literal_marker();
    puts("TAP version 13\n1..1");
    printf("%s 1 - profile 4 literal guest marker\n",passed?"ok":"not ok");
    if (passed) puts("graphics_profile_contract: PASS");
    return passed ? 0 : 1;
}
