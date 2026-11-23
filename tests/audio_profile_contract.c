/* Public-API contract for profile 5 (direct-load SCSP audio stream seam).
 * Links only the public library; every observation goes through core.h.
 * Flags: --wrong-cadence and --wrong-total run only check_partitions against a
 * deliberately wrong expectation (negative controls; they must fail). */
#include "virtuasaturn/core.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"audio_profile_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)
#define AUDIO VS_PROFILE_DIRECT_LOAD_AUDIO
#define PARTITION_TICKS UINT64_C(32768)
/* Drain when the partition's tick count crosses a multiple of 8192 (16 frames at 512). */
#define DRAIN_INTERVAL_TICKS UINT64_C(8192)
#define IMAGE_BYTES ((size_t)4096)

enum { MODE_NORMAL, MODE_WRONG_CADENCE, MODE_WRONG_TOTAL };
static int mode=MODE_NORMAL;
static uint8_t *image_buffer;
static int16_t drain_samples[2*256];
static const uint8_t bra_self[]={0xaf,0xfe,0x00,0x09}; /* BRA self; NOP */
static const char *const profile5_machine="Sega Saturn target; master SH-2 instruction subset; main-side "
    "SCSP PCM seam with the 68000 held in reset (documented-capability-only); hardware unqualified";

static int same_text(const char *a, const char *b) { return a && b && strcmp(a,b)==0; }

static int load(vs_instance *m, const uint8_t *image, size_t size)
{
    return vs_instance_load_direct(m,image,size,BASE,BASE)==VS_OK;
}

/* NOP run followed by one terminal opcode (0xffff faults, 0x001b is SLEEP). */
static size_t nop_run(size_t nops, uint16_t last)
{
    for (size_t i=0;i<nops;++i) { image_buffer[2*i]=0x00; image_buffer[2*i+1]=0x09; }
    image_buffer[2*nops]=(uint8_t)(last>>8);
    image_buffer[2*nops+1]=(uint8_t)(last&0xffU);
    return 2*nops+2;
}

/* Drains with capacity 256; drained samples must be idle zeros and the rest untouched. */
static int drain(vs_instance *m, vs_audio_read_info *out)
{
    int16_t sentinel;
    memset(drain_samples,0x5a,sizeof drain_samples);
    memcpy(&sentinel,drain_samples,sizeof sentinel);
    CHECK(vs_instance_audio_read(m,drain_samples,256,out)==VS_OK && out->frames<=256);
    for (uint64_t i=0;i<out->frames*2;++i) CHECK(drain_samples[i]==0);
    for (uint64_t i=out->frames*2;i<2*256;++i) CHECK(drain_samples[i]==sentinel);
    return 1;
}

static uint64_t expected_frames(uint64_t ticks)
{
    if (mode==MODE_WRONG_CADENCE) return ticks/513;
    if (mode==MODE_WRONG_TOTAL) return ticks/512+1;
    return ticks/512;
}

/* One end-to-end slice: profile 5 is discoverable, one 4096-tick advance of a
 * BRA-self guest produces 8 idle frames and the drain returns them once. */
