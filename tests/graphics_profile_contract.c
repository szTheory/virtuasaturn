#include "virtuasaturn/core.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"graphics_profile_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)
#define DEST UINT32_C(0x06020000)
#define FRAME_BYTES (320U*224U*2U)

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

static int metadata(void)
{
    vs_graphics_profile_info info, before;
    vs_profile_info profile;
    vs_video_capability_info video;
    vs_audio_capability_info audio;
    CHECK(VS_PROFILE_DIRECT_LOAD_GRAPHICS == 4);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&profile)==VS_OK);
    CHECK(strcmp(profile.name,"direct-load-vdp1-graphics")==0);
    CHECK(!profile.retail_ipl_available && !profile.firmware_boot_available && !profile.disc_boot_available);
    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&info)==VS_OK);
    CHECK(info.stage==2 && VS_GRAPHICS_STAGE_BASELINE==0 && VS_GRAPHICS_STAGE_DRAWING==1 &&
        VS_GRAPHICS_JOB_CHANGED==7 && VS_GRAPHICS_JOB_COMPOSING==8);
    CHECK(info.time_policy==0 && info.time_policy==VS_GRAPHICS_TIME_SYNTHETIC);
    CHECK(info.order_policy==0 && info.order_policy==VS_GRAPHICS_ORDER_INPUT_SMPC_CPU_DEVICE);
    CHECK(info.memory_policy==0 && info.memory_policy==VS_GRAPHICS_MEMORY_LIVE_AFTER_CPU);
    CHECK(info.register_policy==0 && info.register_policy==VS_GRAPHICS_REGISTERS_ALIGNED_WORD_ONLY);
    CHECK(info.drawing_implemented && info.composition_implemented && !info.audio_available &&
          !info.retail_ipl_available && !info.firmware_boot_available && !info.disc_boot_available &&
          !info.interrupts_available && !info.hardware_timing_qualified);
    CHECK(info.eventual_video_format==1 && info.surface_width==512 && info.surface_height==256 &&
          info.visible_width==320 && info.visible_height==224);
    CHECK(info.ticks_per_call==4096 && info.cpu_attempts_per_tick==1 &&
          info.device_units_per_tick==1 && info.device_units_per_call==4096);
    CHECK(info.command_records_per_list==256 && info.command_words_per_list==4096 &&
          info.source_pixels_per_sprite==65536 && info.source_reads_per_list==131072 &&
          info.drawing_writes_per_list==131072 && info.erase_pixels_per_transaction==131072 &&
          info.composition_pixels_per_transaction==71680 && info.units_per_transaction==468992);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&video)==VS_OK &&
          video.available && video.format==VS_VIDEO_FORMAT_RGB555_BE && video.width==320 && video.height==224);
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&audio)==VS_OK &&
          !audio.available && audio.format==VS_AUDIO_FORMAT_NONE && !audio.channels &&
          !audio.cadence_numerator && !audio.cadence_denominator);
    /* Profile 5 is profile 4 plus the SCSP stream seam: the same literal graphics
     * fields with audio_available set, the same video and an S16 audio descriptor. */
    CHECK(VS_PROFILE_DIRECT_LOAD_AUDIO == 5);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_AUDIO,&profile)==VS_OK);
    CHECK(strcmp(profile.name,"direct-load-scsp-audio")==0);
    memset(&info,0x5a,sizeof info);
    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_AUDIO,&info)==VS_OK);
    CHECK(info.stage==2 && info.time_policy==0 && info.order_policy==0 && info.memory_policy==0 &&
          info.register_policy==0);
    CHECK(info.drawing_implemented==1 && info.composition_implemented==1 && info.audio_available==1 &&
          !info.retail_ipl_available && !info.firmware_boot_available && !info.disc_boot_available &&
          !info.interrupts_available && !info.hardware_timing_qualified);
    CHECK(info.eventual_video_format==1 && info.surface_width==512 && info.surface_height==256 &&
          info.visible_width==320 && info.visible_height==224);
    CHECK(info.ticks_per_call==4096 && info.cpu_attempts_per_tick==1 &&
          info.device_units_per_tick==1 && info.device_units_per_call==4096);
    CHECK(info.command_records_per_list==256 && info.command_words_per_list==4096 &&
          info.source_pixels_per_sprite==65536 && info.source_reads_per_list==131072 &&
          info.drawing_writes_per_list==131072 && info.erase_pixels_per_transaction==131072 &&
          info.composition_pixels_per_transaction==71680 && info.units_per_transaction==468992);
    memset(&video,0x5a,sizeof video); memset(&audio,0x5a,sizeof audio);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_AUDIO,&video)==VS_OK && video.available==1 &&
          video.format==VS_VIDEO_FORMAT_RGB555_BE && video.width==320 && video.height==224);
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_LOAD_AUDIO,&audio)==VS_OK && audio.available==1 &&
          audio.format==VS_AUDIO_FORMAT_S16 && audio.channels==2 &&
          audio.cadence_numerator==512 && audio.cadence_denominator==1);
    memset(&info,0xa5,sizeof info); memcpy(&before,&info,sizeof info);
    for (int id=1;id<=3;++id) {
        CHECK(vs_graphics_profile_get((vs_profile_id)id,&info)==VS_UNSUPPORTED);
        CHECK(memcmp(&info,&before,sizeof info)==0);
    }
    CHECK(vs_graphics_profile_get((vs_profile_id)99,NULL)==VS_INVALID_ARGUMENT);
    return 1;
}

