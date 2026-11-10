/* Original local diagnostic. Recipe/oracles: docs/qualification.md. */
#include <virtuasaturn/core.h>
#include <stdio.h>
#include <string.h>

static vs_instance *a, *b;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "contract_mismatch:%d\n", __LINE__); return 0; } } while (0)
static void put16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)(v>>8); p[1]=(uint8_t)v; }

static int direct(int wrong)
{
    static const uint16_t words[] = {0xe17f,0x6513,0x7101,0xe340,0x2312,
        0xe2ff,0xe344,0x2322,0x7201,0xe648,0x2622,0xe64c,0x2652,
        0xe740,0x6472,0xe750,0x2742,0x0009,0x001b};
    uint8_t image[38], observed[20];
    uint8_t expected[] = {0,0,0,128,255,255,255,255,0,0,0,0,0,0,0,127,0,0,0,128};
    vs_advance_result r, sentinel, before;
    vs_profile_info p;
    vs_video_capability_info video;
    vs_audio_capability_info audio;
    uint64_t consumed=0;
    for (size_t i=0;i<19;++i) put16(image+2*i,words[i]);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC,&a)==VS_OK);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC,&b)==VS_OK);
    CHECK(vs_instance_load(a,image,sizeof(image),0,0)==VS_OK);
    CHECK(vs_instance_load(b,image,sizeof(image),0,0)==VS_OK);
    memset(image,255,sizeof(image));
    CHECK(vs_instance_advance(a,8,&r)==VS_OK && r.consumed_ticks==8);
    CHECK(vs_instance_reset(a)==VS_OK);
    CHECK(vs_instance_destroy(&a)==VS_OK && a==NULL);
    memset(&sentinel,0xa5,sizeof(sentinel)); before=sentinel;
    CHECK(vs_instance_advance(b,VS_DIAGNOSTIC_TICKS_PER_CALL+1,&sentinel)==VS_LIMIT_EXCEEDED);
    CHECK(memcmp(&sentinel,&before,sizeof(sentinel))==0);
    do {
        CHECK(vs_instance_advance(b,8,&r)==VS_OK);
        consumed+=r.consumed_ticks;
        CHECK(consumed<=128 && r.fault_kind==VS_GUEST_FAULT_NONE);
    } while (r.stop_reason==VS_ADVANCE_STOP_BUDGET_EXHAUSTED && consumed<128);
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT && consumed==19 && r.total_ticks==19);
    CHECK(vs_instance_read_memory(b,64,observed,sizeof(observed))==VS_OK);
    if (wrong) expected[3]=129;
    if (memcmp(observed,expected,sizeof(expected))!=0) {
        puts("{\"status\":\"guest_expectation_mismatch\",\"direct_ticks\":19}");
        return 0;
    }
    CHECK(vs_instance_advance(b,8,&r)==VS_OK && r.consumed_ticks==0 && r.total_ticks==19);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_DIAGNOSTIC,&p)==VS_OK);
    CHECK(!p.retail_ipl_available && !p.firmware_boot_available && !p.disc_boot_available);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_DIAGNOSTIC,&video)==VS_OK && !video.available);
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_DIAGNOSTIC,&audio)==VS_OK && !audio.available);
    CHECK(vs_instance_destroy(&b)==VS_OK);
    return 1;
}

int main(int argc, char **argv)
{
    int wrong=argc==2 && strcmp(argv[1],"--wrong-expectation")==0;
    int ok=(argc==1 || wrong) && direct(wrong);
    if (a) (void)vs_instance_destroy(&a);
    if (b) (void)vs_instance_destroy(&b);
    if (!ok) return 1;
    puts("{\"status\":\"pass\",\"direct_ticks\":19,\"direct_attempts\":19,\"waiting\":true}");
    return 0;
}