static int check_tracer_stream(void)
{
    vs_profile_info profile;
    vs_audio_capability_info cap;
    vs_audio_profile_info info, sentinel;
    vs_audio_read_info read;
    vs_advance_result result;
    int16_t samples[256*2], before[256*2];
    vs_instance *m=NULL;

    CHECK(vs_profile_get(AUDIO,&profile)==VS_OK && same_text(profile.name,"direct-load-scsp-audio"));
    CHECK(vs_audio_capability(AUDIO,&cap)==VS_OK && cap.available==1 && cap.format==VS_AUDIO_FORMAT_S16 &&
          cap.channels==2 && cap.cadence_numerator==512 && cap.cadence_denominator==1);
    CHECK(vs_audio_profile_get(AUDIO,&info)==VS_OK && info.format==VS_AUDIO_FORMAT_S16 && info.channels==2 &&
          info.time_policy==VS_AUDIO_TIME_SYNTHETIC && info.unavailable_features==UINT32_C(0x3fff) &&
          info.ticks_per_frame==512 && info.fifo_capacity_frames==256 && info.read_frames_per_call==256 &&
          info.frames_per_advance==8);
    memset(&info,0xa5,sizeof info); memcpy(&sentinel,&info,sizeof info);
    CHECK(vs_audio_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&info)==VS_UNSUPPORTED &&
          memcmp(&info,&sentinel,sizeof info)==0);

    CHECK(vs_instance_create(AUDIO,&m)==VS_OK);
    CHECK(load(m,bra_self,sizeof bra_self));
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.consumed_ticks==4096 &&
          result.stop_reason==VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
    memset(samples,0x5a,sizeof samples);
    CHECK(vs_instance_audio_read(m,samples,256,&read)==VS_OK && read.frames==8 && read.first_frame_id==0);
    for (unsigned i=0;i<16;++i) CHECK(samples[i]==0);
    memset(before,0x5a,sizeof before);
    CHECK(memcmp(samples+16,before+16,sizeof samples-16*sizeof samples[0])==0);
    memset(samples,0x5a,sizeof samples);
    CHECK(vs_instance_audio_read(m,samples,256,&read)==VS_OK && read.frames==0 && read.first_frame_id==8 &&
          memcmp(samples,before,sizeof samples)==0);
    CHECK(vs_instance_destroy(&m)==VS_OK);
    return 1;
}