static int bounds_and_outputs(void)
{
    vs_instance *m=NULL;
    vs_advance_result result, result_before;
    vs_graphics_work_info work, before;
    vs_video_frame_info frame, frame_before;
    uint8_t *bytes=malloc(VS_DIRECT_LOAD_IMAGE_CAPACITY+2), *pixels=malloc(FRAME_BYTES);
    CHECK(bytes && pixels);
    memset(bytes,0,VS_DIRECT_LOAD_IMAGE_CAPACITY+2);
    bytes[0]=0xaf; bytes[1]=0xfe; bytes[2]=0; bytes[3]=9; /* BRA self / NOP */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&m)==VS_OK);
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.stop_reason==VS_ADVANCE_STOP_NO_IMAGE);
    CHECK(vs_instance_graphics_work_get(m,&work)==VS_OK && !work.last_cpu_attempts && !work.total_cpu_attempts);
    CHECK(vs_instance_load_direct(m,bytes,65536,BASE,BASE)==VS_OK);
    CHECK(vs_instance_advance(m,0,&result)==VS_OK && !result.consumed_ticks && !result.consumed_instructions);
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.consumed_ticks==4096 && result.total_instructions==4096);
    CHECK(vs_instance_graphics_work_get(m,&work)==VS_OK && work.last_cpu_attempts==4096 &&
          work.total_cpu_attempts==4096 && !work.last_device_units && !work.total_device_units);
    before=work;
    memset(&result,0xa5,sizeof result); memcpy(&result_before,&result,sizeof result);
    CHECK(vs_instance_advance(m,4097,&result)==VS_LIMIT_EXCEEDED && memcmp(&result,&result_before,sizeof result)==0);
    CHECK(vs_instance_advance(m,UINT64_MAX,&result)==VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_graphics_work_get(m,&work)==VS_OK && memcmp(&work,&before,sizeof work)==0);
    CHECK(vs_instance_load_direct(m,bytes,65538,1,1)==VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_load_direct(m,bytes,0,BASE,BASE)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(m,NULL,2,BASE,BASE)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(m,bytes,3,BASE,BASE)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(m,bytes,4,BASE+1,BASE)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(m,bytes,4,BASE,BASE+1)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(m,bytes,4,0x060efffe,0x060efffe)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(m,bytes,4,0x26004000,0x26004000)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(m,bytes,4,BASE,BASE+4)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_graphics_work_get(m,&work)==VS_OK && memcmp(&work,&before,sizeof work)==0);
    uint8_t code[4]; CHECK(vs_instance_read_memory(m,0x26004000,code,4)==VS_OK && memcmp(code,bytes,4)==0);
    memset(pixels,0xa5,FRAME_BYTES); memset(&frame,0x5a,sizeof frame); memcpy(&frame_before,&frame,sizeof frame);
    CHECK(vs_instance_copy_video_frame(m,NULL,FRAME_BYTES,&frame)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_copy_video_frame(m,pixels,FRAME_BYTES-1,&frame)==VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_copy_video_frame(m,pixels,FRAME_BYTES,(vs_video_frame_info *)(void *)pixels)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_copy_video_frame(m,pixels,FRAME_BYTES,&frame)==VS_NOT_READY);
    CHECK(memcmp(&frame,&frame_before,sizeof frame)==0);
    for(size_t i=0;i<FRAME_BYTES;++i) CHECK(pixels[i]==0xa5);
    CHECK(vs_instance_graphics_work_get(NULL,&work)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_graphics_work_get(m,NULL)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_advance(m,0,&result)==VS_OK);
    CHECK(vs_instance_graphics_work_get(m,&work)==VS_OK && work.last_cpu_attempts==0 && work.total_cpu_attempts==4096);
    CHECK(vs_instance_load_direct(m,bytes,4,BASE,BASE)==VS_OK);
    CHECK(vs_instance_graphics_work_get(m,&work)==VS_OK && !work.total_cpu_attempts && !work.total_device_units);
    CHECK(vs_instance_advance(m,1,&result)==VS_OK);
    CHECK(vs_instance_reset(m)==VS_OK);
    CHECK(vs_instance_graphics_work_get(m,&work)==VS_OK && !work.last_cpu_attempts && !work.total_cpu_attempts);
    CHECK(vs_instance_destroy(&m)==VS_OK); free(bytes); free(pixels); return 1;
}

/* Independent small literal assembler: public execution, no private state writes. */
static uint16_t words[256];
static size_t cursor, loads[64], count;
static uint32_t values[64];
static void emit(uint16_t word) { words[cursor++]=word; }
static void literal(unsigned reg,uint32_t value) {
    loads[count]=cursor; values[count++]=value; emit((uint16_t)(0xd000U|(reg<<8)));
}
static void store(uint32_t address,uint32_t value,unsigned width) {
    literal(1,address); literal(0,value); emit((uint16_t)(0x2100U|width));
}
static size_t finish(uint8_t *image) {
    if(cursor&1U) emit(9);
    for(size_t i=0;i<count;++i) {
        words[loads[i]]|=(uint16_t)((BASE+(uint32_t)(cursor*2)-((BASE+(uint32_t)(loads[i]*2)+4)&~3U))/4);
        emit((uint16_t)(values[i]>>16)); emit((uint16_t)values[i]);
    }
    for(size_t i=0;i<cursor;++i) {image[i*2]=(uint8_t)(words[i]>>8);image[i*2+1]=(uint8_t)words[i];}
    return cursor*2;
}
static int bus_baseline(void)
{
    uint8_t image[512], report[8]; vs_instance *m=NULL; vs_advance_result result;
    cursor=count=0;
    store(0x05e00000,0x83e0,1); /* VDP2 word readback through guest. */
    literal(1,0x05e00000); emit(0x6011); literal(1,DEST); emit(0x2101);
    store(0x20100063,1,0); store(0x20100001,0,0); store(0x20100003,0xca,0);
    store(0x20100005,0xf0,0); store(0x2010001f,0x10,0);
    const uint32_t regs[]={0x63,0x61,0x21,0x23,0x25,0x27};
    for(size_t i=0;i<6;++i) {
        literal(1,0x20100000+regs[i]); emit(0x6010);
        literal(1,DEST+2+(uint32_t)i); emit(0x2100);
    }
    emit(0x001b);
    const size_t size=finish(image);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&m)==VS_OK);
    CHECK(vs_instance_load_direct(m,image,size,BASE,BASE)==VS_OK);
    const vs_input_event input={0,1U<<5};
    CHECK(vs_instance_schedule_input(m,&input,1)==VS_OK);
    memset(image,0,sizeof image); /* Prove copied code/literals. */
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(vs_instance_read_memory(m,DEST,report,sizeof report)==VS_OK);
    const uint8_t expected[]={0x83,0xe0,0,0xcc,0xf1,2,0xfb,0xff};
    CHECK(memcmp(report,expected,sizeof expected)==0);
    cursor=count=0; store(0x05c00000,0x8000,1); emit(0x001b);
    const size_t fault_size=finish(image);
    CHECK(vs_instance_load_direct(m,image,fault_size,BASE,BASE)==VS_OK);
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(vs_instance_read_memory(m,0x05c00000,report,2)==VS_OK && report[0]==0x80 && !report[1]);
    CHECK(vs_instance_destroy(&m)==VS_OK); return 1;
}

