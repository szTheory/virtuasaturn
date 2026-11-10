#include "virtuasaturn/core.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { (void)fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 0; } } while (0)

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

static int causal_path(void)
{
    vs_instance *machine = NULL;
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
    CHECK(vs_instance_destroy(&machine)==VS_OK);
    return 1;
}
typedef struct {
    uint8_t ram[4096], work[256], vram[256], pad[4];
} memory_snapshot;

static int snapshot(vs_instance *m, memory_snapshot *s)
{
    CHECK(vs_instance_read_memory(m,0,s->ram,sizeof(s->ram))==VS_OK);
    CHECK(vs_instance_read_memory(m,0x06000000,s->work,sizeof(s->work))==VS_OK);
    CHECK(vs_instance_read_memory(m,0x05c00000,s->vram,sizeof(s->vram))==VS_OK);
    CHECK(vs_instance_read_memory(m,0x01000000,s->pad,sizeof(s->pad))==VS_OK);
    return 1;
}

static int partitions_and_ownership(void)
{
    vs_instance *a=NULL,*b=NULL;
    uint8_t ia[152],ib[152];
    memory_snapshot sa,sb;
    vs_advance_result r,whole;
    const uint64_t budgets[]={1,3,2,7,7};
    uint64_t ticks=0,instructions=0,transfers=0;
    CHECK(prepare(&a,ia,3) && prepare(&b,ib,3));
    (void)memset(ia,0xff,sizeof(ia)); /* Successful load owns its copy. */
    CHECK(vs_instance_advance(a,20,&whole)==VS_OK);
    for (size_t i=0;i<5;++i) {
        CHECK(vs_instance_advance(b,budgets[i],&r)==VS_OK);
        ticks+=r.consumed_ticks; instructions+=r.consumed_instructions;
        transfers+=r.consumed_scu_transfers;
        CHECK(r.stop_reason==(i==4?VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT:VS_ADVANCE_STOP_BUDGET_EXHAUSTED));
    }
    CHECK(ticks==whole.consumed_ticks && instructions==whole.consumed_instructions && transfers==1);
    CHECK(r.total_ticks==whole.total_ticks && r.total_instructions==whole.total_instructions);
    CHECK(snapshot(a,&sa) && snapshot(b,&sb) && memcmp(&sa,&sb,sizeof(sa))==0);
    CHECK(vs_instance_destroy(&a)==VS_OK);
    CHECK(vs_instance_advance(b,4096,&r)==VS_OK && r.consumed_ticks==0);
    CHECK(vs_instance_destroy(&b)==VS_OK);
    return 1;
}

static int causal_mutations(void)
{
    for (unsigned int control=0;control<6;++control) {
        vs_instance *m=NULL;
        uint8_t image[152],actual[20],expected[20]={0,0,0,7,0,0,0x7f,0xff,0xff,0xff,0x80,1,0,0,0,5,0,0,0,7};
        vs_advance_result r;
        vs_input_event events[]={{0,1},{12,5}};
        vs_scu_transfer transfer={3,0x06000000,0x05c00000,4};
        image_make(image);
        if (control==0) { transfer.timestamp=2; (void)memset(expected+4,0,8); }
        if (control==1) { put32(image+132,0x00008000); expected[6]=0; expected[7]=0; expected[11]=0; }
        if (control>=2 && control<=4) { events[1].timestamp=control+9; if(control==4)expected[15]=1; }
        if (control==5) { events[1].buttons=0x1000; expected[14]=0x10; expected[15]=0; }
        CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&m)==VS_OK);
        CHECK(vs_instance_load_shared(m,image,sizeof(image),0,64)==VS_OK);
        CHECK(vs_instance_schedule_input(m,events,2)==VS_OK);
        CHECK(vs_instance_schedule_scu_transfer(m,&transfer)==VS_OK);
        events[1].buttons=0; transfer.timestamp=0; /* Admission copies both records. */
        CHECK(vs_instance_advance(m,100,&r)==VS_OK && r.total_ticks==20);
        CHECK(vs_instance_read_memory(m,512,actual,sizeof(actual))==VS_OK);
        CHECK(memcmp(actual,expected,sizeof(actual))==0);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    return 1;
}

static int isa_literals(void)
{
    const uint16_t values[]={0x7fff,0x8001,0};
    const uint8_t expected[][4]={{0,0,0x7f,0xff},{0xff,0xff,0x80,1},{0,0,0,0}};
    for (size_t i=0;i<3;++i) {
        uint8_t image[68]={0},actual[12];
        vs_instance *m=NULL;
        vs_advance_result r;
        /* A=0 and A=2 load different independent literals at 32 and 36.
         * A=4 loads destination 512 from 40. Bare A would select 28/32. */
        const uint16_t words[]={0xd107,0xd208,0xd308,0x6411,0x2342,0x7304,0x2322,0x001b};
        for (size_t j=0;j<8;++j) put16(image+2*j,words[j]);
        put16(image+16,0x001b);
        put32(image+28,0xdeadbeef); put32(image+32,64); put32(image+36,0x12345678); put32(image+40,512);
        put16(image+64,values[i]);
        CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&m)==VS_OK);
        CHECK(vs_instance_load_shared(m,image,sizeof(image),0,16)==VS_OK);
        CHECK(vs_instance_advance(m,8,&r)==VS_OK && r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
        CHECK(vs_instance_read_memory(m,512,actual,8)==VS_OK);
        CHECK(memcmp(actual,expected[i],4)==0);
        CHECK(memcmp(actual+4,(uint8_t[]){0x12,0x34,0x56,0x78},4)==0);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    return 1;
}