static int check_profile5_identity(void)
{
    vs_profile_info p5, p4;
    vs_audio_capability_info cap;
    vs_audio_profile_info info;

    CHECK(VS_PROFILE_DIRECT_LOAD_GRAPHICS==4 && VS_PROFILE_DIRECT_LOAD_AUDIO==5);
    CHECK(VS_AUDIO_FORMAT_NONE==0 && VS_AUDIO_FORMAT_S16==1 && VS_AUDIO_TIME_SYNTHETIC==0);
    CHECK(VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK==0x0001 && VS_AUDIO_UNAVAILABLE_SOUND_CPU==0x0002 &&
          VS_AUDIO_UNAVAILABLE_DSP==0x0004 && VS_AUDIO_UNAVAILABLE_FM==0x0008 &&
          VS_AUDIO_UNAVAILABLE_LFO==0x0010 && VS_AUDIO_UNAVAILABLE_NOISE==0x0020 &&
          VS_AUDIO_UNAVAILABLE_DMA==0x0040 && VS_AUDIO_UNAVAILABLE_TIMERS==0x0080 &&
          VS_AUDIO_UNAVAILABLE_INTERRUPTS==0x0100 && VS_AUDIO_UNAVAILABLE_EXACT_ENVELOPE==0x0200 &&
          VS_AUDIO_UNAVAILABLE_INTERPOLATION==0x0400 && VS_AUDIO_UNAVAILABLE_DAC_18BIT==0x0800 &&
          VS_AUDIO_UNAVAILABLE_HARDWARE_TIMING==0x1000 && VS_AUDIO_UNAVAILABLE_ALTERNATE_LOOP==0x2000);
    CHECK((VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK|VS_AUDIO_UNAVAILABLE_SOUND_CPU|VS_AUDIO_UNAVAILABLE_DSP|
           VS_AUDIO_UNAVAILABLE_FM|VS_AUDIO_UNAVAILABLE_LFO|VS_AUDIO_UNAVAILABLE_NOISE|VS_AUDIO_UNAVAILABLE_DMA|
           VS_AUDIO_UNAVAILABLE_TIMERS|VS_AUDIO_UNAVAILABLE_INTERRUPTS|VS_AUDIO_UNAVAILABLE_EXACT_ENVELOPE|
           VS_AUDIO_UNAVAILABLE_INTERPOLATION|VS_AUDIO_UNAVAILABLE_DAC_18BIT|
           VS_AUDIO_UNAVAILABLE_HARDWARE_TIMING|VS_AUDIO_UNAVAILABLE_ALTERNATE_LOOP)==0x3fff);
    CHECK(VS_AUDIO_TICKS_PER_FRAME==512 && VS_AUDIO_FIFO_FRAMES==256 && VS_AUDIO_READ_FRAMES_PER_CALL==256 &&
          VS_AUDIO_FRAMES_PER_ADVANCE==8 && VS_AUDIO_CHANNELS==2 && VS_AUDIO_BYTES_PER_FRAME==4);

    memset(&info,0xa5,sizeof info);
    CHECK(vs_audio_profile_get(AUDIO,&info)==VS_OK);
    CHECK(info.format==VS_AUDIO_FORMAT_S16 && info.channels==2 && info.time_policy==VS_AUDIO_TIME_SYNTHETIC &&
          info.unavailable_features==0x3fff && info.ticks_per_frame==512 && info.fifo_capacity_frames==256 &&
          info.read_frames_per_call==256 && info.frames_per_advance==8);
    memset(&cap,0xa5,sizeof cap);
    CHECK(vs_audio_capability(AUDIO,&cap)==VS_OK && cap.available==1 && cap.format==VS_AUDIO_FORMAT_S16 &&
          cap.channels==2 && cap.cadence_numerator==512 && cap.cadence_denominator==1);

    CHECK(vs_profile_get(AUDIO,&p5)==VS_OK && vs_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&p4)==VS_OK);
    CHECK(same_text(p5.name,"direct-load-scsp-audio") && same_text(p5.machine,profile5_machine));
    CHECK(same_text(p5.revision,p4.revision) && same_text(p5.area,p4.area) &&
          same_text(p5.video_timing,p4.video_timing) && same_text(p5.boot_route,p4.boot_route) &&
          same_text(p5.media,p4.media) && same_text(p5.peripherals,p4.peripherals));
    CHECK(!p5.retail_ipl_available && !p5.firmware_boot_available && !p5.disc_boot_available);

    /* The required output pointer precedes the profile check in every getter. */
    CHECK(vs_audio_profile_get(AUDIO,NULL)==VS_INVALID_ARGUMENT &&
          vs_audio_profile_get((vs_profile_id)99,NULL)==VS_INVALID_ARGUMENT);
    CHECK(vs_audio_capability(AUDIO,NULL)==VS_INVALID_ARGUMENT &&
          vs_audio_capability((vs_profile_id)99,NULL)==VS_INVALID_ARGUMENT);
    CHECK(vs_profile_get(AUDIO,NULL)==VS_INVALID_ARGUMENT && vs_profile_get((vs_profile_id)99,NULL)==VS_INVALID_ARGUMENT);
    return 1;
}