/* Inline literal pools let long stress guests use the same public instruction path. */
static uint8_t guest[65536];
static size_t gp;
static void op(uint16_t value) { guest[gp++]=(uint8_t)(value>>8);guest[gp++]=(uint8_t)value; }
static void imm(unsigned reg,uint32_t value)
{
    if(gp&3U) op(9);
    op((uint16_t)(0xd000U|(reg<<8)|1));op(0xa003);op(9);op(9);
    op((uint16_t)(value>>16));op((uint16_t)value);
}
static void put(uint32_t address,uint32_t value,unsigned width)
{imm(1,address);imm(0,value);op((uint16_t)(0x2100U|width));}
static void get(uint32_t address,uint32_t destination,unsigned width)
{imm(1,address);op((uint16_t)(0x6010U|width));imm(1,destination);op((uint16_t)(0x2100U|width));}
static void delay(unsigned ticks) { for(unsigned i=0;i<ticks;++i) op(9); }
static void sprite(unsigned record,uint16_t source,uint16_t size,uint16_t x,uint16_t y)
{
    const uint32_t a=0x05c00000U+record*32;
    put(a+4,0x0028,1);put(a+8,source,1);put(a+10,size,1);put(a+12,x,1);put(a+14,y,1);
}
static void erase_config(uint16_t right)
{put(0x05d00000,0,1);put(0x05d00006,0x83e0,1);put(0x05d00008,0,1);put(0x05d0000a,right,1);}
static int launch(vs_instance **m)
{
    CHECK(gp<=sizeof guest);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,m)==VS_OK);
    CHECK(vs_instance_load_direct(*m,guest,gp,BASE,BASE)==VS_OK);return 1;
}
static int drain(vs_instance *m,unsigned chunk,vs_advance_result *r)
{
    for(unsigned calls=0;calls<1000000;++calls) {
        CHECK(vs_instance_advance(m,chunk,r)==VS_OK);
        CHECK(r->total_ticks<=1000000);
        if(r->stop_reason!=VS_ADVANCE_STOP_BUDGET_EXHAUSTED) return 1;
    }
    CHECK(0);return 0;
}
static int raw(vs_instance *m,uint32_t offset,uint16_t expected)
{
    uint8_t b[2];CHECK(vs_instance_read_memory(m,0x05c80000U+offset,b,2)==VS_OK);
    CHECK(((uint16_t)b[0]<<8|b[1])==expected);return 1;
}
static void composition_config(void)
{
    const uint16_t offsets[]={0,0x10,0x12,0x20,0x28,0x78,0x7c,0xe0,0xf0,0xf8};
    const uint16_t values[]={0x8000,0x44ef,0xffff,0x0101,0x32,1,1,0x20,2,1};
    for(unsigned i=0;i<10;++i) put(0x05f80000U+offsets[i],values[i],1);
}
static void composition_wait(void)
{imm(2,24000);imm(3,0);op(0x72ff);op(0x3230);op(0x8bfc);}
static void compose_scene(uint16_t fill)
{
    gp=0;composition_config();
    sprite(0,0x100,0x0101,0,0);sprite(1,0x110,0x0101,1,0);
    sprite(2,0x120,0x0101,318,0);put(0x05c00060,0x8000,1);
    const uint16_t p[]={0x801f,0x8000,0,0x7fff,0x801f,0x7fff,1,1};
    for(unsigned i=0;i<8;++i) put(0x05c00800+i*2,p[i],1);
    put(0x05c00880,0x83e00000,2);put(0x05c00900,0x8000801f,2);
    put(0x05e00004,0x4210,1);put(0x05e00006,0x4210,1);
    put(0x05e00008,0x4210,1);put(0x05e0000a,0x4210,1);
    put(0x05e0027c,0x4210,1);put(0x05e0027e,0x4210,1);
    erase_config(0x0200);put(0x05d00006,fill,1);put(0x05d00004,1,1);delay(128);
    put(0x05d00002,2,1);delay(8);put(0x05d00002,3,1);
}
static unsigned frame_word(const uint8_t *p,unsigned index)
{return (unsigned)p[index*2]<<8|p[index*2+1];}

