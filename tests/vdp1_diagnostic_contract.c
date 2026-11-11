/* Public consumer: independent literals; no private state or renderer imports. */
#include "virtuasaturn/core.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BASE UINT32_C(0x06004000)
#define RESULT UINT32_C(0x06020200)
#define FRAME_BYTES (320U * 224U * 2U)
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "diagnostic:%d: %s\n", __LINE__, #c); return 0; } } while (0)

static int wrong_marker;
static int marker_mismatch;
static uint8_t fixture[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t fixture_size;
static int drawing_mode, wrong_pixel, pixel_mismatch;
static int wrong_overlap_source, wrong_overlap_position, overlap_mismatch;
static int wrong_composed, composed_mismatch;
static int missing_completion, completion_mismatch;
static int no_frame(vs_instance *machine);

static unsigned word(const uint8_t *bytes)
{
    return (unsigned)bytes[0]<<8 | bytes[1];
}

static int observe_overlap(vs_instance *m, const uint8_t *surface)
{
    uint8_t commands[64], first[4], second[4];
    /* Read the guest-copied second/third commands and their live sources.
     * These independent literals are the oracle; JSON only records provenance. */
    const uint8_t first_command[]={0,0,0,0,0,0x28,0,0,0,0x48,1,1,0,3,0,3};
    const uint8_t second_command[]={0,0,0,0,0,0x28,0,0,0,0x44,1,1,0,3,0,3};
    CHECK(vs_instance_read_memory(m,0x05c00020,commands,sizeof commands)==VS_OK);
    if(memcmp(commands,first_command,sizeof first_command) ||
       memcmp(commands+32,second_command,sizeof second_command)) {
        overlap_mismatch=1; fputs("overlap_provenance_mismatch\n",stderr); return 0;
    }
    const unsigned first_address=0x05c00000U+8U*word(commands+8);
    const unsigned second_address=0x05c00000U+8U*word(commands+40);
    CHECK(vs_instance_read_memory(m,first_address,first,sizeof first)==VS_OK);
    CHECK(vs_instance_read_memory(m,second_address,second,sizeof second)==VS_OK);
    CHECK(word(first)==0x801f && word(first+2)==0x801f &&
          word(second)==0x83e0 && !word(second+2));
    CHECK(word(surface)==0x83e0 && word(surface+2)==0x801f);
    printf("overlap_observation sources=%08x,%08x position=%u,%u first=%04x,%04x "
           "second=%04x,%04x surface=%04x,%04x\n",
        first_address,second_address,word(commands+12),word(commands+14),
        word(first),word(first+2),word(second),word(second+2),word(surface),word(surface+2));
    return 1;
}

static int lifecycle_observations(void)
{
    /* MOV.L PTMR; MOV #0; MOV.W; SLEEP; literal PTMR address. */
    const uint8_t idle[]={0xd1,1,0xe0,0,0x21,1,0,0x1b,5,0xd0,0,4};
    vs_instance *m=NULL; vs_advance_result r; vs_graphics_work_info w;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&m)==VS_OK);
    CHECK(vs_instance_load_direct(m,idle,sizeof idle,BASE,BASE)==VS_OK);
    CHECK(vs_instance_advance(m,4096,&r)==VS_OK && !r.fault_kind);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && !w.total_device_units && !w.edsr);
    CHECK(no_frame(m));
    for(unsigned end=0;end<2;++end) {
        uint8_t copy[VS_DIRECT_LOAD_IMAGE_CAPACITY]; memcpy(copy,fixture,fixture_size);
        if(end) {memset(copy+0x160,0,32); copy[0x160]=0x80;}
        CHECK(vs_instance_load_direct(m,copy,fixture_size,BASE,0x06004230)==VS_OK);
        unsigned calls;
        for(calls=0;calls<10000;++calls) {
            CHECK(vs_instance_advance(m,1,&r)==VS_OK && !r.fault_kind);
            CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK);
            if(w.command_words==(end?16U:1U)) break;
        }
        CHECK(calls<10000 && !w.front_surface && w.drawing_surface==1 && !w.erase_pixels);
        CHECK(w.edsr==(end?2U:0U) && w.job==(end?VS_GRAPHICS_JOB_DRAWN:VS_GRAPHICS_JOB_FETCH));
        CHECK(no_frame(m));
    }
    /* Public variant: replace terminal SLEEP with BRA to an appended literal
     * PTMR start. Observe the very first fetch before END can set CEF again. */
    uint8_t restart[VS_DIRECT_LOAD_IMAGE_CAPACITY]; memcpy(restart,fixture,fixture_size);
    CHECK(fixture_size==0xda0);
    restart[0xd86]=0xa0; restart[0xd87]=0x0b;
    const uint8_t start[]={0xd2,3,0xe3,0,0x72,0xff,0x32,0x30,0x8b,0xfc,0xa0,3,0,9,0,9,0,0,0x5d,0xc0,0xd1,1,0xe0,1,0x21,1,0,0x1b,5,0xd0,0,4};
    memcpy(restart+fixture_size,start,sizeof start);
    CHECK(vs_instance_load_direct(m,restart,fixture_size+sizeof start,BASE,0x06004230)==VS_OK);
    unsigned calls;
    for(calls=0;calls<320000;++calls) {
        CHECK(vs_instance_advance(m,1,&r)==VS_OK && !r.fault_kind);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK);
        if(w.edsr==1) break;
    }
    CHECK(calls<320000 && w.job==VS_GRAPHICS_JOB_FETCH && w.command_words==1 &&
        w.front_surface==1 && !w.drawing_surface && !w.erase_pixels && !w.source_reads);
    uint8_t frame[FRAME_BYTES];vs_video_frame_info info;
    CHECK(vs_instance_copy_video_frame(m,frame,sizeof frame,&info)==VS_OK && info.frame_id==1);
    CHECK(vs_instance_destroy(&m)==VS_OK);
    puts("assertion=idle_incomplete_END\nassertion=start_latches"); return 1;
}