static int check_preserved_profiles(void)
{
    static const char *const names[]={"direct-diagnostic","shared-machine-diagnostic",
        "direct-load-sh2-tracer","direct-load-vdp1-graphics"};
    static const char *const machines[]={
        "Sega Saturn target; bounded SH-2 diagnostic subset only; hardware unqualified",
        "Sega Saturn target; bounded dual SH-2 and SCU diagnostic subset; hardware unqualified",
        "Sega Saturn target; master SH-2 instruction subset; hardware unqualified",
        "Sega Saturn target; master SH-2 instruction subset; hardware unqualified"};
    vs_profile_info p3, info, profile_sentinel;
    vs_audio_capability_info cap, cap_sentinel;
    vs_audio_profile_info audio, audio_sentinel;
    vs_audio_read_info read, read_sentinel;
    vs_advance_result result;
    int16_t dst[16], dst_sentinel[16];
    vs_instance *m=NULL;

    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD,&p3)==VS_OK);
    for (int id=1;id<=4;++id) {
        CHECK(vs_profile_get((vs_profile_id)id,&info)==VS_OK);
        CHECK(same_text(info.name,names[id-1]) && same_text(info.machine,machines[id-1]));
        CHECK(!info.retail_ipl_available && !info.firmware_boot_available && !info.disc_boot_available);
        if (id==4)
            CHECK(same_text(info.revision,p3.revision) && same_text(info.area,p3.area) &&
                  same_text(info.video_timing,p3.video_timing) && same_text(info.boot_route,p3.boot_route) &&
                  same_text(info.media,p3.media) && same_text(info.peripherals,p3.peripherals));
        memset(&cap,0xa5,sizeof cap);
        CHECK(vs_audio_capability((vs_profile_id)id,&cap)==VS_OK && !cap.available &&
              cap.format==VS_AUDIO_FORMAT_NONE && !cap.channels && !cap.cadence_numerator && !cap.cadence_denominator);
        memset(&audio,0xa5,sizeof audio); memcpy(&audio_sentinel,&audio,sizeof audio);
        CHECK(vs_audio_profile_get((vs_profile_id)id,&audio)==VS_UNSUPPORTED &&
              memcmp(&audio,&audio_sentinel,sizeof audio)==0);
        CHECK(vs_instance_create((vs_profile_id)id,&m)==VS_OK);
        memset(dst,0xa5,sizeof dst); memcpy(dst_sentinel,dst,sizeof dst);
        memset(&read,0x5a,sizeof read); memcpy(&read_sentinel,&read,sizeof read);
        CHECK(vs_instance_audio_read(m,dst,8,&read)==VS_UNSUPPORTED && memcmp(dst,dst_sentinel,sizeof dst)==0 &&
              memcmp(&read,&read_sentinel,sizeof read)==0);
        if (id>=3) {
            /* No FIFO preflight exists outside profile 5: 40 full calls never report NOT_READY. */
            CHECK(load(m,bra_self,sizeof bra_self));
            for (int call=0;call<40;++call)
                CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.consumed_ticks==4096);
        }
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }

    /* Unknown id 99 refuses everything with outputs unchanged. */
    memset(&info,0xa5,sizeof info); memcpy(&profile_sentinel,&info,sizeof info);
    CHECK(vs_profile_get((vs_profile_id)99,&info)==VS_UNSUPPORTED && memcmp(&info,&profile_sentinel,sizeof info)==0);
    memset(&cap,0xa5,sizeof cap); memcpy(&cap_sentinel,&cap,sizeof cap);
    CHECK(vs_audio_capability((vs_profile_id)99,&cap)==VS_UNSUPPORTED && memcmp(&cap,&cap_sentinel,sizeof cap)==0);
    memset(&audio,0xa5,sizeof audio); memcpy(&audio_sentinel,&audio,sizeof audio);
    CHECK(vs_audio_profile_get((vs_profile_id)99,&audio)==VS_UNSUPPORTED &&
          memcmp(&audio,&audio_sentinel,sizeof audio)==0);
    CHECK(vs_instance_create((vs_profile_id)99,&m)==VS_UNSUPPORTED && m==NULL);
    CHECK(vs_audio_profile_get((vs_profile_id)99,NULL)==VS_INVALID_ARGUMENT);
    return 1;
}

typedef union {
    int16_t samples[2*256+32];
    vs_audio_read_info infos[68];
    unsigned char bytes[1088];
} drain_buffer;
_Static_assert(sizeof(drain_buffer)==1088, "drain buffer layout");

static int check_drain_refusals(void)
{
    static drain_buffer buf, before;
    vs_audio_read_info info, info_before;
    vs_advance_result result;
    vs_instance *m=NULL;

    CHECK(vs_instance_create(AUDIO,&m)==VS_OK && load(m,bra_self,sizeof bra_self));
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.consumed_ticks==4096); /* 8 frames pending */
    memset(&buf,0xa5,sizeof buf); memcpy(&before,&buf,sizeof buf);
    memset(&info,0x5a,sizeof info); memcpy(&info_before,&info,sizeof info);