static int composed_partitions(void)
{
    uint8_t *reference=malloc(FRAME_BYTES),*pixels=malloc(FRAME_BYTES+2);
    CHECK(reference && pixels);vs_graphics_work_info reference_work={0};uint64_t end=0;
    compose_scene(0x83e0);op(0x001b);
    for(unsigned mode=0;mode<4;++mode) {
        const unsigned regular[]={1,8,4096},irregular[]={3,1,17,2,31};
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;vs_video_frame_info info;
        CHECK(launch(&m));unsigned calls=0;
        do {
            const unsigned chunk=mode<3?regular[mode]:irregular[calls%5];
            CHECK(vs_instance_advance(m,chunk,&r)==VS_OK && !r.fault_kind);
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.last_device_units<=chunk);
            CHECK(w.transaction_units==w.command_words+w.source_reads+w.drawing_writes+w.erase_pixels+w.composition_pixels);
            CHECK(w.composition_pixels<=71680 && ++calls<200000);
            if(w.job==VS_GRAPHICS_JOB_COMPOSING && w.composition_pixels%8192==1) {
                memset(pixels,0xa5,FRAME_BYTES+2);memset(&info,0x5a,sizeof info);
                vs_video_frame_info before=info;
                CHECK(vs_instance_copy_video_frame(m,pixels+1,FRAME_BYTES,&info)==VS_NOT_READY &&
                    !memcmp(&info,&before,sizeof info));
                for(unsigned i=0;i<FRAME_BYTES+2;++i) CHECK(pixels[i]==0xa5);
            }
        } while(r.stop_reason!=VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
        memset(pixels,0xa5,FRAME_BYTES+2);
        CHECK(vs_instance_copy_video_frame(m,pixels+1,FRAME_BYTES,&info)==VS_OK && info.frame_id==1 &&
            pixels[0]==0xa5 && pixels[FRAME_BYTES+1]==0xa5);
        const unsigned first[]={0x1f,0x3e0,0x4210,0x4210,0x1f,0x4210,0,0};
        for(unsigned i=0;i<8;++i) CHECK(frame_word(pixels+1,i)==first[i]);
        CHECK(frame_word(pixels+1,318)==0 && frame_word(pixels+1,319)==0x1f && frame_word(pixels+1,320)==0);
        w.last_cpu_attempts=w.last_device_units=0;
        if(!mode) {memcpy(reference,pixels+1,FRAME_BYTES);reference_work=w;end=r.total_ticks;}
        else CHECK(!memcmp(reference,pixels+1,FRAME_BYTES) && !memcmp(&reference_work,&w,sizeof w) && end==r.total_ticks);
        CHECK(w.composition_pixels==71680 && w.job==VS_GRAPHICS_JOB_CHANGED);
        CHECK(vs_instance_advance(m,0,&r)==VS_OK && !r.consumed_ticks);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    free(reference);free(pixels);return 1;
}

static int composition_latch_live(void)
{
    for(unsigned mode=0;mode<2;++mode) {
        vs_instance *m=NULL;vs_advance_result r;uint8_t *pixels=malloc(FRAME_BYTES);vs_video_frame_info info;
        CHECK(pixels);gp=0;composition_config();put(0x05e00000,0x42104210,2);
        put(0x05c00000,0x8000,1);erase_config(0x0200);put(0x05d00004,1,1);delay(16);
        put(0x05d00002,2,1);delay(8);
        imm(2,0x05e00000U+mode*2);imm(3,0x03e0);put(0x05d00002,3,1);
        op(0x2231); /* CPU write at composition pixel 1's timestamp. */
        put(0x05f800e0,0,1); /* Next transaction only. */
        op(0x001b);CHECK(launch(&m) && drain(m,4096,&r) && !r.fault_kind);
        CHECK(vs_instance_copy_video_frame(m,pixels,FRAME_BYTES,&info)==VS_OK && info.frame_id==1);
        CHECK(frame_word(pixels,0)==0x4210 && frame_word(pixels,1)==(mode?0x03e0:0x4210));
        free(pixels);CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    return 1;
}

static void fill_source(uint32_t address,uint32_t value,uint32_t longs);
static int composition_retention(void)
{
    /* Valid output first, then a second transaction with independently bad
     * active config, encoded surface, guest code, command, or busy control. */
    for(unsigned mode=0;mode<14;++mode) {
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;vs_video_frame_info info;
        uint8_t *good=malloc(FRAME_BYTES),*pixels=malloc(FRAME_BYTES+2);CHECK(good && pixels);
        compose_scene(mode==5?1:0x83e0);
        composition_wait();put(0x05c00000,0x8000,1);
        for(unsigned field=1;field<16;++field) put(0x05c00000+field*2,0,1);
        if(mode==12) fill_source(0x05c00000,0,2048);
        if(mode==12) for(unsigned record=0;record<256;++record) {
            put(0x05c00000+record*32,0,1);sprite(record,0x400,0x0101,0,0);
        }
        if(mode==6) put(0x05c00000,1,1);
        if(mode==13) {
            put(0x05c00000,0,1);sprite(0,0x100,0x0101,0,0);
            put(0x05c00020,0x8000,1);
            for(unsigned field=1;field<16;++field) put(0x05c00020+field*2,0,1);
        }
        put(0x05d00004,1,1);
        if(mode!=12) {
        delay(mode==13?128:16);put(0x05d00002,2,1);delay(8);
        if(mode==0) put(0x05f80000,0,1);
        if(mode==1) {put(0x05f80020,0,1);put(0x05f80028,0,1);}
        if(mode==2) put(0x05f800e0,0,1);
        if(mode==3) put(0x05f800ec,1,1);
        if(mode==4) put(0x05f80028,0,1);
        if(mode==7) {put(0x05f80020,2,1);}
        if(mode==8) {put(0x05f80020,0,1);put(0x05f800e0,0,1);}
        if(mode==9) put(0x05f800f0,1,1);
        put(0x05d00002,3,1);
        if(mode==10) {delay(16);op(0xffff);}
        if(mode==11) put(0x05d00004,1,1);
        }
        op(0x001b);CHECK(launch(&m));
        do {CHECK(vs_instance_advance(m,1,&r)==VS_OK && !r.fault_kind);
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK);
        } while(w.job!=VS_GRAPHICS_JOB_CHANGED);
        CHECK(vs_instance_copy_video_frame(m,good,FRAME_BYTES,&info)==VS_OK && info.frame_id==1);
        int second=0;
        do {
            CHECK(vs_instance_advance(m,1,&r)==VS_OK && vs_instance_graphics_work_get(m,&w)==VS_OK);
            if(w.job==VS_GRAPHICS_JOB_FETCH) second=1;
            if(second && w.job!=VS_GRAPHICS_JOB_CHANGED &&
                (r.total_ticks%8192==1 || w.job==VS_GRAPHICS_JOB_WRITE || w.erase_pixels==1) && !r.fault_kind) {
                CHECK(vs_instance_copy_video_frame(m,pixels+1,FRAME_BYTES,&info)==VS_OK && info.frame_id==1 &&
                    !memcmp(good,pixels+1,FRAME_BYTES));
            }
            CHECK(r.total_ticks<300000);
        } while(r.stop_reason==VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
        CHECK(second);
        if(mode<2 || mode==13) {
            CHECK(!r.fault_kind && vs_instance_copy_video_frame(m,pixels+1,FRAME_BYTES,&info)==VS_OK && info.frame_id==2);
            if(mode==0) for(unsigned i=0;i<FRAME_BYTES;++i) CHECK(!pixels[i+1]);
            if(mode==1) CHECK(frame_word(pixels+1,2)==0x3e0 && frame_word(pixels+1,8)==0);
        } else {
            CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
            if(mode==12) CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LIMIT);
            CHECK(vs_instance_copy_video_frame(m,pixels+1,FRAME_BYTES,&info)==VS_OK && info.frame_id==1 &&
                !memcmp(good,pixels+1,FRAME_BYTES));
            if(mode==2 || mode==3 || mode==4 || mode==7 || mode==8 || mode==9)
                CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_CONFIGURATION && w.front_surface==1 && w.job==VS_GRAPHICS_JOB_ERASED);
        }
        memset(pixels,0xa5,FRAME_BYTES+2);memset(&info,0x5a,sizeof info);vs_video_frame_info saved=info;
        CHECK(vs_instance_copy_video_frame(NULL,pixels+1,0,&info)==VS_INVALID_ARGUMENT);
        CHECK(vs_instance_copy_video_frame(m,NULL,0,&info)==VS_INVALID_ARGUMENT);
        CHECK(vs_instance_copy_video_frame(m,pixels+1,FRAME_BYTES-1,&info)==VS_LIMIT_EXCEEDED);
        CHECK(vs_instance_copy_video_frame(m,pixels+1,FRAME_BYTES,(vs_video_frame_info *)(void *)(pixels+8))==VS_INVALID_ARGUMENT);
        CHECK(!memcmp(&info,&saved,sizeof info));
        for(unsigned i=0;i<FRAME_BYTES+2;++i) CHECK(pixels[i]==0xa5);
        CHECK(vs_instance_destroy(&m)==VS_OK);free(good);free(pixels);
    }
    return 1;
}