static int drawing_partition(const uint64_t *chunks, size_t count)
{
    const uint16_t expected[] = {0x801f,0,0,0,0,0x83e0,0x801f,0x8000,2,0,2};
    uint8_t report[22], guarded[18];
    vs_instance *m=NULL; vs_advance_result r; vs_graphics_work_info w;
    uint64_t cpu=0, units=0, ticks=0, calls=0;
    int observed=0;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&m)==VS_OK);
    CHECK(vs_instance_load_direct(m,fixture,fixture_size,BASE,UINT32_C(0x06004230))==VS_OK);
    do {
        const uint64_t chunk=chunks[calls%count];
        CHECK(vs_instance_advance(m,chunk,&r)==VS_OK && !r.fault_kind);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK);
        cpu+=r.consumed_instructions; units+=w.last_device_units; ticks+=r.consumed_ticks;
        CHECK(w.total_cpu_attempts==cpu && w.total_device_units==units &&
            w.last_device_units<=chunk && r.total_ticks==ticks && r.total_instructions==cpu);
        CHECK(w.command_words>=16*w.command_records && w.drawing_writes<=w.source_reads &&
            w.erase_pixels<=131072 && w.composition_pixels<=71680 &&
            w.transaction_units==w.command_words+w.source_reads+w.drawing_writes+w.erase_pixels+w.composition_pixels);
        if(w.edsr==2 && w.drawing_surface==1) {
            memset(guarded,0xa5,sizeof guarded);
            CHECK(vs_instance_read_memory(m,0x05c80c06,guarded+1,16)==VS_OK &&
                guarded[0]==0xa5 && guarded[17]==0xa5);
            if(!observed && !wrong_pixel && !observe_overlap(m,guarded+1)) {
                vs_instance_destroy(&m); return 0;
            }
            uint16_t literal=0x83e0;
            if(wrong_pixel) literal^=1U;
            if(((uint16_t)guarded[1]<<8|guarded[2])!=literal) {
                pixel_mismatch=1; fputs("literal_pixel_mismatch\n",stderr);
                vs_instance_destroy(&m); return 0;
            }
            const uint8_t row[]={0x83,0xe0,0x80,0x1f,0x80,0,0x80,0x1f,
                0x83,0xe0,0,0,0x80,0,0,0};
            CHECK(memcmp(guarded+1,row,sizeof row)==0);
            observed=1;
        }
        CHECK(++calls<=320000 && ticks<=320000 && cpu<=210000);
        vs_advance_result zero;
        CHECK(vs_instance_advance(m,0,&zero)==VS_OK && !zero.consumed_ticks);
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && !w.last_device_units && !w.last_cpu_attempts);
    } while(r.stop_reason!=VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    if(w.job!=VS_GRAPHICS_JOB_CHANGED || w.composition_pixels!=71680) {
        completion_mismatch=1;fputs("composition_completion_missing\n",stderr);vs_instance_destroy(&m);return 0;
    }
    CHECK(observed && w.job==VS_GRAPHICS_JOB_CHANGED && w.front_surface==1 && !w.drawing_surface &&
        w.edsr==2 && w.command_records==4 && w.command_words==64 && w.source_reads==20 &&
        w.drawing_writes==8 && w.erase_pixels==131072 && w.composition_pixels==71680 && units==202844);
    CHECK(vs_instance_read_memory(m,0x06020300,report,sizeof report)==VS_OK);
    for(size_t i=0;i<sizeof expected/sizeof expected[0];++i)
        CHECK(((uint16_t)report[i*2]<<8|report[i*2+1])==expected[i]);
    CHECK(vs_instance_read_memory(m,0x05c80c06,guarded,16)==VS_OK);
    for(size_t i=0;i<16;++i) CHECK(!guarded[i]);
    uint8_t frame[FRAME_BYTES+2];vs_video_frame_info info;
    memset(frame,0xa5,sizeof frame);
    CHECK(vs_instance_copy_video_frame(m,frame+1,FRAME_BYTES,&info)==VS_OK && info.frame_id==1 &&
        frame[0]==0xa5 && frame[FRAME_BYTES+1]==0xa5);
    const unsigned end_row[]={0x1f,0x4210,0x4210,0x4210,0x4210};
    const unsigned overlap_row[]={0x3e0,0x1f,0,0x1f,0x3e0,0x4210,0,0x4210};
    if(word(frame+1+(2*320+4)*2)!=0x4210) {
        composed_mismatch=1;fputs("composed_pixel_mismatch\n",stderr);vs_instance_destroy(&m);return 0;
    }
    for(unsigned i=0;i<5;++i) CHECK(word(frame+1+(2*320+3+i)*2)==end_row[i]);
    for(unsigned i=0;i<8;++i) CHECK(word(frame+1+(3*320+3+i)*2)==overlap_row[i]);
    CHECK(word(frame+1+319*2)==0 && word(frame+1+320*2)==0);
    printf("drawing_observation cpu=%llu ticks=%llu units=%llu\n",
        (unsigned long long)cpu,(unsigned long long)ticks,(unsigned long long)units);
    CHECK(vs_instance_destroy(&m)==VS_OK); return 1;
}

