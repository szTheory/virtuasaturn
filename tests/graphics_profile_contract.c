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
    CHECK(info.stage==0 && info.stage==VS_GRAPHICS_STAGE_BASELINE);
    CHECK(info.time_policy==0 && info.time_policy==VS_GRAPHICS_TIME_SYNTHETIC);
    CHECK(info.order_policy==0 && info.order_policy==VS_GRAPHICS_ORDER_INPUT_SMPC_CPU_DEVICE);
    CHECK(info.memory_policy==0 && info.memory_policy==VS_GRAPHICS_MEMORY_LIVE_AFTER_CPU);
    CHECK(info.register_policy==0 && info.register_policy==VS_GRAPHICS_REGISTERS_ALIGNED_WORD_ONLY);
    CHECK(!info.drawing_implemented && !info.composition_implemented && !info.audio_available &&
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
          !video.available && video.format==VS_VIDEO_FORMAT_NONE && !video.width && !video.height);
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&audio)==VS_OK &&
          !audio.available && audio.format==VS_AUDIO_FORMAT_NONE && !audio.channels &&
          !audio.cadence_numerator && !audio.cadence_denominator);
    memset(&info,0xa5,sizeof info); memcpy(&before,&info,sizeof info);
    for (int id=1;id<=5;++id) if (id!=4) {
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
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT &&
          result.fault_kind==VS_GUEST_FAULT_DATA_RANGE && result.fault_address==0x05c00000);
    CHECK(vs_instance_destroy(&m)==VS_OK); return 1;
}

int main(void)
{
    const char *names[]={"profile 4 literal guest marker","exact graphics discovery","bounded calls and atomic outputs","canonical VDP2 and SMPC guest paths"};
    int (*const tests[])(void)={literal_marker,metadata,bounds_and_outputs,bus_baseline};
    int passed=1;
    puts("TAP version 13\n1..4");
    for(size_t i=0;i<4;++i) {int ok=tests[i](); printf("%s %zu - %s\n",ok?"ok":"not ok",i+1,names[i]);passed &= ok;}
    if (passed) puts("graphics_profile_contract: PASS");
    return passed ? 0 : 1;
}