static int composition_cancellation(void)
{
    for(unsigned reload=0;reload<4;++reload) {
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;vs_video_frame_info info;
        uint8_t *pixels=malloc(FRAME_BYTES);CHECK(pixels);compose_scene(0x83e0);
        if(reload>=2) {
            composition_wait();put(0x05c00000,0x8000,1);
            for(unsigned field=1;field<16;++field) put(0x05c00000+field*2,0,1);
            put(0x05d00004,1,1);delay(16);put(0x05d00002,2,1);delay(8);put(0x05d00002,3,1);
        }
        op(0x001b);CHECK(launch(&m));
        do {CHECK(vs_instance_advance(m,1,&r)==VS_OK && !r.fault_kind);
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK);
        } while(w.composition_pixels!=17 || (reload>=2 && w.front_surface!=0));
        if(reload>=2) CHECK(vs_instance_copy_video_frame(m,pixels,FRAME_BYTES,&info)==VS_OK && info.frame_id==1);
        if(reload&1U) CHECK(vs_instance_load_direct(m,guest,gp,BASE,BASE)==VS_OK);
        else {
            CHECK(vs_instance_reset(m)==VS_OK && vs_instance_copy_video_frame(m,pixels,FRAME_BYTES,&info)==VS_NOT_READY);
            CHECK(vs_instance_load_direct(m,guest,gp,BASE,BASE)==VS_OK);
        }
        CHECK(vs_instance_copy_video_frame(m,pixels,FRAME_BYTES,&info)==VS_NOT_READY);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && !w.composition_pixels && !w.total_device_units && w.job==VS_GRAPHICS_JOB_IDLE);
        CHECK(drain(m,4096,&r) && !r.fault_kind && vs_instance_copy_video_frame(m,pixels,FRAME_BYTES,&info)==VS_OK &&
            info.frame_id==(reload>=2?2U:1U));
        CHECK(vs_instance_reset(m)==VS_OK && vs_instance_copy_video_frame(m,pixels,FRAME_BYTES,&info)==VS_NOT_READY);
        CHECK(vs_instance_destroy(&m)==VS_OK);free(pixels);
    }
    return 1;
}
static int drawing_tracer(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
    uint8_t report[8];
    gp=0; composition_config();put(0x05e00004,0x4210,1); sprite(0,0x100,0x0101,0,0);put(0x05c00020,0x8000,1);
    put(0x05c00800,0x801f8000,2);erase_config(0x0200);
    put(0x05d00004,1,1);delay(64);
    get(0x05c80000,DEST,2);get(0x05d00010,DEST+4,1);
    put(0x05d00002,2,1);delay(8);put(0x05d00002,3,1);op(0x001b);
    CHECK(launch(&m));
    do {CHECK(vs_instance_advance(m,1,&r)==VS_OK && !r.fault_kind);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK);
    } while(w.composition_pixels!=71679);
    uint8_t *partial=malloc(FRAME_BYTES);vs_video_frame_info partial_info;
    CHECK(partial && vs_instance_copy_video_frame(m,partial,FRAME_BYTES,&partial_info)==VS_NOT_READY);
    CHECK(vs_instance_advance(m,0,&r)==VS_OK && !r.consumed_ticks);
    CHECK(vs_instance_advance(m,1,&r)==VS_OK);free(partial);
    CHECK(drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(vs_instance_read_memory(m,DEST,report,6)==VS_OK);
    const uint8_t expected[]={0x80,0x1f,0x80,0,0,2};
    CHECK(memcmp(report,expected,6)==0);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.job==VS_GRAPHICS_JOB_CHANGED &&
        w.front_surface==1 && w.drawing_surface==0 && w.edsr==2 &&
        w.command_records==2 && w.command_words==32 && w.source_reads==8 && w.drawing_writes==2 &&
        w.erase_pixels==8 && w.composition_pixels==71680 && w.transaction_units==71730 && w.total_device_units==71730);
    for(unsigned x=0;x<8;++x) CHECK(raw(m,x*2,0x83e0));
    uint8_t *frame=malloc(FRAME_BYTES);vs_video_frame_info info;
    CHECK(frame);memset(frame,0xa5,FRAME_BYTES);memset(&info,0x5a,sizeof info);
    CHECK(vs_instance_copy_video_frame(m,frame,FRAME_BYTES,&info)==VS_OK && info.frame_id==1);
    for(size_t i=0;i<FRAME_BYTES;++i) CHECK(frame[i]==(i==1?0x1f:i==4?0x42:i==5?0x10:0));
    free(frame);CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

static int drawing_partitions(void)
{
    vs_graphics_work_info reference={0};uint8_t expected[32]={0};
    gp=0;sprite(0,0x100,0x0102,0,0);sprite(1,0x110,0x0101,1,0);put(0x05c00040,0x8000,1);
    const uint16_t pattern[]={0x801f,0x8000,0,0x7fff,0x801f,0x7fff,1,0x801f,
        0x83e0,0x7fff,0x8000,0x7fff,1,1,1,1};
    for(unsigned i=0;i<16;++i) put(0x05c00800+i*2,pattern[i],1);
    put(0x05c00880,0x83e00000,2);put(0x05d00004,1,1);op(0x001b);
    for(unsigned mode=0;mode<4;++mode) {
        const unsigned irregular[]={3,1,17,2,31};const unsigned chunks[]={1,8,4096};
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
        CHECK(launch(&m));uint64_t cpu=0,device=0;unsigned calls;
        for(calls=0;calls<10000;++calls) {
            const unsigned chunk=mode<3?chunks[mode]:irregular[calls%5];
            CHECK(vs_instance_advance(m,chunk,&r)==VS_OK);
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.last_cpu_attempts==r.consumed_instructions &&
                w.last_device_units<=r.consumed_ticks && w.last_device_units<=chunk);
            cpu+=w.last_cpu_attempts;device+=w.last_device_units;
            CHECK(cpu==w.total_cpu_attempts && device==w.total_device_units);
            const vs_graphics_work_info before=w;
            vs_advance_result untouched,sentinel;memset(&untouched,0xa5,sizeof untouched);sentinel=untouched;
            CHECK(vs_instance_advance(m,4097,&untouched)==VS_LIMIT_EXCEEDED && memcmp(&untouched,&sentinel,sizeof untouched)==0);
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && memcmp(&w,&before,sizeof w)==0);
            CHECK(vs_instance_advance(m,0,&r)==VS_OK && !r.consumed_ticks);
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && !w.last_cpu_attempts && !w.last_device_units);
            vs_graphics_work_info zero=before;zero.last_cpu_attempts=zero.last_device_units=0;
            CHECK(memcmp(&zero,&w,sizeof w)==0);
            CHECK(vs_instance_advance(m,0,&r)==VS_OK);
            if(w.job==VS_GRAPHICS_JOB_DRAWN) break;
        }
        CHECK(calls<10000 && w.command_records==3 && w.command_words==48 && w.source_reads==18 &&
            w.drawing_writes==6 && w.transaction_units==72 && w.edsr==2);
        CHECK(vs_instance_advance(m,1,&r)==VS_OK && r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
        CHECK(raw(m,0,0x801f) && raw(m,2,0x83e0) && raw(m,4,0) && raw(m,8,0x801f) && raw(m,12,0));
        CHECK(raw(m,1024,0x83e0) && raw(m,1028,0x8000) && raw(m,1032,0));
        uint8_t pixels[32];CHECK(vs_instance_read_memory(m,0x05c80000,pixels,16)==VS_OK);
        CHECK(vs_instance_read_memory(m,0x05c80400,pixels+16,16)==VS_OK);
        w.last_cpu_attempts=w.last_device_units=0;
        if(!mode) {reference=w;memcpy(expected,pixels,32);}
        else CHECK(memcmp(&reference,&w,sizeof w)==0 && memcmp(expected,pixels,32)==0);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    return 1;
}

static int live_sampling(void)
{
    for(unsigned mode=0;mode<4;++mode) {
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
        gp=0;sprite(0,0x100,0x0101,0,0);put(0x05c00020,0x8000,1);
        put(0x05c00800,0x801f,1);put(0x05c00880,0x83e0,1);
        imm(2,mode<2?0x05c00008:0x05c00800);imm(3,mode<2?0x110:0x83e0);
        put(0x05d00004,1,1);
        delay(mode<2?(mode==0?3:4):(mode==2?15:16));op(0x2231);op(0x001b);
        CHECK(launch(&m) && drain(m,1,&r));
        CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
        CHECK(raw(m,0,(mode==0 || mode==2)?0x83e0:0x801f));
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.source_reads==8 && w.drawing_writes==1);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    return 1;
}