static int drawing(void)
{
    const uint64_t one[]={1},eight[]={8},max[]={4096},irregular[]={3,1,17,2,31};
    return drawing_partition(one,1) && drawing_partition(eight,1) &&
        drawing_partition(max,1) && drawing_partition(irregular,5);
}

static int no_frame(vs_instance *machine)
{
    uint8_t pixels[FRAME_BYTES];
    vs_video_frame_info info, before;
    memset(pixels, 0xa5, sizeof pixels);
    memset(&info, 0x5a, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_instance_copy_video_frame(machine, pixels, sizeof pixels, &info) == VS_NOT_READY);
    CHECK(memcmp(&info, &before, sizeof info) == 0);
    for (size_t i = 0; i < sizeof pixels; ++i) CHECK(pixels[i] == 0xa5);
    return 1;
}

static int partition(const uint64_t *chunks, size_t count)
{
    /* Independent bytes: markers, OREG0..3, SR/SF, VRAM, TVMD, zero padding. */
    uint8_t expected[] = {0x56,0x53,0x44,0x31,0x42,0x41,0x53,0x45,
                         0xf1,0x02,0xff,0xff,0xcc,0x00,0x00,0x1f,0,0,0,0};
    uint8_t actual[sizeof expected], copied[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    vs_instance *machine = NULL;
    vs_advance_result result;
    vs_graphics_work_info work;
    uint64_t calls = 0, attempted = 0, ticks = 0;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &machine) == VS_OK);
    memcpy(copied, fixture, fixture_size);
    CHECK(vs_instance_load_direct(machine, copied, fixture_size, BASE, BASE) == VS_OK);
    memset(copied, 0xff, fixture_size); /* Prove caller mutation cannot change loaded code. */
    CHECK(vs_instance_read_memory(machine, BASE, copied, fixture_size) == VS_OK);
    CHECK(memcmp(copied, fixture, fixture_size) == 0);
    CHECK(vs_instance_advance(machine, 0, &result) == VS_OK && !result.consumed_ticks &&
          !result.consumed_instructions && !result.total_instructions && !result.total_ticks);
    do {
        const uint64_t request = chunks[calls % count];
        CHECK(vs_instance_advance(machine, request, &result) == VS_OK);
        CHECK(result.consumed_ticks <= request && result.consumed_instructions <= request);
        attempted += result.consumed_instructions;
        ticks += result.consumed_ticks;
        CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK);
        CHECK(work.last_cpu_attempts == result.consumed_instructions &&
              work.total_cpu_attempts == attempted && !work.last_device_units && !work.total_device_units);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE && result.total_ticks == ticks &&
              result.total_instructions == attempted);
        CHECK(++calls <= 4096 && attempted <= 4096);
    } while (result.stop_reason != VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    /* Source-reviewed: 5*3 clear + 2*3 markers + 5*3 SMPC issue + 6*4 report
     * copies + 2*(3 write + 4 read/copy) VDP2 + SLEEP = 75. */
    CHECK(attempted == 75 && ticks == 75);
    CHECK(vs_instance_read_memory(machine, RESULT, actual, sizeof actual) == VS_OK);
    if (wrong_marker) expected[3] ^= 1U;
    if (memcmp(actual, expected, 4) != 0) {
        marker_mismatch = 1;
        fputs("literal_marker_mismatch\n", stderr);
        vs_instance_destroy(&machine);
        return 0;
    }
    CHECK(memcmp(actual, expected, sizeof actual) == 0);
    CHECK(no_frame(machine));
    CHECK(vs_instance_advance(machine, 4096, &result) == VS_OK &&
          result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT &&
          !result.consumed_instructions && !result.consumed_ticks && result.total_instructions == 75);
    CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK &&
          !work.last_cpu_attempts && work.total_cpu_attempts == 75 && !work.total_device_units);
    CHECK(vs_instance_destroy(&machine) == VS_OK);
    return 1;
}