static int admission_atomicity(void)
{
    vs_instance *m=NULL,*peer=NULL;
    uint8_t image[152],other[152],guard[10],before_guard[10];
    memory_snapshot before,after,reference;
    vs_advance_result result,sentinel;
    vs_input_event events[17];
    vs_scu_transfer transfer={3,0x06000000,0x05c00000,4};
    CHECK(prepare(&m,image,3) && prepare(&peer,other,3));
    CHECK(snapshot(m,&before));
    CHECK(vs_instance_schedule_input(NULL,NULL,0)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_schedule_input(m,NULL,0)==VS_OK);
    CHECK(vs_instance_schedule_input(m,NULL,1)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_schedule_input(m,NULL,SIZE_MAX)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_schedule_input(m,events,SIZE_MAX)==VS_LIMIT_EXCEEDED);
    events[0]=(vs_input_event){4,1}; events[1]=(vs_input_event){5,0x2000};
    CHECK(vs_instance_schedule_input(m,events,2)==VS_INVALID_ARGUMENT);
    for (unsigned int bit=13;bit<32;++bit) {
        events[0]=(vs_input_event){4,UINT32_C(1)<<bit};
        CHECK(vs_instance_schedule_input(m,events,1)==VS_INVALID_ARGUMENT);
    }
    events[0]=(vs_input_event){4,1}; events[1]=events[0];
    CHECK(vs_instance_schedule_input(m,events,2)==VS_INVALID_ARGUMENT);
    events[1]=(vs_input_event){12,1};
    CHECK(vs_instance_schedule_input(m,events,2)==VS_INVALID_ARGUMENT);
    events[0]=(vs_input_event){UINT64_MAX,1};
    CHECK(vs_instance_schedule_input(m,events,1)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_schedule_scu_transfer(m,&transfer)==VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_schedule_scu_transfer(m,NULL)==VS_INVALID_ARGUMENT);
    transfer.byte_count=8;
    CHECK(vs_instance_schedule_scu_transfer(m,&transfer)==VS_UNSUPPORTED);
    transfer.byte_count=4; transfer.source_address=0;
    CHECK(vs_instance_schedule_scu_transfer(m,&transfer)==VS_UNSUPPORTED);
    transfer.source_address=0x060000fe;
    CHECK(vs_instance_schedule_scu_transfer(m,&transfer)==VS_INVALID_ARGUMENT);
    transfer.source_address=0x06000100;
    CHECK(vs_instance_schedule_scu_transfer(m,&transfer)==VS_INVALID_ARGUMENT);
    transfer.source_address=0x06000000; transfer.destination_address=0x05c00100;
    CHECK(vs_instance_schedule_scu_transfer(m,&transfer)==VS_INVALID_ARGUMENT);
    transfer.destination_address=0x05c00001;
    CHECK(vs_instance_schedule_scu_transfer(m,&transfer)==VS_INVALID_ARGUMENT);
    transfer.destination_address=0x05c00000; transfer.timestamp=UINT64_MAX;
    CHECK(vs_instance_schedule_scu_transfer(m,&transfer)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_shared(m,image,151,0,64)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_shared(m,image,152,1,64)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_shared(m,image,152,0,152)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_shared(m,image,SIZE_MAX,0,64)==VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_load_shared(m,NULL,152,0,64)==VS_INVALID_ARGUMENT);
    (void)memset(&result,0xa5,sizeof(result)); sentinel=result;
    CHECK(vs_instance_advance(m,4097,&result)==VS_LIMIT_EXCEEDED);
    CHECK(memcmp(&result,&sentinel,sizeof(result))==0);
    CHECK(vs_instance_advance(NULL,1,&result)==VS_INVALID_ARGUMENT);
    CHECK(memcmp(&result,&sentinel,sizeof(result))==0);
    CHECK(vs_instance_advance(m,1,NULL)==VS_INVALID_ARGUMENT);
    (void)memset(guard,0xa5,sizeof(guard)); (void)memcpy(before_guard,guard,sizeof(guard));
    const uint32_t ends[]={4094,0x060000fe,0x05c000fe,0x01000002,0xffffffff};
    for(size_t i=0;i<5;++i) {
        CHECK(vs_instance_read_memory(m,ends[i],guard+1,4)==VS_INVALID_ARGUMENT);
        CHECK(memcmp(guard,before_guard,sizeof(guard))==0);
    }
    CHECK(vs_instance_read_memory(m,0,guard+1,SIZE_MAX)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_read_memory(m,4096,NULL,0)==VS_OK);
    CHECK(vs_instance_read_memory(m,4097,NULL,0)==VS_INVALID_ARGUMENT);
    CHECK(snapshot(m,&after) && memcmp(&before,&after,sizeof(before))==0);
    CHECK(vs_instance_advance(m,100,&result)==VS_OK);
    CHECK(vs_instance_advance(peer,100,&result)==VS_OK);
    CHECK(snapshot(m,&after) && snapshot(peer,&reference) && memcmp(&after,&reference,sizeof(after))==0);
    events[0]=(vs_input_event){19,1};
    CHECK(vs_instance_schedule_input(m,events,1)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_destroy(&m)==VS_OK && vs_instance_destroy(&peer)==VS_OK);
    return 1;
}

int main(void)
{
    const char *names[]={"guest producer transfer consumer and input stores","uneven partitions and copied image ownership","source-time and logical-input mutation controls","independent PC-relative and signed word literals","admission refusals preserve memories outputs and continuation"};
    int results[]={causal_path(),partitions_and_ownership(),causal_mutations(),isa_literals(),admission_atomicity()};
    int passed=1;
    (void)puts("TAP version 13\n1..5");
    for(size_t i=0;i<5;++i) { (void)printf("%s %zu - %s\n",results[i]?"ok":"not ok",i+1,names[i]); if(!results[i])passed=0; }
    return passed?0:1;
}