static int cancellation_and_cpu_fault(void)
{
    for(unsigned mode=0;mode<4;++mode) {
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
        gp=0;sprite(0,0x100,0x0101,0,0);put(0x05c00020,0x8000,1);put(0x05c00800,0x801f,1);
        erase_config(0x0200);put(0x05d00004,1,1);
        if(mode==3) {op(0xffff);op(0x001b);}
        else {delay(64);put(0x05d00002,2,1);op(0x001b);}
        CHECK(launch(&m));unsigned calls;
        for(calls=0;calls<10000;++calls) {
            CHECK(vs_instance_advance(m,1,&r)==VS_OK && vs_instance_graphics_work_get(m,&w)==VS_OK);
            if(mode==0 && w.job==VS_GRAPHICS_JOB_FETCH && w.command_words==2) break;
            if(mode==1 && w.job==VS_GRAPHICS_JOB_WRITE) break;
            if(mode==2 && w.job==VS_GRAPHICS_JOB_ERASE && w.erase_pixels==1) break;
            if(mode==3 && r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT) break;
        }
        CHECK(calls<10000);
        if(mode==3) {
            CHECK(r.fault_kind==VS_GUEST_FAULT_UNKNOWN_OPCODE && r.fault_pc_valid && r.fault_opcode_valid &&
                w.command_words==1 && !w.last_device_units);
            const uint64_t units=w.total_device_units;
            CHECK(vs_instance_advance(m,4096,&r)==VS_OK && !r.consumed_ticks);
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.total_device_units==units);
        }
        vs_instance_state before,after;CHECK(vs_instance_get_state(m,&before)==VS_OK);
        CHECK(vs_instance_reset(m)==VS_OK && vs_instance_get_state(m,&after)==VS_OK && after.reset_generation==before.reset_generation+1);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.job==VS_GRAPHICS_JOB_IDLE &&
            w.drawing_surface==1 && !w.front_surface && !w.edsr && !w.total_device_units && !w.transaction_units);
        CHECK(raw(m,0,0));
        CHECK(vs_instance_advance(m,1,&r)==VS_OK && r.stop_reason==VS_ADVANCE_STOP_NO_IMAGE && !r.fault_kind);
        CHECK(vs_instance_load_direct(m,guest,gp,BASE,BASE)==VS_OK);
        for(calls=0;calls<10000;++calls) {
            CHECK(vs_instance_advance(m,1,&r)==VS_OK && vs_instance_graphics_work_get(m,&w)==VS_OK);
            if((mode==2 && w.job==VS_GRAPHICS_JOB_ERASE) || (mode==1 && w.job==VS_GRAPHICS_JOB_WRITE) ||
                ((mode==0 || mode==3) && w.job==VS_GRAPHICS_JOB_FETCH)) break;
        }
        CHECK(calls<10000);
        const uint8_t sleep[]={0,0x1b};
        CHECK(vs_instance_get_state(m,&before)==VS_OK && vs_instance_load_direct(m,sleep,2,BASE,BASE)==VS_OK);
        CHECK(vs_instance_get_state(m,&after)==VS_OK && before.reset_generation==after.reset_generation);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && !w.total_device_units && !w.transaction_units &&
            !w.edsr && w.job==VS_GRAPHICS_JOB_IDLE && raw(m,0,0));
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    return 1;
}

static int bus_edges(void)
{
    vs_instance *m=NULL;vs_advance_result r;uint8_t bytes[8],before[8];
    gp=0;
    for(unsigned width=0;width<3;++width) {
        const uint32_t n=1U<<width;
        put(0x05c80000U-n,0x89abcdef,width);get(0x05c80000U-n,DEST+width*4,width);
        get(0x05cc0000U-n,DEST+16+width*4,width);
    }
    put(0x05c00000,0x12345678,2);put(0x05c00004,0x9abc,1);put(0x05c00006,0xde,0);
    op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(vs_instance_read_memory(m,DEST,bytes,1)==VS_OK && bytes[0]==0xef);
    CHECK(vs_instance_read_memory(m,DEST+4,bytes,2)==VS_OK && bytes[0]==0xcd && bytes[1]==0xef);
    CHECK(vs_instance_read_memory(m,DEST+8,bytes,4)==VS_OK && memcmp(bytes,"\x89\xab\xcd\xef",4)==0);
    CHECK(vs_instance_read_memory(m,DEST+16,bytes,1)==VS_OK && !bytes[0]);
    CHECK(vs_instance_read_memory(m,DEST+20,bytes,2)==VS_OK && !bytes[0] && !bytes[1]);
    CHECK(vs_instance_read_memory(m,DEST+24,bytes,4)==VS_OK && !bytes[0] && !bytes[1] && !bytes[2] && !bytes[3]);
    CHECK(vs_instance_read_memory(m,0x05c00001,bytes,5)==VS_OK && memcmp(bytes,"\x34\x56\x78\x9a\xbc",5)==0);
    CHECK(vs_instance_read_memory(m,0x05c80000,NULL,0)==VS_OK && vs_instance_read_memory(m,0x05cc0000,NULL,0)==VS_OK);
    const uint32_t invalid[]={0x05bfffff,0x05cc0000,0x25c00000,0x05d00010,0xffffffff};
    for(unsigned i=0;i<5;++i) {
        memset(bytes,0xa5,8);memcpy(before,bytes,8);
        CHECK(vs_instance_read_memory(m,invalid[i],bytes,8)==VS_INVALID_ARGUMENT && memcmp(bytes,before,8)==0);
    }
    CHECK(vs_instance_read_memory(m,0x05cbffff,bytes,2)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_read_memory(m,0x05c7ffff,bytes,2)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_read_memory(m,0x05cc0001,NULL,0)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_read_memory(m,0x05c00000,bytes,SIZE_MAX)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_destroy(&m)==VS_OK);
    /* Every forbidden bus path is an actual CPU instruction, with CPU provenance. */
    const struct {uint32_t address,value;unsigned width,read;vs_guest_fault_kind kind;} bad[]={
        {0x05c7ffff,1,1,0,VS_GUEST_FAULT_DATA_ALIGNMENT},
        {0x05c7fffe,1,2,0,VS_GUEST_FAULT_DATA_ALIGNMENT},
        {0x05cc0000,0,0,1,VS_GUEST_FAULT_DATA_RANGE},
        {0x05c80000,1,0,0,VS_GUEST_FAULT_DATA_RANGE},
        {0x05c80000,1,1,0,VS_GUEST_FAULT_DATA_RANGE},
        {0x05c80000,1,2,0,VS_GUEST_FAULT_DATA_RANGE},
        {0x25c00000,1,2,0,VS_GUEST_FAULT_DATA_RANGE},
        {0x05d00000,0,0,0,VS_GUEST_FAULT_GRAPHICS_CONFIGURATION},
        {0x05d00000,0,2,0,VS_GUEST_FAULT_GRAPHICS_CONFIGURATION},
        {0x05d00000,1,1,0,VS_GUEST_FAULT_GRAPHICS_CONFIGURATION},
        {0x05d00001,0,1,0,VS_GUEST_FAULT_DATA_ALIGNMENT},
        {0x05d00010,0,1,0,VS_GUEST_FAULT_GRAPHICS_CONFIGURATION},
        {0x05d0000c,0,1,0,VS_GUEST_FAULT_GRAPHICS_CONFIGURATION},
        {0x05d00004,2,1,0,VS_GUEST_FAULT_GRAPHICS_CONFIGURATION},
        {0x05d00002,0,1,0,VS_GUEST_FAULT_GRAPHICS_CONFIGURATION},
        {0x05d00008,0x8000,1,0,VS_GUEST_FAULT_GRAPHICS_RANGE},
        {0x05d00008,256,1,0,VS_GUEST_FAULT_GRAPHICS_RANGE},
        {0x05d0000a,0x82ff,1,0,VS_GUEST_FAULT_GRAPHICS_RANGE},
        {0x05d0000a,0,1,0,VS_GUEST_FAULT_GRAPHICS_RANGE},
        {0x05d0000a,0x0300,1,0,VS_GUEST_FAULT_GRAPHICS_RANGE},
        {0x05d00000,0,1,1,VS_GUEST_FAULT_DATA_RANGE},
        {0x05d00010,0,0,1,VS_GUEST_FAULT_DATA_RANGE},
        {0x05d00010,0,2,1,VS_GUEST_FAULT_DATA_RANGE}
    };
    for(size_t i=0;i<sizeof bad/sizeof bad[0];++i) {
        gp=0;if(bad[i].read) get(bad[i].address,DEST,bad[i].width);else put(bad[i].address,bad[i].value,bad[i].width);
        op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
        CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT && r.fault_kind==bad[i].kind &&
            r.fault_pc_valid && r.fault_opcode_valid && !r.fault_cpu_valid && r.fault_address_valid && r.fault_address==bad[i].address);
        CHECK(raw(m,0,0));CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    return 1;
}