static int baseline(void)
{
    vs_profile_info profile;
    vs_graphics_profile_info graphics;
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &profile) == VS_OK &&
          strcmp(profile.name, "direct-load-vdp1-graphics") == 0);
    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &graphics) == VS_OK &&
          graphics.stage == VS_GRAPHICS_STAGE_COMPOSITION && graphics.drawing_implemented &&
          graphics.composition_implemented && graphics.ticks_per_call == 4096);
    const uint64_t one[] = {1}, eight[] = {8}, max[] = {4096}, irregular[] = {3,1,17,2,31};
    return partition(one, 1) && partition(eight, 1) && partition(max, 1) && partition(irregular, 5);
}

static int boundaries(void)
{
    vs_instance *machine = NULL;
    vs_advance_result result, result_before;
    vs_graphics_work_info work, work_before;
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY + 2], before[20], after[20];
    memset(image, 0, sizeof image);
    /* Independent maximum-sized looping guest: BRA self; NOP. */
    image[0] = 0xaf; image[1] = 0xfe; image[2] = 0; image[3] = 9;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &machine) == VS_OK);
    CHECK(vs_instance_advance(machine, 4096, &result) == VS_OK &&
          result.stop_reason == VS_ADVANCE_STOP_NO_IMAGE && !result.total_instructions);
    CHECK(vs_instance_load_direct(machine, image, 65536, BASE, BASE) == VS_OK);
    CHECK(vs_instance_advance(machine, 4096, &result) == VS_OK &&
          result.consumed_ticks == 4096 && result.consumed_instructions == 4096 &&
          result.total_ticks == 4096 && result.total_instructions == 4096);
    CHECK(vs_instance_graphics_work_get(machine, &work_before) == VS_OK);
    CHECK(vs_instance_read_memory(machine, BASE, before, sizeof before) == VS_OK);
    memset(&result, 0xa5, sizeof result); memcpy(&result_before, &result, sizeof result);
    CHECK(vs_instance_advance(machine, 4097, &result) == VS_LIMIT_EXCEEDED &&
          memcmp(&result, &result_before, sizeof result) == 0);
    CHECK(vs_instance_advance(machine, UINT64_MAX, &result) == VS_LIMIT_EXCEEDED &&
          memcmp(&result, &result_before, sizeof result) == 0);
    CHECK(vs_instance_load_direct(machine, image, 0, BASE, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, NULL, 2, BASE, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 1, BASE, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 3, BASE, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 65538, BASE, BASE) == VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_load_direct(machine, image, 4, BASE+1, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, BASE, BASE+1) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, BASE, BASE+4) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, 0x060efffe, 0x060efffe) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, 0x060ffffe, 0x060ffffe) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, 0x26004000, 0x26004000) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK &&
          memcmp(&work, &work_before, sizeof work) == 0);
    CHECK(vs_instance_read_memory(machine, BASE, after, sizeof after) == VS_OK &&
          memcmp(before, after, sizeof before) == 0);
    memset(after, 0xa5, sizeof after);
    CHECK(vs_instance_read_memory(machine, 0x060ffffe, after, 4) == VS_INVALID_ARGUMENT);
    for (size_t i=0; i<sizeof after; ++i) CHECK(after[i] == 0xa5);
    CHECK(vs_instance_advance(machine, 0, &result) == VS_OK && !result.consumed_ticks &&
          !result.consumed_instructions && result.total_instructions == 4096);
    CHECK(no_frame(machine));
    /* Smallest even image and last valid entry within the maximum image. */
    const uint8_t sleep[] = {0,0x1b};
    CHECK(vs_instance_load_direct(machine, sleep, 2, BASE, BASE) == VS_OK);
    CHECK(vs_instance_advance(machine, 4096, &result) == VS_OK && result.total_instructions == 1 &&
          result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    image[65534]=0; image[65535]=0x1b;
    CHECK(vs_instance_load_direct(machine, image, 65536, BASE, BASE+65534) == VS_OK);
    CHECK(vs_instance_advance(machine, 1, &result) == VS_OK && result.total_instructions == 1);
    CHECK(vs_instance_load_direct(machine, image, 65536, BASE, BASE+65536) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, fixture, fixture_size, BASE, BASE) == VS_OK);
    CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK &&
          !work.total_cpu_attempts && !work.total_device_units);
    CHECK(vs_instance_advance(machine, 8, &result) == VS_OK && result.total_instructions == 8);
    CHECK(vs_instance_reset(machine) == VS_OK);
    CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK &&
          !work.last_cpu_attempts && !work.total_cpu_attempts && !work.total_device_units);
    CHECK(vs_instance_advance(machine, 1, &result) == VS_OK &&
          result.stop_reason == VS_ADVANCE_STOP_NO_IMAGE && !result.total_instructions);
    CHECK(no_frame(machine));
    CHECK(vs_instance_destroy(&machine) == VS_OK);
    return 1;
}

