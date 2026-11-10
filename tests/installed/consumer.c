/* Original local diagnostic. Recipe/oracles: docs/qualification.md. */
#include <virtuasaturn/core.h>
#include <stdio.h>
#include <string.h>

static vs_instance *a, *b;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "contract_mismatch:%d\n", __LINE__); return 0; } } while (0)
static void put16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)(v>>8); p[1]=(uint8_t)v; }
static void put32(uint8_t *p, uint32_t v) { p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16); p[2]=(uint8_t)(v>>8); p[3]=(uint8_t)v; }

static int persistence(vs_instance *m)
{
    uint8_t bytes[16], guard[16];
    size_t size=789;
    memset(bytes,0xa5,sizeof(bytes)); memcpy(guard,bytes,sizeof(bytes));
    CHECK(vs_instance_backup_import(m,bytes,sizeof(bytes))==VS_UNSUPPORTED);
    CHECK(vs_instance_backup_export(m,bytes,sizeof(bytes),&size)==VS_UNSUPPORTED);
    CHECK(vs_instance_snapshot_capture(m,bytes,sizeof(bytes),&size)==VS_UNSUPPORTED);
    CHECK(vs_instance_snapshot_restore(m,bytes,sizeof(bytes))==VS_UNSUPPORTED);
    CHECK(size==789 && memcmp(bytes,guard,sizeof(bytes))==0);
    CHECK(vs_instance_backup_import(m,NULL,1)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_backup_export(m,NULL,1,&size)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_snapshot_capture(m,bytes,sizeof(bytes),NULL)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_snapshot_restore(NULL,bytes,sizeof(bytes))==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_backup_export(NULL,NULL,0,&size)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_snapshot_capture(m,NULL,0,&size)==VS_UNSUPPORTED);
    CHECK(vs_instance_backup_import(m,NULL,0)==VS_UNSUPPORTED);
    CHECK(vs_instance_snapshot_restore(m,NULL,0)==VS_UNSUPPORTED);
    CHECK(size==789 && memcmp(bytes,guard,sizeof(bytes))==0);
    return 1;
}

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
    CHECK(persistence(b));
    {
        vs_media_info info, guard;
        vs_media_track track={0,8};
        vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{1},&track,1};
        memset(&info,0xa5,sizeof(info)); guard=info;
        CHECK(vs_instance_media_get(b,&info)==VS_UNSUPPORTED && memcmp(&info,&guard,sizeof(info))==0);
        CHECK(vs_instance_media_replace(b,&d)==VS_UNSUPPORTED);
        CHECK(vs_instance_media_replace(b,NULL)==VS_INVALID_ARGUMENT);
        CHECK(vs_instance_media_eject(b)==VS_UNSUPPORTED);
    }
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

static int prepare_shared(vs_instance **m)
{
    static const uint16_t master[]={0xd11f,0xd220,0x2122,0xd320,0xe407,0x2342,0x001b};
    static const uint16_t slave[]={0x0009,0x0009,0x0009,0xd511,0x6651,0xd711,0x2762,
        0x7502,0x6651,0x7704,0x2762,0xd80f,0x6982,0x7704,0x2792,0xda0a,0x6ba2,0x7704,0x27b2,0x001b};
    static const uint32_t literals[]={0x06000000,0x7fff8001,512,0x05c00000,516,0x01000000};
    uint8_t image[152]={0};
    vs_input_event input[]={{0,1},{12,5}};
    vs_scu_transfer transfer={3,0x06000000,0x05c00000,4};
    for (size_t i=0;i<7;++i) put16(image+2*i,master[i]);
    for (size_t i=0;i<20;++i) put16(image+64+2*i,slave[i]);
    for (size_t i=0;i<6;++i) put32(image+128+4*i,literals[i]);
    CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,m)==VS_OK);
    CHECK(vs_instance_load_shared(*m,image,sizeof(image),0,64)==VS_OK);
    CHECK(vs_instance_schedule_input(*m,input,2)==VS_OK);
    CHECK(vs_instance_schedule_scu_transfer(*m,&transfer)==VS_OK);
    memset(image,255,sizeof(image)); input[1].buttons=0; transfer.timestamp=0;
    return 1;
}