#define REFUSED(call,want) CHECK((call)==(want) && memcmp(&buf,&before,sizeof buf)==0 && \
                                 memcmp(&info,&info_before,sizeof info)==0)
    REFUSED(vs_instance_audio_read(NULL,buf.samples,256,&info),VS_INVALID_ARGUMENT);
    REFUSED(vs_instance_audio_read(m,NULL,256,&info),VS_INVALID_ARGUMENT);
    REFUSED(vs_instance_audio_read(m,NULL,0,&info),VS_INVALID_ARGUMENT); /* no zero-capacity probe */
    REFUSED(vs_instance_audio_read(m,buf.samples,256,NULL),VS_INVALID_ARGUMENT);
    /* out_info inside the destination's checked bytes, and destination inside out_info. */
    REFUSED(vs_instance_audio_read(m,buf.samples,256,&buf.infos[4]),VS_INVALID_ARGUMENT);
    REFUSED(vs_instance_audio_read(m,buf.samples+4,256,&buf.infos[0]),VS_INVALID_ARGUMENT);
    /* Overlap and short capacity at once: capacity 7 checks 28 bytes, infos[1] spans 16..32; overlap wins. */
    REFUSED(vs_instance_audio_read(m,buf.samples,7,&buf.infos[1]),VS_INVALID_ARGUMENT);
    REFUSED(vs_instance_audio_read(m,buf.samples,7,&info),VS_LIMIT_EXCEEDED);
    REFUSED(vs_instance_audio_read(m,buf.samples,0,&info),VS_LIMIT_EXCEEDED);
#undef REFUSED
    /* SIZE_MAX is clamped to 256 frames before the byte length is formed, so out_info
     * right after the first 1024 bytes is disjoint. The same 8 frames are still pending. */
    CHECK(vs_instance_audio_read(m,buf.samples,SIZE_MAX,&buf.infos[64])==VS_OK);
    CHECK(buf.infos[64].frames==8 && buf.infos[64].first_frame_id==0);
    for (unsigned i=0;i<16;++i) CHECK(buf.samples[i]==0);
    CHECK(memcmp(buf.bytes+32,before.bytes+32,1024-32)==0 && memcmp(buf.bytes+1040,before.bytes+1040,48)==0);
    /* Empty FIFO: VS_OK with frames 0 even at capacity 0; destination untouched. */
    memset(&buf,0xa5,sizeof buf);
    CHECK(vs_instance_audio_read(m,buf.samples,0,&info)==VS_OK && info.frames==0 && info.first_frame_id==8 &&
          memcmp(&buf,&before,sizeof buf)==0);
    /* Refusals left the machine untouched: the next call continues at frame 8. */
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.total_ticks==8192);
    CHECK(drain(m,&info) && info.frames==8 && info.first_frame_id==8);
    CHECK(vs_instance_destroy(&m)==VS_OK);
    return 1;
}

static uint64_t partition_chunk(unsigned kind, uint64_t call)
{
    static const uint64_t irregular[]={3,1,17,2,31};
    switch (kind) {
    case 0: return 4096;
    case 1: return 512;
    case 2: return call<64 ? 511 : 1;
    case 3: return 1;
    default: return irregular[call%5];
    }
}