int main(int argc, char **argv)
{
    const char *path = NULL;
    for (int i=1; i<argc; ++i) {
        if (strcmp(argv[i], "--fixture") == 0 && i+1<argc) path = argv[++i];
        else if (strcmp(argv[i], "--wrong-marker") == 0) wrong_marker = 1;
        else if (strcmp(argv[i], "--drawing") == 0) drawing_mode = 1;
        else if (strcmp(argv[i], "--wrong-pixel") == 0) wrong_pixel = 1;
        else if (strcmp(argv[i], "--wrong-overlap-source") == 0) wrong_overlap_source = 1;
        else if (strcmp(argv[i], "--wrong-overlap-position") == 0) wrong_overlap_position = 1;
        else if (strcmp(argv[i], "--wrong-composed") == 0) wrong_composed = 1;
        else if (strcmp(argv[i], "--missing-completion") == 0) missing_completion = 1;
        else { fputs("invalid_arguments\n", stderr); return 2; }
    }
    if (!path) { fputs("fixture_required\n", stderr); return 2; }
    FILE *stream = fopen(path, "rb");
    if (!stream) { fputs("fixture_open_failed\n", stderr); return 2; }
    fixture_size = fread(fixture, 1, sizeof fixture, stream);
    const int extra = fgetc(stream), error = ferror(stream);
    fclose(stream);
    if (error || extra != EOF || !fixture_size || (fixture_size & 1U)) {
        fputs("fixture_read_failed\n", stderr); return 2;
    }
    if(drawing_mode) {
        /* Mutate actual guest command literals, never the expected pixel oracle. */
        if(wrong_overlap_source) fixture[0x189]=0x40;
        if(wrong_overlap_position) fixture[0x18d]=4;
        if(missing_completion) {
            if(word(fixture+0xd44)!=0x2101) return 2;
            fixture[0xd44]=0;fixture[0xd45]=9; /* Omit actual FBCR change. */
        }
        if(wrong_composed) {
            /* Corrupt an actual guest background literal, keeping the
             * independently authored composed-pixel oracle unchanged. */
            for(size_t i=0;i+4<=fixture_size;i+=4)
                if(!memcmp(fixture+i,"\x00\x00\x42\x10",4)) {fixture[i+3]^=1;}
        }
        const int ok=drawing();
        if(composed_mismatch) return 45;
        if(completion_mismatch) return 46;
        if(pixel_mismatch) return 43;
        if(overlap_mismatch) return 44;
        if(!ok) return 1;
        if(!lifecycle_observations()) return 1;
        puts("VDP1 diagnostic drawing passed\nassertion=surface_literals\nassertion=second_source_overlap\nassertion=guest_reports\nassertion=erase_change\nassertion=work_partitions\nassertion=composed_literals\ndrawing_assertions=active_phase_12\ncomposition_assertions=active_phase_13");
        return 0;
    }
    if(wrong_pixel) return 2;
    puts("TAP version 13\n1..2");
    const int first = baseline();
    printf("%s 1 - diagnostic baseline independent marker\n", first ? "ok" : "not ok");
    if (marker_mismatch) return 42;
    const int second = boundaries();
    printf("%s 2 - copied admission and bounded refusal preservation\n", second ? "ok" : "not ok");
    if (!(first && second)) return 1;
    puts("VDP1 diagnostic baseline passed\ndrawing_assertions=not_executed_baseline\ncomposition_assertions=not_executed_baseline");
    return 0;
}
