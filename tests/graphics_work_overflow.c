#include "../src/core.c"
#include "../src/onchip.c"
#include "../src/vdp2.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"graphics_work_overflow:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)

static uint8_t guest[512];
static size_t pos;
static void emit(uint16_t value) {guest[pos++]=(uint8_t)(value>>8);guest[pos++]=(uint8_t)value;}
static void literal(unsigned reg,uint32_t value)
{
    if(pos&3U) emit(9);
    emit((uint16_t)(0xd001U|(reg<<8)));emit(0xa003);emit(9);emit(9);
    emit((uint16_t)(value>>16));emit((uint16_t)value);
}
static void store(uint32_t address,uint32_t value)
{literal(1,address);literal(0,value);emit(0x2100);}

/* Profile 5 inherits the profile-4 graphics preflight through the graphics predicate. */
static int overflow_states(vs_profile_id profile)
{
    const uint8_t nop[]={0,9,0,0x1b};
    vs_instance *m=NULL, *before=malloc(sizeof *before);
    vs_advance_result result, sentinel;
    CHECK(before && vs_instance_create(profile,&m)==VS_OK);
    /* Full-request preflight must precede no image, runnable, sleep and fault. */
    for(unsigned state=0;state<5;++state) for(unsigned counter=0;counter<4;++counter) {
        CHECK(vs_instance_load_direct(m,nop,sizeof nop,BASE,BASE)==VS_OK);
        if(state==0) m->image_loaded=0;
        if(state==2) m->cpus[0].waiting_for_interrupt=1;
        if(state==3) m->fault.kind=VS_GUEST_FAULT_UNKNOWN_OPCODE;
        if(state==4) {
            pos=0;literal(1,0x05d00004);literal(0,1);emit(0x2101);emit(0x001b);
            CHECK(vs_instance_load_direct(m,guest,pos,BASE,BASE)==VS_OK);
            unsigned calls;
            for(calls=0;calls<64 && !m->graphics_work.command_words;++calls)
                CHECK(vs_instance_advance(m,1,&result)==VS_OK);
            CHECK(calls<64 && m->graphics_work.job==VS_GRAPHICS_JOB_FETCH);
        }
        if(counter==0) m->diagnostic_ticks=UINT64_MAX-2;
        if(counter==1) m->instructions=UINT64_MAX-2;
        if(counter==2) m->graphics_work.total_cpu_attempts=UINT64_MAX-2;
        if(counter==3) m->graphics_work.total_device_units=UINT64_MAX-2;
        m->graphics_work.last_cpu_attempts=17;
        m->graphics_work.last_device_units=19;
        memcpy(before,m,sizeof *m);
        memset(&result,0xa5,sizeof result); memcpy(&sentinel,&result,sizeof result);
        CHECK(vs_instance_advance(m,3,&result)==VS_OVERFLOW);
        CHECK(memcmp(m,before,sizeof *m)==0 && memcmp(&result,&sentinel,sizeof result)==0);
    }
    CHECK(vs_instance_load_direct(m,nop,sizeof nop,BASE,BASE)==VS_OK);
    m->diagnostic_ticks=UINT64_MAX-1;
    m->instructions=m->graphics_work.total_cpu_attempts=UINT64_MAX-1;
    m->graphics_work.total_device_units=UINT64_MAX-1;
    CHECK(vs_instance_advance(m,1,&result)==VS_OK && result.consumed_ticks==1 &&
          result.total_ticks==UINT64_MAX && result.total_instructions==UINT64_MAX);
    CHECK(m->graphics_work.total_cpu_attempts==UINT64_MAX &&
          m->graphics_work.total_device_units==UINT64_MAX-1 &&
          m->graphics_work.last_cpu_attempts==1 && !m->graphics_work.last_device_units);
    m->graphics_work.total_device_units=UINT64_MAX;
    memcpy(before,m,sizeof *m);
    CHECK(vs_instance_advance(m,0,&result)==VS_OK && result.total_ticks==UINT64_MAX &&
          result.total_instructions==UINT64_MAX && !result.consumed_ticks && !result.consumed_instructions);
    before->graphics_work.last_cpu_attempts=0;
    CHECK(memcmp(m,before,sizeof *m)==0);
    free(before); CHECK(vs_instance_destroy(&m)==VS_OK); return 1;
}