static int check_partitions(void)
{
    static const char *const names[]={"regular_4096","frame_512","carry_511","tiny_1","irregular"};
    vs_instance *m=NULL;

    CHECK(vs_instance_create(AUDIO,&m)==VS_OK);
    for (unsigned kind=0;kind<5;++kind) {
        uint64_t ticks=0, frames=0, calls=0, drains=0;
        vs_advance_result result={0};
        vs_audio_read_info info;
        CHECK(vs_instance_reset(m)==VS_OK && load(m,bra_self,sizeof bra_self));
        while (ticks<PARTITION_TICKS) {
            uint64_t chunk=partition_chunk(kind,calls++);
            const uint64_t previous=ticks;
            if (chunk>PARTITION_TICKS-ticks) chunk=PARTITION_TICKS-ticks;
            CHECK(vs_instance_advance(m,chunk,&result)==VS_OK && result.consumed_ticks==chunk &&
                  result.stop_reason==VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
            ticks+=chunk;
            if (ticks/DRAIN_INTERVAL_TICKS!=previous/DRAIN_INTERVAL_TICKS) {
                CHECK(drain(m,&info) && info.first_frame_id==frames);
                frames+=info.frames;
                ++drains;
            }
        }
        CHECK(drain(m,&info) && info.first_frame_id==frames);
        frames+=info.frames;
        CHECK(result.total_ticks==ticks && drains>=4);
        printf("partition=%s ticks=%llu frames=%llu\n",names[kind],(unsigned long long)ticks,
               (unsigned long long)frames);
        const uint64_t expected=expected_frames(ticks);
        if (frames!=expected) {
            fprintf(stderr,"audio_profile_contract: frames_mismatch partition=%s expected=%llu actual=%llu\n",
                    names[kind],(unsigned long long)expected,(unsigned long long)frames);
            (void)vs_instance_destroy(&m);
            return 0;
        }
    }
    CHECK(vs_instance_destroy(&m)==VS_OK);
    return 1;
}

/* Loads a NOP run ending in `last`, runs it to its stop and checks frames == ticks/512. */
static int stop_case(vs_instance *m, size_t nops, uint16_t last, vs_advance_stop_reason want, uint64_t want_ticks)
{
    vs_advance_result result;
    vs_audio_read_info info;
    CHECK(vs_instance_reset(m)==VS_OK && load(m,image_buffer,nop_run(nops,last)));
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.stop_reason==want &&
          result.consumed_ticks==want_ticks && result.total_ticks==want_ticks);
    if (want==VS_ADVANCE_STOP_GUEST_FAULT)
        CHECK(result.fault_kind!=VS_GUEST_FAULT_NONE && result.fault_pc==BASE+2*nops);
    CHECK(drain(m,&info) && info.frames==want_ticks/512 && info.first_frame_id==0);
    /* A stopped guest consumes nothing further and adds no frames. */
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.stop_reason==want && result.consumed_ticks==0);
    CHECK(drain(m,&info) && info.frames==0 && info.first_frame_id==want_ticks/512);
    return 1;
}

static int check_stop_paths(void)
{
    vs_instance *m=NULL;
    vs_advance_result result;
    vs_audio_read_info info;

    CHECK(vs_instance_create(AUDIO,&m)==VS_OK);
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.stop_reason==VS_ADVANCE_STOP_NO_IMAGE &&
          result.consumed_ticks==0);
    CHECK(drain(m,&info) && info.frames==0 && info.first_frame_id==0);
    CHECK(stop_case(m,1000,0xffff,VS_ADVANCE_STOP_GUEST_FAULT,1001));   /* fault at tick 1001: 1 frame */
    CHECK(stop_case(m,511,0xffff,VS_ADVANCE_STOP_GUEST_FAULT,512));     /* the faulting tick completes frame 0 */
    CHECK(stop_case(m,1100,0x001b,VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT,1101)); /* SLEEP at 1101: 2 frames */
    CHECK(stop_case(m,1023,0x001b,VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT,1024)); /* the SLEEP tick completes frame 1 */
    CHECK(vs_instance_reset(m)==VS_OK);
    CHECK(vs_instance_advance(m,4096,&result)==VS_OK && result.stop_reason==VS_ADVANCE_STOP_NO_IMAGE &&
          result.consumed_ticks==0);
    CHECK(drain(m,&info) && info.frames==0 && info.first_frame_id==0);
    CHECK(vs_instance_destroy(&m)==VS_OK);
    return 1;
}

static int same_advance(vs_instance *a, vs_instance *b, uint64_t ticks, vs_advance_result *ra)
{
    vs_advance_result rb;
    CHECK(vs_instance_advance(a,ticks,ra)==VS_OK && vs_instance_advance(b,ticks,&rb)==VS_OK);
    CHECK(ra->consumed_ticks==ticks && memcmp(ra,&rb,sizeof rb)==0);
    return 1;
}