static int shared(void)
{
    static const uint8_t expected[]={0,0,0,7,0,0,127,255,255,255,128,1,0,0,0,5,0,0,0,7};
    const uint64_t chunks[]={1,3,2,7,7};
    vs_media_track track={0,8};
    vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{0x41},&track,1};
    vs_media_ticket ready,pending,ticket,guard_ticket;
    vs_media_info info;
    vs_advance_result r,whole;
    uint8_t bytes[2048],out[2052],guard[2052],aa[4096],bb[4096];
    uint64_t ticks=0,instructions=0,transfers=0;
    size_t size=789;
    CHECK(prepare_shared(&a) && prepare_shared(&b));
    CHECK(vs_instance_media_replace(a,&d)==VS_OK);
    track.first_sector=99; d.media_id[0]=255;
    CHECK(vs_instance_media_get(a,&info)==VS_OK && info.media_id[0]==0x41 && info.tracks[0].first_sector==0);
    CHECK(vs_instance_media_get(b,&info)==VS_OK && !info.mounted);
    CHECK(vs_instance_media_request(a,0,1,&ready)==VS_OK);
    for (size_t i=0;i<sizeof(bytes);++i) bytes[i]=(uint8_t)((i*3+0x5a)&255);
    CHECK(vs_instance_media_supply(a,&ready,bytes,sizeof(bytes))==VS_OK);
    memset(bytes,0,sizeof(bytes));
    CHECK(vs_instance_media_request(a,1,1,&pending)==VS_OK);
    CHECK(persistence(a)); /* Ready bytes and future pending/input/SCU must survive. */
    memset(out,0xa5,sizeof(out)); memcpy(guard,out,sizeof(out));
    CHECK(vs_instance_media_read(a,&ready,out,2047,&size)==VS_LIMIT_EXCEEDED);
    CHECK(size==789 && memcmp(out,guard,sizeof(out))==0);
    CHECK(vs_instance_media_read(a,&pending,out,sizeof(out),&size)==VS_INVALID_ARGUMENT);
    CHECK(size==789 && memcmp(out,guard,sizeof(out))==0);
    CHECK(vs_instance_media_read(a,&ready,out,sizeof(out),&size)==VS_OK && size==2048);
    CHECK(out[0]==0x5a && out[1]==0x5d && out[2047]==0x57 && out[2048]==0xa5);
    memset(&ticket,0xa5,sizeof(ticket)); guard_ticket=ticket;
    CHECK(vs_instance_media_request(a,UINT64_MAX,1,&ticket)==VS_OVERFLOW);
    CHECK(memcmp(&ticket,&guard_ticket,sizeof(ticket))==0);
    CHECK(vs_instance_media_request(a,8,1,&ticket)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_media_request(a,0,5,&ticket)==VS_LIMIT_EXCEEDED);
    CHECK(memcmp(&ticket,&guard_ticket,sizeof(ticket))==0);
    CHECK(vs_instance_media_supply(a,&pending,bytes,2047)==VS_INVALID_ARGUMENT);
    track=(vs_media_track){UINT64_MAX,1};
    CHECK(vs_instance_media_replace(a,&d)==VS_OVERFLOW);
    track=(vs_media_track){0,0};
    CHECK(vs_instance_media_replace(a,&d)==VS_INVALID_ARGUMENT);
    track=(vs_media_track){0,257};
    CHECK(vs_instance_media_replace(a,&d)==VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_media_get(a,&info)==VS_OK && info.media_id[0]==0x41 && info.total_sectors==8);
    memset(bytes,0x6b,sizeof(bytes));
    CHECK(vs_instance_media_supply(a,&pending,bytes,sizeof(bytes))==VS_OK);
    CHECK(vs_instance_media_read(a,&pending,out,sizeof(out),&size)==VS_OK && size==2048 && out[0]==0x6b);
    CHECK(vs_instance_advance(a,100,&whole)==VS_OK);
    CHECK(whole.total_ticks==20 && whole.consumed_ticks==20 && whole.total_instructions==27 &&
          whole.consumed_instructions==27 && whole.consumed_scu_transfers==1 &&
          whole.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT && whole.fault_kind==VS_GUEST_FAULT_NONE);
    for (size_t i=0;i<5;++i) {
        CHECK(vs_instance_advance(b,chunks[i],&r)==VS_OK);
        ticks+=r.consumed_ticks; instructions+=r.consumed_instructions; transfers+=r.consumed_scu_transfers;
    }
    CHECK(ticks==20 && instructions==27 && transfers==1 && r.total_ticks==20 &&
          r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT && r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_read_memory(a,512,aa,20)==VS_OK && memcmp(aa,expected,20)==0);
    CHECK(vs_instance_read_memory(b,512,bb,20)==VS_OK && memcmp(bb,expected,20)==0);
    {
        const uint32_t addresses[]={0,0x06000000,0x05c00000,0x01000000};
        const size_t sizes[]={4096,256,256,4};
        for (size_t i=0;i<4;++i) {
            CHECK(vs_instance_read_memory(a,addresses[i],aa,sizes[i])==VS_OK);
            CHECK(vs_instance_read_memory(b,addresses[i],bb,sizes[i])==VS_OK && memcmp(aa,bb,sizes[i])==0);
        }
    }
    /* Reset and load retain mount but invalidate pending AND ready work. */
    for (unsigned int operation=0;operation<4;++operation) {
        const uint8_t sleep[]={0,0x1b};
        track=(vs_media_track){0,8}; d.media_id[0]=(uint8_t)(0x42+operation);
        CHECK(vs_instance_media_replace(a,&d)==VS_OK);
        CHECK(vs_instance_media_request(a,0,1,&ready)==VS_OK);
        CHECK(vs_instance_media_supply(a,&ready,bytes,sizeof(bytes))==VS_OK);
        CHECK(vs_instance_media_request(a,1,1,&pending)==VS_OK);
        if (operation==0) CHECK(vs_instance_reset(a)==VS_OK);
        if (operation==1) CHECK(vs_instance_load_shared(a,sleep,sizeof(sleep),0,0)==VS_OK);
        if (operation==2) CHECK(vs_instance_media_eject(a)==VS_OK);
        if (operation==3) { d.media_id[0]=0x55; CHECK(vs_instance_media_replace(a,&d)==VS_OK); }
        CHECK(vs_instance_media_supply(a,&pending,bytes,sizeof(bytes))==VS_NOT_READY);
        size=789; memset(out,0xa5,sizeof(out));
        CHECK(vs_instance_media_read(a,&ready,out,sizeof(out),&size)==VS_NOT_READY);
        CHECK(size==789 && memcmp(out,guard,sizeof(out))==0);
        CHECK(vs_instance_media_get(a,&info)==VS_OK && info.mounted==(operation==2?0U:1U));
        if (operation!=2) CHECK(info.media_id[0]==d.media_id[0]);
        CHECK(vs_instance_advance(b,8,&r)==VS_OK && r.consumed_ticks==0 && r.total_ticks==20);
    }
    CHECK(vs_instance_destroy(&a)==VS_OK);
    CHECK(vs_instance_read_memory(b,512,bb,20)==VS_OK && memcmp(bb,expected,20)==0);
    CHECK(vs_instance_destroy(&b)==VS_OK);
    return 1;
}

int main(int argc, char **argv)
{
    int wrong=argc==2 && strcmp(argv[1],"--wrong-expectation")==0;
    int ok=(argc==1 || wrong) && direct(wrong) && shared();
    if (a) (void)vs_instance_destroy(&a);
    if (b) (void)vs_instance_destroy(&b);
    if (!ok) return 1;
    puts("{\"status\":\"pass\",\"direct_ticks\":19,\"direct_attempts\":19,\"shared_ticks\":20,\"shared_attempts\":27,\"scu_transfers\":1,\"media\":true,\"persistence_refusals\":true,\"isolation\":true,\"waiting\":true}");
    return 0;
}
