#include "virtuasaturn/core.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { (void)fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 0; } } while (0)

#ifdef VS_SHARED_INPUT_CAPACITY
static void put16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void put32(uint8_t *p, uint32_t v) { p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16); p[2]=(uint8_t)(v>>8); p[3]=(uint8_t)v; }
static void image_make(uint8_t image[152])
{
    static const uint16_t master[] = {0xd11f,0xd220,0x2122,0xd320,0xe407,0x2342,0x001b};
    static const uint16_t slave[] = {0x0009,0x0009,0x0009,0xd511,0x6651,0xd711,0x2762,0x7502,0x6651,0x7704,0x2762,0xd80f,0x6982,0x7704,0x2792,0xda0a,0x6ba2,0x7704,0x27b2,0x001b};
    static const uint32_t literals[] = {0x06000000,0x7fff8001,512,0x05c00000,516,0x01000000};
    (void)memset(image,0,152);
    for (size_t i=0;i<sizeof(master)/sizeof(master[0]);++i) put16(image+2*i,master[i]);
    for (size_t i=0;i<sizeof(slave)/sizeof(slave[0]);++i) put16(image+64+2*i,slave[i]);
    for (size_t i=0;i<6;++i) put32(image+128+4*i,literals[i]);
}
static int prepare(vs_instance **machine, uint8_t image[152], uint64_t transfer_time)
{
    const vs_input_event input[] = {{0,1},{12,5}};
    const vs_scu_transfer transfer = {transfer_time,0x06000000,0x05c00000,4};
    image_make(image);
    CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,machine)==VS_OK);
    CHECK(vs_instance_load_shared(*machine,image,152,0,64)==VS_OK);
    CHECK(vs_instance_schedule_input(*machine,input,2)==VS_OK);
    CHECK(vs_instance_schedule_scu_transfer(*machine,&transfer)==VS_OK);
    return 1;
}
#endif

static int causal_path(void)
{
    vs_instance *machine = NULL;
#ifdef VS_SHARED_INPUT_CAPACITY
    uint8_t image[152], actual[20];
    static const uint8_t expected[] = {0,0,0,7, 0,0,0x7f,0xff, 0xff,0xff,0x80,1, 0,0,0,5, 0,0,0,7};
    vs_advance_result result;
    CHECK(prepare(&machine,image,3));
    CHECK(vs_instance_advance(machine,100,&result)==VS_OK);
    CHECK(result.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(result.consumed_ticks==20 && result.total_ticks==20);
    CHECK(result.consumed_instructions==27 && result.total_instructions==27);
    CHECK(result.consumed_scu_transfers==1 && !result.fault_cpu_valid);
    CHECK(vs_instance_read_memory(machine,512,actual,sizeof(actual))==VS_OK);
    CHECK(memcmp(actual,expected,sizeof(actual))==0);
#else
    CHECK(vs_instance_create((vs_profile_id)2,&machine)==VS_OK);
#endif
    CHECK(vs_instance_destroy(&machine)==VS_OK);
    return 1;
}
int main(void)
{
    int passed=causal_path();
    (void)puts("TAP version 13\n1..1");
    (void)printf("%s 1 - guest producer transfer consumer and input stores\n",passed?"ok":"not ok");
    return passed?0:1;
}