static int same_drain(vs_instance *a, vs_instance *b, vs_audio_read_info *ia)
{
    static int16_t sb[2*256];
    vs_audio_read_info ib;
    CHECK(drain(a,ia));
    memset(sb,0x5a,sizeof sb);
    CHECK(vs_instance_audio_read(b,sb,256,&ib)==VS_OK && memcmp(ia,&ib,sizeof ib)==0 &&
          memcmp(drain_samples,sb,sizeof sb)==0);
    return 1;
}

/* Research section 2 worked table; twin b never receives a refused call. */
static int check_preflight(void)
{
    static uint8_t ma[4096], mb[4096];
    const vs_input_event input={UINT64_C(140000),UINT32_C(0x10)}; /* Start, after every refused call */
    vs_instance *a=NULL, *b=NULL;
    vs_advance_result result, sentinel;
    vs_audio_read_info info;

    CHECK(vs_instance_create(AUDIO,&a)==VS_OK && vs_instance_create(AUDIO,&b)==VS_OK);
    CHECK(load(a,bra_self,sizeof bra_self) && load(b,bra_self,sizeof bra_self));
    CHECK(vs_instance_schedule_input(a,&input,1)==VS_OK && vs_instance_schedule_input(b,&input,1)==VS_OK);
    for (int call=0;call<32;++call) CHECK(same_advance(a,b,4096,&result)); /* 256 pending, carry 0 */
    memset(&result,0xa5,sizeof result); memcpy(&sentinel,&result,sizeof result);
    CHECK(vs_instance_advance(a,4096,&result)==VS_NOT_READY && memcmp(&result,&sentinel,sizeof result)==0);
    CHECK(vs_instance_advance(a,4096,NULL)==VS_INVALID_ARGUMENT);
    CHECK(same_advance(a,b,0,&result) && result.total_ticks==131072);
    CHECK(same_advance(a,b,511,&result) && result.total_ticks==131583); /* carry 511 */
    memset(&result,0xa5,sizeof result);
    CHECK(vs_instance_advance(a,1,&result)==VS_NOT_READY && memcmp(&result,&sentinel,sizeof result)==0);
    CHECK(vs_instance_advance(a,4097,&result)==VS_LIMIT_EXCEEDED && memcmp(&result,&sentinel,sizeof result)==0);
    /* The scheduled input is still pending on both (a duplicate timestamp is refused). */
    CHECK(vs_instance_schedule_input(a,&input,1)==VS_INVALID_ARGUMENT &&
          vs_instance_schedule_input(b,&input,1)==VS_INVALID_ARGUMENT);
    CHECK(same_drain(a,b,&info) && info.frames==256 && info.first_frame_id==0);
    CHECK(same_advance(a,b,1,&result) && result.total_ticks==131584);
    CHECK(same_drain(a,b,&info) && info.frames==1 && info.first_frame_id==256); /* produced 257 */
    for (int call=0;call<4;++call) {
        CHECK(same_advance(a,b,4096,&result));
        CHECK(same_drain(a,b,&info) && info.frames==8 && info.first_frame_id==257+8*(uint64_t)call);
    }
    CHECK(vs_instance_schedule_input(a,&input,1)==VS_INVALID_ARGUMENT); /* now in the past */
    CHECK(vs_instance_read_memory(a,BASE,ma,sizeof ma)==VS_OK && vs_instance_read_memory(b,BASE,mb,sizeof mb)==VS_OK &&
          memcmp(ma,mb,sizeof ma)==0);
    CHECK(vs_instance_destroy(&a)==VS_OK && vs_instance_destroy(&b)==VS_OK);
    return 1;
}

