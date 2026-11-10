#include "../src/core.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"smpc_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)
#define RESULT UINT32_C(0x06020000)
#define FRAME_BYTES (320U*224U*2U)

/* Independent literal instruction seam, without GNU tools or host state writes. */
static uint16_t words[512];
static size_t cursor, loads[128], literal_count;
static uint32_t literals[128];
static void emit(uint16_t word) { words[cursor++]=word; }
static void literal(unsigned reg, uint32_t value) {
    loads[literal_count]=cursor; literals[literal_count++]=value;
    emit((uint16_t)(0xd000U|(reg<<8)));
}
static void store(uint32_t address,uint32_t value,unsigned width) {
    literal(1,address); literal(0,value); emit((uint16_t)(0x2100U|width));
}
static size_t literal_guest(uint8_t *image) {
    cursor=literal_count=0;
    const uint32_t offsets[]={0,0xe,0x10,0x12,0x20,0x28,0x3c,0x70,0x72,0x74,0x76,0x78,0x7c,0xf8};
    const uint32_t values[]={0x8000,0,0x44ef,0xffff,0x101,0x32,0,0,0,0,0,0x10000,0x10000,1};
    for(size_t i=0;i<14;++i) store(0x05f80000U+offsets[i],values[i],(i==11||i==12)?2:1);
    store(0x20100063,1,0); store(0x20100001,0,0);
    store(0x20100003,0xca,0); store(0x20100005,0xf0,0); store(0x2010001f,0x10,0);
    const uint32_t regs[]={0x63,0x61,0x21,0x23,0x25,0x27};
    for(size_t i=0;i<6;++i) {
        literal(1,0x20100000U+regs[i]); emit(0x6010); /* MOV.B @R1,R0 */
        literal(1,RESULT+(uint32_t)i); emit(0x2100);
    }
    /* Signed byte load of OREG2: FF becomes -1. Pressed A gives FB. */
    emit(0xe2ff); literal(1,0x20100025); emit(0x6010); emit(0x3020);
    emit(0x8904); /* released skips green write */
    literal(1,0x05e00000); literal(0,0x03e0); emit(0x2101);
    emit(0xaffe); emit(0x0009);
    if(cursor&1U) emit(0x0009);
    for(size_t i=0;i<literal_count;++i) {
        size_t target=cursor;
        words[loads[i]]|=(uint16_t)(((BASE+(uint32_t)(target*2))-((BASE+(uint32_t)(loads[i]*2)+4)&~3U))/4);
        emit((uint16_t)(literals[i]>>16)); emit((uint16_t)literals[i]);
    }
    for(size_t i=0;i<cursor;++i) { image[2*i]=(uint8_t)(words[i]>>8); image[2*i+1]=(uint8_t)words[i]; }
    return cursor*2;
}
static int run_literal(uint32_t buttons) {
    uint8_t image[1024], report[6], frame[FRAME_BYTES]; vs_video_frame_info info;
    const size_t size=literal_guest(image); vs_instance *machine=NULL; vs_advance_result result;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD,&machine)==VS_OK);
    CHECK(vs_instance_load_direct(machine,image,size,BASE,BASE)==VS_OK);
    vs_input_event event={0,buttons};
    CHECK(vs_instance_schedule_input(machine,&event,1)==VS_OK);
    CHECK(vs_instance_advance(machine,1024,&result)==VS_OK);
    CHECK(result.consumed_ticks==1024 && result.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_read_memory(machine,RESULT,report,sizeof report)==VS_OK);
    CHECK(report[0]==0 && report[1]==0xcc && report[2]==0xf1 && report[3]==2);
    CHECK(report[4]==(buttons?0xfb:0xff) && report[5]==0xff);
    CHECK(vs_instance_copy_video_frame(machine,frame,sizeof frame,&info)==VS_OK);
    CHECK(frame[0]==(buttons?3:0) && frame[1]==(buttons?0xe0:0));
    vs_instance_destroy(&machine); return 1;
}
int main(void) {
    if(!run_literal(0)||!run_literal(1U<<5)) return 1;
    puts("SMPC literal guest report and pixel passed"); return 0;
}