static int sleeping_pending_work(void)
{
    const uint8_t sleep[]={0,0x1b}; vs_instance *m=NULL; vs_advance_result result;
    vs_graphics_work_info work;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&m)==VS_OK);
    CHECK(vs_instance_load_direct(m,sleep,sizeof sleep,BASE,BASE)==VS_OK);
    const vs_input_event input={5,1U<<5};
    CHECK(vs_instance_schedule_input(m,&input,1)==VS_OK);
    CHECK(vs_instance_advance(m,4,&result)==VS_OK && result.consumed_ticks==4 &&
          result.stop_reason==VS_ADVANCE_STOP_BUDGET_EXHAUSTED && result.consumed_instructions==1);
    CHECK(m->input_count==1 && m->logical_buttons==0);
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.total_ticks==6 &&
          result.consumed_ticks==2 && !result.consumed_instructions &&
          result.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(!m->input_count && m->logical_buttons==(1U<<5));
    CHECK(vs_instance_graphics_work_get(m,&work)==VS_OK && !work.last_cpu_attempts &&
          work.total_cpu_attempts==1 && !work.total_device_units);
    pos=0;store(0x20100063,1);store(0x20100001,0);store(0x20100003,0xca);
    store(0x20100005,0xf0);store(0x2010001f,0x10);emit(0x001b);
    CHECK(vs_instance_load_direct(m,guest,pos,BASE,BASE)==VS_OK);
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK &&
          result.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(!m->smpc_pending && m->smpc_sr==0xcc && m->smpc_oreg[0]==0xf1);
    CHECK(vs_instance_destroy(&m)==VS_OK); return 1;
}

static int composition_numerical_limits(void)
{
    const uint8_t sleep[]={0,0x1b};vs_instance *m=NULL;vs_advance_result r;
    uint8_t pixels[VIDEO_FRAME_CAPACITY];vs_video_frame_info info;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&m)==VS_OK);
    for(unsigned mode=0;mode<3;++mode) {
        CHECK(vs_instance_load_direct(m,sleep,sizeof sleep,BASE,BASE)==VS_OK);
        /* Only unreachable arithmetic states are injected. The public contract
         * separately completes all 71680 real charged pixels. */
        m->cpus[0].waiting_for_interrupt=1;
        m->graphics_work.job=VS_GRAPHICS_JOB_COMPOSING;
        m->graphics_pixel=71679;
        m->graphics_work.composition_pixels=mode==0?71680:71679;
        m->graphics_work.transaction_units=mode==1?468992:71679;
        m->video_frame_availability=VIDEO_FRAME_AVAILABLE;
        m->video_frame_id=mode==2?UINT64_MAX:7;
        memset(m->graphics_frames[0],0x3a,sizeof m->graphics_frames[0]);
        const uint64_t category=m->graphics_work.composition_pixels;
        const uint64_t transaction=m->graphics_work.transaction_units;
        CHECK(vs_instance_advance(m,1,&r)==VS_OK && r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LIMIT &&
            !r.fault_pc_valid && !r.fault_opcode_valid && !r.fault_address_valid);
        CHECK(m->graphics_work.composition_pixels==category && m->graphics_work.transaction_units==transaction &&
            !m->graphics_work.last_device_units && m->graphics_pixel==71679 && !m->graphics_published);
        CHECK(vs_instance_copy_video_frame(m,pixels,sizeof pixels,&info)==VS_OK &&
            info.frame_id==(mode==2?UINT64_MAX:7));
        for(size_t i=0;i<sizeof pixels;++i) CHECK(pixels[i]==0x3a);
    }
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

int main(void)
{
    const int overflow=overflow_states(VS_PROFILE_DIRECT_LOAD_GRAPHICS) &&
                       overflow_states(VS_PROFILE_DIRECT_LOAD_AUDIO), sleep=sleeping_pending_work(), composition=composition_numerical_limits();
    puts("TAP version 13\n1..3");
    printf("%s 1 - full budget overflow atomicity and exact integer limits\n",overflow?"ok":"not ok");
    printf("%s 2 - sleeping CPU drains real input and SMPC work\n",sleep?"ok":"not ok");
    printf("%s 3 - composition category transaction and identity limits preserve publication\n",composition?"ok":"not ok");
    if(overflow && sleep && composition) puts("graphics_work_overflow: PASS");
    return overflow && sleep && composition ? 0 : 1;
}