static int check_lifecycle(void)
{
    vs_instance *m=NULL;
    vs_advance_result result;
    vs_audio_read_info info;

    CHECK(vs_instance_create(AUDIO,&m)==VS_OK && load(m,bra_self,sizeof bra_self));
    /* Reset path: 2860 ticks leave 5 pending frames and a 300-tick carry. */
    CHECK(vs_instance_advance(m,2860,&result)==VS_OK && result.consumed_ticks==2860);
    CHECK(vs_instance_reset(m)==VS_OK);
    CHECK(drain(m,&info) && info.frames==0 && info.first_frame_id==0);
    CHECK(vs_instance_advance(m,512,&result)==VS_OK && result.stop_reason==VS_ADVANCE_STOP_NO_IMAGE &&
          result.consumed_ticks==0);
    CHECK(drain(m,&info) && info.frames==0 && info.first_frame_id==0);
    CHECK(load(m,bra_self,sizeof bra_self));
    CHECK(vs_instance_advance(m,511,&result)==VS_OK && result.consumed_ticks==511);
    CHECK(drain(m,&info) && info.frames==0 && info.first_frame_id==0);
    CHECK(vs_instance_advance(m,1,&result)==VS_OK && result.consumed_ticks==1);
    CHECK(drain(m,&info) && info.frames==1 && info.first_frame_id==0);
    /* Load path without reset: a stale 300-tick carry would complete a frame after 212 ticks. */
    CHECK(vs_instance_reset(m)==VS_OK && load(m,bra_self,sizeof bra_self));
    CHECK(vs_instance_advance(m,2860,&result)==VS_OK && result.consumed_ticks==2860);
    CHECK(load(m,bra_self,sizeof bra_self));
    CHECK(drain(m,&info) && info.frames==0 && info.first_frame_id==0);
    CHECK(vs_instance_advance(m,511,&result)==VS_OK && result.consumed_ticks==511 && result.total_ticks==511);
    CHECK(drain(m,&info) && info.frames==0 && info.first_frame_id==0);
    CHECK(vs_instance_advance(m,1,&result)==VS_OK && result.consumed_ticks==1);
    CHECK(drain(m,&info) && info.frames==1 && info.first_frame_id==0);
    CHECK(vs_instance_destroy(&m)==VS_OK);
    return 1;
}

typedef struct { const char *name; int (*run)(void); } check_case;

int main(int argc, char **argv)
{
    static const check_case cases[]={
        {"tracer_stream",check_tracer_stream},
        {"profile5_identity",check_profile5_identity},
        {"preserved_profiles",check_preserved_profiles},
        {"drain_refusals",check_drain_refusals},
        {"partitions",check_partitions},
        {"stop_paths",check_stop_paths},
        {"preflight",check_preflight},
        {"lifecycle",check_lifecycle},
    };
    const size_t count=sizeof cases/sizeof cases[0];
    int passed=1;

    if (argc>2 || (argc==2 && strcmp(argv[1],"--wrong-cadence")!=0 && strcmp(argv[1],"--wrong-total")!=0)) {
        fputs("audio_profile_contract: usage: audio_profile_contract_tests [--wrong-cadence|--wrong-total]\n",stderr);
        return 2;
    }
    if (argc==2) mode=strcmp(argv[1],"--wrong-cadence")==0 ? MODE_WRONG_CADENCE : MODE_WRONG_TOTAL;
    image_buffer=malloc(IMAGE_BYTES);
    if (image_buffer==NULL) {
        fputs("audio_profile_contract: out of memory\n",stderr);
        return 1;
    }
    if (mode!=MODE_NORMAL) {
        /* Negative control: only the partition comparison, against a wrong expectation. */
        passed=check_partitions();
        free(image_buffer);
        return passed?0:1;
    }
    printf("1..%zu\n",count);
    for (size_t i=0;i<count;++i) {
        const int ok=cases[i].run();
        printf("%sok %zu - %s\n",ok?"":"not ",i+1,cases[i].name);
        passed=passed && ok;
    }
    free(image_buffer);
    if (passed) puts("audio_profile_contract: PASS");
    return passed?0:1;
}
