/* Public-API contract for profile 5 (direct-load SCSP audio stream seam).
 * Links only the public library; every observation goes through core.h. */
#include "virtuasaturn/core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"audio_profile_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)
#define AUDIO VS_PROFILE_DIRECT_LOAD_AUDIO

static int same_text(const char *a, const char *b) { return a && b && strcmp(a,b)==0; }

/* One end-to-end slice: profile 5 is discoverable, one 4096-tick advance of a
 * BRA-self guest produces 8 idle frames and the drain returns them once. */
static int check_tracer_stream(void)
{
    static const uint8_t image[]={0xaf,0xfe,0x00,0x09}; /* BRA self; NOP */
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
    CHECK(vs_instance_load_direct(m,image,sizeof image,BASE,BASE)==VS_OK);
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

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[]={
        {"tracer_stream",check_tracer_stream},
    };
    const size_t count=sizeof cases/sizeof cases[0];
    int passed=1;
    printf("1..%zu\n",count);
    for (size_t i=0;i<count;++i) {
        const int ok=cases[i].run();
        printf("%sok %zu - %s\n",ok?"":"not ",i+1,cases[i].name);
        passed=passed && ok;
    }
    if (passed) puts("audio_profile_contract: PASS");
    return passed?0:1;
}