static int malformed_commands(void)
{
    /* Each nonzero forbidden field is independently reached after a full latch. */
    for(unsigned field=0;field<16;++field) {
        if(field==2 || field==4 || field==5 || field==6 || field==7) continue;
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
        gp=0;sprite(0,0x100,0x0101,0,0);put(0x05c00000+field*2,1,1);
        put(0x05d00004,1,1);op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
        CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND && !r.fault_pc_valid && !r.fault_opcode_valid &&
            !r.fault_cpu_valid && r.fault_address==0x05c00000 && r.fault_address_valid);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_words==16 && w.command_records==1 &&
            !w.source_reads && !w.drawing_writes && !w.edsr && !w.front_surface);
        const uint64_t units=w.total_device_units;
        CHECK(vs_instance_advance(m,4096,&r)==VS_OK && !r.consumed_ticks && r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.total_device_units==units && !w.last_device_units);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    const struct {unsigned field;uint16_t value;vs_guest_fault_kind fault;} cases[]={
        {2,0x0029,VS_GUEST_FAULT_GRAPHICS_COMMAND},{5,0xc101,VS_GUEST_FAULT_GRAPHICS_COMMAND},
        {5,0,VS_GUEST_FAULT_GRAPHICS_RANGE},{5,0x0100,VS_GUEST_FAULT_GRAPHICS_RANGE},
        {5,0x0001,VS_GUEST_FAULT_GRAPHICS_RANGE},{6,0xffff,VS_GUEST_FAULT_GRAPHICS_RANGE},
        {7,0xffff,VS_GUEST_FAULT_GRAPHICS_RANGE},{6,505,VS_GUEST_FAULT_GRAPHICS_RANGE},
        {7,256,VS_GUEST_FAULT_GRAPHICS_RANGE},{4,0xffff,VS_GUEST_FAULT_GRAPHICS_RANGE},
        {5,0x3f83,VS_GUEST_FAULT_GRAPHICS_RANGE}
    };
    for(size_t i=0;i<sizeof cases/sizeof cases[0];++i) {
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
        gp=0;sprite(0,0x100,0x0101,0,0);put(0x05c00000+cases[i].field*2,cases[i].value,1);
        put(0x05d00004,1,1);op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
        CHECK(r.fault_kind==cases[i].fault && !r.fault_pc_valid);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_words==16 && !w.source_reads && !w.edsr);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    for(unsigned end=0;end<2;++end) {
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
        gp=0;sprite(0,0x100,0x0101,0,0);put(0x05c00800,0x801f,1);
        put(0x05c00020,0x8000,1);if(end) put(0x05c00022,1,1);else put(0x05c00802,1,1);
        put(0x05d00004,1,1);op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
        CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND && raw(m,0,0x801f));
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && !w.edsr && !w.front_surface && w.drawing_writes==1 &&
            w.command_words==(end?32:16) && w.source_reads==(end?8:2));
        uint8_t *pixels=malloc(FRAME_BYTES);vs_video_frame_info info,before;
        CHECK(pixels);memset(pixels,0xa5,FRAME_BYTES);memset(&info,0x5a,sizeof info);before=info;
        CHECK(vs_instance_copy_video_frame(m,pixels,FRAME_BYTES,&info)==VS_NOT_READY && memcmp(&info,&before,sizeof info)==0);
        for(size_t b=0;b<FRAME_BYTES;++b) CHECK(pixels[b]==0xa5);
        free(pixels);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    return 1;
}

static int transitions(void)
{
    for(unsigned mode=0;mode<12;++mode) {
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
        gp=0;put(0x05c00000,0x8000,1);erase_config(mode==8?0x0200:0x80ff);
        if(mode==3) {put(0x05c00100,0x80ff,1);get(0x05c00100,0x05d0000a,1);}
        if(mode>=2) {put(0x05d00004,1,1);if(mode!=2) delay(16);}
        if(mode==0 || mode==3) put(0x05d00002,2,1);
        else if(mode==1 || mode==4) put(0x05d00002,3,1);
        else if(mode==2 || mode==5) put(0x05d00004,1,1);
        else if(mode==6) {put(0x05d00002,2,1);put(0x05d00002,2,1);}
        else if(mode==7) {put(0x05d00002,2,1);put(0x05d00002,3,1);}
        else if(mode==8) {put(0x05d00002,2,1);delay(8);put(0x05d00002,3,1);put(0x05d00002,3,1);}
        else if(mode==9) {put(0x05d00008,0x0400,1);put(0x05d0000a,0x0200,1);put(0x05d00002,2,1);}
        else if(mode==10) {put(0x05d00002,2,1);put(0x05d00004,0,1);}
        else {put(0x05d00002,2,1);put(0x05d00006,0x801f,1);}
        op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
        if(mode==3) { /* END-only followed by legal full erase drains while asleep. */
            CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.job==VS_GRAPHICS_JOB_ERASED &&
                w.erase_pixels==131072 && w.command_words==16 && w.source_reads==0 && w.transaction_units==131088);
        } else {
            CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT && r.fault_pc_valid &&
                r.fault_kind==(mode==9?VS_GUEST_FAULT_GRAPHICS_RANGE:VS_GUEST_FAULT_GRAPHICS_TRANSITION));
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK);
            if(mode!=8) CHECK(!w.front_surface);
            else CHECK(w.front_surface==1 && w.job==VS_GRAPHICS_JOB_COMPOSING && w.erase_pixels==8);
        }
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    /* A second completed transaction retains old CEF as BEF; idle does no work. */
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
    gp=0;put(0x05d00000,0xabcd0000,1);put(0x05d00004,0,1);put(0x05c00000,0x8000,1);erase_config(0x0200);
    put(0x05d00004,1,1);delay(16);put(0x05d00002,2,1);delay(8);put(0x05d00002,3,1);composition_wait();
    put(0x05d00004,1,1);op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.edsr==3 && w.command_words==16 &&
        w.transaction_units==16 && !w.erase_pixels && w.total_device_units==71720 && w.front_surface==1);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* Guest loops initialize large sources; no host writes to private device state. */
static void fill_source(uint32_t address,uint32_t value,uint32_t longs)
{
    imm(1,address);imm(0,value);imm(2,longs);imm(3,0);
    op(0x2102);op(0x7104);op(0x72ff);op(0x3230);op(0x8bfa);
}
static int reachable_limits(void)
{
    for(unsigned end=0;end<2;++end) {
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
        gp=0;for(unsigned record=0;record<256-(end?1U:0U);++record) sprite(record,0x400,0x0101,0,0);
        if(end) put(0x05c01fe0,0x8000,1);
        put(0x05d00004,1,1);op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
        CHECK(r.stop_reason==(end?VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT:VS_ADVANCE_STOP_GUEST_FAULT));
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==256 && w.command_words==4096 &&
            w.source_reads==(end?2040:2048) && !w.drawing_writes && w.edsr==(end?2:0));
        if(!end) CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LIMIT && r.fault_address==0x05c02000 && !r.fault_pc_valid);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    for(unsigned opaque=0;opaque<2;++opaque) for(unsigned overflow=0;overflow<2;++overflow) {
        vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
        gp=0;sprite(0,0x400,0x3f82,0,0);sprite(1,0x4400,0x3f82,8,126);sprite(2,0x8400,0x0401,0,0);
        if(overflow) {sprite(3,0x8400,0x0101,0,0);put(0x05c00080,0x8000,1);}
        else put(0x05c00060,0x8000,1);
        if(opaque) {fill_source(0x05c02000,0x801f801f,32760);fill_source(0x05c22000,0x83e083e0,32760);
            fill_source(0x05c42000,0x80008000,16);}
        put(0x05d00004,1,1);op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.source_reads==131072 &&
            w.drawing_writes==(opaque?131072:0) && w.command_words==64 && w.command_records==4 &&
            w.transaction_units==w.command_words+w.source_reads+w.drawing_writes+w.erase_pixels+w.composition_pixels &&
            w.transaction_units<=468992 && !w.composition_pixels && w.drawing_writes<=w.source_reads);
        CHECK(r.stop_reason==(overflow?VS_ADVANCE_STOP_GUEST_FAULT:VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT));
        if(overflow) CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LIMIT && r.fault_address==0x05c42000 && !w.edsr && !r.fault_pc_valid);
        else CHECK(w.edsr==2);
        CHECK(raw(m,0,opaque?0x8000:0) && raw(m,126*1024+16,opaque?0x83e0:0));
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    /* Last valid full source and fitting right/bottom rectangle are admitted. */
    vs_instance *m=NULL;vs_advance_result r;
    gp=0;sprite(0,0xfffe,0x0101,504,255);put(0x05c7fff0,0x801f,1);put(0x05c00020,0x8000,1);
    put(0x05d00004,1,1);op(0x001b);CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT && raw(m,255*1024+1008,0x801f));
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

static int isolated_instances_and_initialization(void)
{
    vs_instance *a=NULL,*b=NULL;vs_advance_result r;vs_graphics_work_info w;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&b)==VS_OK);
    CHECK(vs_instance_graphics_work_get(b,&w)==VS_OK && w.drawing_surface==1 && !w.front_surface &&
        !w.total_device_units && !w.edsr && w.job==VS_GRAPHICS_JOB_IDLE);
    gp=0;sprite(0,0x100,0x0101,0,0);put(0x05c00800,0x801f,1);put(0x05c00020,0x8000,1);
    put(0x05d00004,1,1);op(0x001b);CHECK(launch(&a) && drain(a,4096,&r));
    CHECK(raw(a,0,0x801f) && raw(b,0,0));
    uint8_t zero[16];memset(zero,0xa5,16);CHECK(vs_instance_read_memory(b,0x05c00000,zero,16)==VS_OK);
    for(unsigned i=0;i<16;++i) CHECK(!zero[i]);
    CHECK(vs_instance_reset(a)==VS_OK && raw(a,0,0));
    gp=0;put(0x05c00000,0x8000,1);get(0x05d00010,DEST,1);erase_config(0x0200);
    put(0x05d00004,1,1);delay(16);put(0x05d00002,2,1);delay(8);put(0x05d00002,3,1);op(0x001b);
    CHECK(vs_instance_load_direct(a,guest,gp,BASE,BASE)==VS_OK && drain(a,4096,&r));
    CHECK(raw(a,0,0x83e0));
    /* New drawing side was reset, and its later presentation still cannot publish a frame. */
    uint8_t status[2];CHECK(vs_instance_read_memory(a,DEST,status,2)==VS_OK && !status[0] && !status[1]);
    CHECK(vs_instance_destroy(&a)==VS_OK && vs_instance_destroy(&b)==VS_OK);return 1;
}

int main(void)
{
    if(!composed_partitions() || !composition_latch_live() || !composition_retention() || !composition_cancellation()) return 1;
    puts("assertion=composition_cases\nassertion=retention\nassertion=reset_reload_publication");
    const char *names[]={"profile 4 literal guest marker","exact graphics discovery","bounded calls and atomic outputs","canonical VDP2 and SMPC guest paths","guest drawing erase and ownership tracer","literal row ends overlap and partitions","live command and source sampling","reset reload and CPU fault cancellation","guest and public bus edges","latched malformed commands and truthful sticky faults","explicit transition refusal and CEF BEF","reachable category limits and full extent","isolated canonical instances and initialization"};
    int (*const tests[])(void)={literal_marker,metadata,bounds_and_outputs,bus_baseline,drawing_tracer,drawing_partitions,live_sampling,cancellation_and_cpu_fault,bus_edges,malformed_commands,transitions,reachable_limits,isolated_instances_and_initialization};
    int passed=1;
    printf("TAP version 13\n1..%zu\n",sizeof tests/sizeof tests[0]);
    for(size_t i=0;i<sizeof tests/sizeof tests[0];++i) {int ok=tests[i](); printf("%s %zu - %s\n",ok?"ok":"not ok",i+1,names[i]);passed &= ok;}
    if (passed) puts("graphics_profile_contract: PASS");
    return passed ? 0 : 1;
}
