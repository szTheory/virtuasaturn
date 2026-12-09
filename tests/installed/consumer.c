/* Original local diagnostic. Recipe/oracles: docs/qualification.md. */
#include <virtuasaturn/core.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static vs_instance *a, *b;
#define FRAME_BYTES (320U * 224U * 2U)
_Alignas(vs_video_frame_info) static uint8_t pixels[FRAME_BYTES+16];
static uint8_t other[FRAME_BYTES+16], guard_pixels[FRAME_BYTES+16];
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

static int frame_refusal(vs_instance *m, vs_status expected, size_t capacity, int null_output)
{
    vs_video_frame_info info, guard;
    memset(pixels,0xa5,sizeof(pixels)); memcpy(guard_pixels,pixels,sizeof(pixels));
    memset(&info,0xa5,sizeof(info)); guard=info;
    CHECK(vs_instance_copy_video_frame(m,null_output?NULL:pixels,capacity,&info)==expected);
    CHECK(memcmp(&info,&guard,sizeof(info))==0 && memcmp(pixels,guard_pixels,sizeof(pixels))==0);
    return 1;
}

static int advance_to(vs_instance *m, uint64_t total, int uneven)
{
    static const uint64_t chunks[]={1,7,2049,63,4096};
    vs_advance_result r={0};
    uint64_t done=0;
    size_t i=0;
    CHECK(total<=2000000);
    while (done<total) {
        uint64_t n=uneven?chunks[i++%5]:4096;
        if (n>total-done) n=total-done;
        CHECK(vs_instance_advance(m,n,&r)==VS_OK && r.consumed_ticks==n &&
              r.fault_kind==VS_GUEST_FAULT_NONE && r.stop_reason==VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
        done+=n;
    }
    CHECK(r.total_ticks==total && r.total_instructions==total);
    return 1;
}

static int video(const uint8_t *image, size_t size, int wrong)
{
    vs_video_capability_info capability;
    vs_video_frame_info info, second;
    uint8_t marker[4];
    /* Independent source path count: the five-instruction 131072-word fill
       and finite setup complete before attempt 659456 (boundary 644). */
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD,&capability)==VS_OK && capability.available==1 &&
          capability.format==VS_VIDEO_FORMAT_RGB555_BE && capability.width==320 && capability.height==224);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD,&a)==VS_OK);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD,&b)==VS_OK);
    CHECK(frame_refusal(a,VS_NOT_READY,FRAME_BYTES,0));
    CHECK(vs_instance_load_direct(a,image,size,0x06004000,0x06004000)==VS_OK);
    CHECK(vs_instance_load_direct(b,image,size,0x06004000,0x06004000)==VS_OK);
    CHECK(frame_refusal(a,VS_LIMIT_EXCEEDED,FRAME_BYTES-1,0));
    CHECK(frame_refusal(a,VS_INVALID_ARGUMENT,FRAME_BYTES,1));
    CHECK(advance_to(a,659456,0) && advance_to(b,659456,1));
    CHECK(vs_instance_read_memory(a,0x06020100,marker,4)==VS_OK &&
          memcmp(marker,"\x56\x53\x50\x31",4)==0);
    CHECK(vs_instance_read_memory(b,0x06020100,marker,4)==VS_OK &&
          memcmp(marker,"\x56\x53\x50\x31",4)==0);
    memset(pixels,0xa5,sizeof(pixels)); memset(other,0xa5,sizeof(other));
    CHECK(vs_instance_copy_video_frame(a,pixels,sizeof(pixels),&info)==VS_OK);
    CHECK(vs_instance_copy_video_frame(b,other,sizeof(other),&second)==VS_OK);
    CHECK(info.width==320 && info.height==224 && info.row_stride_bytes==640 && info.frame_id==644);
    CHECK(second.width==info.width && second.height==info.height &&
          second.row_stride_bytes==info.row_stride_bytes && second.frame_id==info.frame_id &&
          memcmp(pixels,other,sizeof(pixels))==0);
    /* Inspect every exported word; crop sentinels must never leak in. */
    for (size_t y=0;y<224;++y) for (size_t x=0;x<320;++x) {
        uint16_t expected=0;
        if (x==0 && y==0) expected=wrong?0x001e:0x001f;
        if (x==1 && y==0) expected=0x03e0;
        if (x==0 && y==1) expected=0x7c00;
        if (x==0 && y==223) expected=0x03ff;
        if (x==319 && y==223) expected=0x7fff;
        size_t offset=y*640+x*2;
        if (pixels[offset]!=(uint8_t)(expected>>8) || pixels[offset+1]!=(uint8_t)expected) {
            puts("{\"status\":\"video_expectation_mismatch\"}"); return 0;
        }
    }
    for (size_t i=FRAME_BYTES;i<sizeof(pixels);++i) CHECK(pixels[i]==0xa5);
    CHECK(vs_instance_load_direct(a,image,size,0x06004001,0x06004000)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_copy_video_frame(a,other,sizeof(other),&second)==VS_OK &&
          second.frame_id==644 && memcmp(pixels,other,sizeof(pixels))==0);
    CHECK(frame_refusal(a,VS_LIMIT_EXCEEDED,FRAME_BYTES-1,0));
    CHECK(frame_refusal(a,VS_INVALID_ARGUMENT,FRAME_BYTES,1));
    CHECK(vs_instance_copy_video_frame(a,pixels,sizeof(pixels),NULL)==VS_INVALID_ARGUMENT);
    CHECK(memcmp(pixels,guard_pixels,sizeof(pixels))==0);
    CHECK(vs_instance_copy_video_frame(a,pixels,sizeof(pixels),(vs_video_frame_info *)(void *)pixels)==VS_INVALID_ARGUMENT);
    CHECK(memcmp(pixels,guard_pixels,sizeof(pixels))==0);
    CHECK(vs_instance_copy_video_frame(a,pixels,sizeof(pixels),&info)==VS_OK &&
          info.frame_id==644 && memcmp(pixels,other,sizeof(pixels))==0);
    CHECK(vs_instance_reset(a)==VS_OK && frame_refusal(a,VS_NOT_READY,FRAME_BYTES,0));
    CHECK(vs_instance_load_direct(b,image,size,0x06004000,0x06004000)==VS_OK &&
          frame_refusal(b,VS_NOT_READY,FRAME_BYTES,0));
    /* Original minimal variants write TVMD and BGON using admitted SH-2
       literals/stores, then loop: enabled incomplete tuple vs disabled. */
    for (unsigned int enabled=0;enabled<2;++enabled) {
        const uint16_t words[]={0xd103,0xd004,0x2101,0xd104,0xd005,0x2101,0xaffe,0x0009};
        uint8_t variant[36]={0};
        for (size_t i=0;i<8;++i) put16(variant+i*2,words[i]);
        put32(variant+16,0x05f80000); put32(variant+20,enabled?0x8000:0);
        put32(variant+24,0x05f80020); put32(variant+32,1);
        CHECK(vs_instance_load_direct(a,variant,sizeof(variant),0x06004000,0x06004000)==VS_OK);
        CHECK(advance_to(a,1024,1));
        if (enabled) CHECK(frame_refusal(a,VS_UNSUPPORTED,FRAME_BYTES,0));
        else {
            CHECK(vs_instance_copy_video_frame(a,pixels,sizeof(pixels),&info)==VS_OK && info.frame_id==1);
            for (size_t i=0;i<FRAME_BYTES;++i) CHECK(pixels[i]==0);
        }
    }
    CHECK(vs_instance_destroy(&a)==VS_OK && vs_instance_destroy(&b)==VS_OK);
    return 1;
}

#define BASE UINT32_C(0x06004000)
#define RESULT UINT32_C(0x06020000)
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
static size_t literal_guest(uint8_t *image) {    cursor=literal_count=0;
    const uint32_t offsets[]={0,0xe,0x10,0x12,0x20,0x28,0x3c,0x70,0x72,0x74,0x76,0x78,0x7c,0xf8};
    const uint32_t values[]={0x8000,0,0x44ef,0xffff,0x101,0x32,0,0,0,0,0,0x10000,0x10000,1};
    for(size_t i=0;i<14;++i) store(0x05f80000U+offsets[i],values[i],(i==11||i==12)?2:1);
    const size_t loop=cursor;
    store(0x20100063,1,0); store(0x20100001,0,0);
    store(0x20100003,0xca,0); store(0x20100005,0xf0,0); store(0x2010001f,0x10,0);
    const uint32_t regs[]={0x63,0x61,0x21,0x23,0x25,0x27};
    for(size_t i=0;i<6;++i) {
        literal(1,0x20100000U+regs[i]); emit(0x6010); /* MOV.B @R1,R0 */
        literal(1,RESULT+(uint32_t)i); emit(0x2100);
    }
    /* Signed byte load of OREG2: FF becomes -1. Pressed A gives FB. */
    emit(0xe2ff); literal(1,0x20100025); emit(0x6010); emit(0x3020);
    emit(0x8902); /* released selects black */
    literal(0,0x03e0); emit(0xa001); emit(0x0009); emit(0xe000);
    literal(1,0x05e00000); emit(0x2101);
    emit((uint16_t)(0xa000U|((loop-cursor-2U)&0xfffU))); emit(0x0009);
    if(cursor&1U) emit(0x0009);
    for(size_t i=0;i<literal_count;++i) {
        size_t target=cursor;
        words[loads[i]]|=(uint16_t)(((BASE+(uint32_t)(target*2))-((BASE+(uint32_t)(loads[i]*2)+4)&~3U))/4);
        emit((uint16_t)(literals[i]>>16)); emit((uint16_t)literals[i]);
    }
    for(size_t i=0;i<cursor;++i) { image[2*i]=(uint8_t)(words[i]>>8); image[2*i+1]=(uint8_t)words[i]; }
    return cursor*2;
}

/* Hand-encoded profile-6 interrupt guest for the installed observation. The
 * image base is BASE; VBR is BASE+0x100 so the four vector entries live at
 * BASE+0x200 (word 0x100). Vector 0x42 (HBlank-IN, level 13) points at the
 * counter handler; the other three point at a benign RTE so an accepted
 * Timer 0 (T0C = 1 fires with the first HBlank) cannot perturb the counter.
 * IMS = 0x0000BFF1 masks VBlank-IN; the guest SLEEPs until the first HBlank
 * wake. sleep_word is the index of the SLEEP instruction: every preceding
 * instruction consumes one tick, so the SLEEP executes at that tick. */
static size_t interrupt_sleep_word;
static size_t interrupt_guest(uint8_t *image)
{
    const uint32_t vbr=BASE+0x100U, benign=BASE+0x220U, hblank=BASE+0x240U;
    cursor=literal_count=0;
    literal(0,vbr);
    emit(0x402e);                 /* LDC R0,VBR */
    literal(0,0);
    emit(0x400e);                 /* LDC R0,SR */
    store(0x25fe00a0U,0x0000bff1U,2); /* IMS: VBlank-IN masked */
    store(0x25fe0090U,1,2);           /* T0C = 1: first HBlank line */
    store(0x25fe0098U,1,2);           /* T1MD = 1: Timer 0 enabled */
    interrupt_sleep_word=cursor;
    emit(0x001b);                 /* SLEEP */
    emit((uint16_t)(0xa000U|((interrupt_sleep_word-(cursor)-2U)&0xfffU))); /* BRA sleep */
    emit(0x0009);
    while(cursor<0x100U) emit(0x0009);
    emit((uint16_t)(benign>>16)); emit((uint16_t)benign);  /* vector 0x40 VBlank-IN */
    emit((uint16_t)(benign>>16)); emit((uint16_t)benign);  /* vector 0x41 VBlank-OUT */
    emit((uint16_t)(hblank>>16)); emit((uint16_t)hblank);  /* vector 0x42 HBlank-IN */
    emit((uint16_t)(benign>>16)); emit((uint16_t)benign);  /* vector 0x43 Timer 0 */
    while(cursor<0x110U) emit(0x0009);
    emit(0x002b); emit(0x0009);   /* benign handler: RTE; NOP */
    while(cursor<0x120U) emit(0x0009);
    literal(1,RESULT);
    emit(0x6012);                 /* MOV.L @R1,R0 */
    emit(0x7001);                 /* ADD #1,R0 */
    emit(0x2102);                 /* MOV.L R0,@R1 */
    emit(0x002b);                 /* RTE */
    emit(0x0009);
    if(cursor&1U) emit(0x0009);
    for(size_t i=0;i<literal_count;++i) {
        size_t target=cursor;
        words[loads[i]]|=(uint16_t)(((BASE+(uint32_t)(target*2))-((BASE+(uint32_t)(loads[i]*2)+4)&~3U))/4);
        emit((uint16_t)(literals[i]>>16)); emit((uint16_t)literals[i]);
    }
    for(size_t i=0;i<cursor;++i) { image[2*i]=(uint8_t)(words[i]>>8); image[2*i+1]=(uint8_t)words[i]; }
    return cursor*2;
}

static int smpc(int wrong_report,int wrong_pixel,int no_input)
{
    uint8_t image[1024],report[6];size_t size=literal_guest(image);
    vs_advance_result r;vs_video_frame_info info;
    vs_input_event events[]={{0,1U<<5},{1024,0}};
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD,&a)==VS_OK);
    CHECK(vs_instance_load_direct(a,image,size,BASE,BASE)==VS_OK);
    CHECK(vs_instance_schedule_input(a,no_input?NULL:events,no_input?0:2)==VS_OK);
    vs_input_event invalid[]={{0,0},{2,0x2000}};
    const vs_input_event guard[2]={{0,0},{2,0x2000}};
    CHECK(vs_instance_schedule_input(a,invalid,2)==VS_INVALID_ARGUMENT && memcmp(invalid,guard,sizeof guard)==0);
    events[0].buttons=0;events[1].buttons=0x1fff;
    for(unsigned stage=0;stage<2;++stage) {
        CHECK(vs_instance_advance(a,1024,&r)==VS_OK && r.consumed_ticks==1024 && !r.fault_kind);
        CHECK(vs_instance_read_memory(a,RESULT,report,sizeof report)==VS_OK);
        CHECK(vs_instance_copy_video_frame(a,pixels,sizeof pixels,&info)==VS_OK && info.frame_id==stage+1);
        uint8_t expected[]={0,0xcc,0xf1,2,(uint8_t)(stage?0xff:0xfb),0xff};
        if(wrong_report) expected[4]^=1U;
        const uint16_t expected_pixel=(uint16_t)((stage?0:0x03e0)+(wrong_pixel?1:0));
        if(memcmp(report,expected,sizeof expected)!=0 ||
           pixels[0]!=(uint8_t)(expected_pixel>>8) || pixels[1]!=(uint8_t)expected_pixel) {
            puts("{\"status\":\"smpc_expectation_mismatch\"}");return 0;
        }
    }
    CHECK(vs_instance_destroy(&a)==VS_OK);return 1;
}

static int profile6(void)
{
    vs_profile_info p;
    vs_graphics_profile_info g;
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2,&p)==VS_OK && strcmp(p.name,"direct-load-sh2-provisional")==0);
    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2,&g)==VS_OK && !g.audio_available &&
          g.interrupts_available && !g.hardware_timing_qualified);
    return 1;
}
static int profile6_state(void)
{
    /* Original guest: MOV #0x12,R0; MOV #0x34,R1; BRA over the skipped MOV; slot ADD #1,R1;
       skipped MOV #0x99,R2; SLEEP. The taken target skips the R2 write. */
    static const uint16_t guest[]={0xe012,0xe134,0xa001,0x7101,0xe299,0x001b};
    const uint32_t base=VS_DIRECT_LOAD_DEFAULT_ADDRESS;
    uint8_t image[sizeof guest];
    vs_instance *m=NULL;
    vs_cpu_state branch,slot,final,idle_state;
    vs_advance_result r,idle;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2,&m)==VS_OK);
    for(size_t i=0;i<sizeof guest/sizeof guest[0];++i) put16(image+2*i,guest[i]);
    CHECK(vs_instance_load_direct(m,image,sizeof image,base,base)==VS_OK);
    memset(&r,0xa5,sizeof r);
    CHECK(vs_instance_advance(m,3,&r)==VS_OK && r.consumed_ticks==3 && r.total_ticks==3 &&
          r.stop_reason==VS_ADVANCE_STOP_BUDGET_EXHAUSTED && r.fault_kind==VS_GUEST_FAULT_NONE);
    memset(&branch,0xa5,sizeof branch);
    CHECK(vs_instance_get_cpu_state(m,&branch)==VS_OK);
    CHECK(branch.registers[0]==0x12 && branch.registers[1]==0x34 && branch.pc==base+6 &&
          branch.delay_pending==1 && branch.delay_target==base+10);
    memset(&r,0xa5,sizeof r);
    CHECK(vs_instance_advance(m,1,&r)==VS_OK && r.consumed_ticks==1 && r.total_ticks==4 &&
          r.stop_reason==VS_ADVANCE_STOP_BUDGET_EXHAUSTED && r.fault_kind==VS_GUEST_FAULT_NONE);
    memset(&slot,0xa5,sizeof slot);
    CHECK(vs_instance_get_cpu_state(m,&slot)==VS_OK);
    CHECK(slot.registers[1]==0x35 && slot.pc==base+10 &&
          slot.delay_pending==0 && slot.delay_target==0);
    memset(&r,0xa5,sizeof r);
    CHECK(vs_instance_advance(m,8,&r)==VS_OK && r.consumed_ticks==1 && r.total_ticks==5 &&
          r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT && r.fault_kind==VS_GUEST_FAULT_NONE);
    memset(&final,0xa5,sizeof final);
    CHECK(vs_instance_get_cpu_state(m,&final)==VS_OK);
    CHECK(final.registers[1]==0x35 && final.registers[2]==0 &&
          final.registers[15]==VS_DIRECT_LOAD_STACK_TOP &&
          final.pc==base+12 && final.delay_pending==0);
    /* A waiting guest stays stopped: no ticks, same total, same stop reason. Seed a separate
       result so an incomplete write cannot inherit the previous call's fields. */
    memset(&idle,0xa5,sizeof idle);
    CHECK(vs_instance_advance(m,4,&idle)==VS_OK && idle.consumed_ticks==0 && idle.total_ticks==5 &&
          idle.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT && idle.fault_kind==VS_GUEST_FAULT_NONE);
    memset(&idle_state,0x5a,sizeof idle_state);
    CHECK(vs_instance_get_cpu_state(m,&idle_state)==VS_OK &&
          memcmp(idle_state.registers,final.registers,sizeof final.registers)==0 &&
          idle_state.pc==final.pc && idle_state.pr==final.pr && idle_state.sr==final.sr &&
          idle_state.gbr==final.gbr && idle_state.vbr==final.vbr &&
          idle_state.mach==final.mach && idle_state.macl==final.macl &&
          idle_state.delay_pending==final.delay_pending &&
          idle_state.delay_target==final.delay_target);
    CHECK(vs_instance_destroy(&m)==VS_OK);
    CHECK(printf("{\"schema_version\":1,\"status\":\"pass\",\"component\":\"profile6-public-state\","
           "\"pending\":{\"pc\":%" PRIu32 ",\"r0\":%" PRIu32 ",\"target\":%" PRIu32
           ",\"delay_pending\":%" PRIu32 "},\"slot\":{\"r1\":%" PRIu32 ",\"pc\":%" PRIu32
           ",\"delay_pending\":%" PRIu32 "},\"final\":{\"stop\":\"waiting_for_interrupt\","
           "\"ticks\":%" PRIu64 ",\"r1\":%" PRIu32 ",\"r2\":%" PRIu32 ",\"stack\":%" PRIu32 "}}\n",
           branch.pc,branch.registers[0],branch.delay_target,branch.delay_pending,
           slot.registers[1],slot.pc,slot.delay_pending,
           r.total_ticks,final.registers[1],final.registers[2],final.registers[15])>=0 &&
           fflush(stdout)==0);
    return 1;
}
static int profile6_interrupt_state(void)
{
    uint8_t image[1024];
    uint8_t counter_bytes[4];
    const uint32_t wake_tick=768U;
    uint64_t expected_sleep;
    size_t size;
    vs_instance *m=NULL;
    vs_advance_result r;
    vs_interrupt_work_info work;
    vs_cpu_state cpu;
    uint32_t count=0U, ticks=0U;
    unsigned step;

    size=interrupt_guest(image);
    CHECK(size<=sizeof image);
    expected_sleep=(uint64_t)wake_tick-((uint64_t)interrupt_sleep_word+1U);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2,&m)==VS_OK);
    CHECK(vs_instance_load_direct(m,image,size,BASE,BASE)==VS_OK);
    /* Advance one tick at a time (each call is far below the 4096 cap) until the
     * first HBlank wake has been accepted and the handler's RTE has restored SR 0. */
    for(step=0;step<1024U;++step) {
        CHECK(vs_instance_advance(m,1,&r)==VS_OK && r.fault_kind==VS_GUEST_FAULT_NONE);
        ticks=(uint32_t)r.total_ticks;
        CHECK(vs_instance_interrupt_work_get(m,&work)==VS_OK);
        CHECK(vs_instance_read_memory(m,RESULT,counter_bytes,sizeof counter_bytes)==VS_OK);
        count=((uint32_t)counter_bytes[0]<<24)|((uint32_t)counter_bytes[1]<<16)|
              ((uint32_t)counter_bytes[2]<<8)|(uint32_t)counter_bytes[3];
        CHECK(vs_instance_get_cpu_state(m,&cpu)==VS_OK);
        if(work.accepted[2]==1U && count==1U && cpu.sr==0U) break;
    }
    CHECK(work.accepted[2]==1U);
    CHECK(count==1U);
    CHECK(cpu.sr==0U);
    CHECK(work.last_line==0U);
    CHECK(work.sleep_ticks==expected_sleep);
    CHECK(expected_sleep==UINT64_C(754));
    CHECK(vs_instance_destroy(&m)==VS_OK);
    CHECK(printf("{\"schema_version\":1,\"component\":\"profile6-interrupt-state\","
           "\"status\":\"pass\",\"accepted_hblank\":%" PRIu64 ",\"handler_count\":%" PRIu32
           ",\"last_line\":%" PRIu32 ",\"last_tick_in_line\":%" PRIu32
           ",\"sleep_ticks\":%" PRIu64 ",\"expected_sleep_ticks\":%" PRIu64
           ",\"wake_tick\":%" PRIu32 ",\"ticks\":%" PRIu32 "}\n",
           work.accepted[2],count,work.last_line,work.last_tick_in_line,
           work.sleep_ticks,expected_sleep,wake_tick,ticks)>=0 && fflush(stdout)==0);
    return 1;
}

int main(int argc, char **argv)
{
    uint8_t image[65537];
    size_t size=0;
    FILE *fixture=NULL;
    int wrong=argc==3 && strcmp(argv[2],"--wrong-expectation")==0;
    int wrong_direct=argc==3 && strcmp(argv[2],"--wrong-diagnostic-expectation")==0;
    int wrong_smpc_report=argc==3 && strcmp(argv[2],"--wrong-smpc-report")==0;
    int wrong_smpc_pixel=argc==3 && strcmp(argv[2],"--wrong-smpc-pixel")==0;
    int no_smpc_input=argc==3 && strcmp(argv[2],"--no-smpc-input")==0;
    if (argc==2 && strcmp(argv[1],"--profile6-state")==0) return profile6_state()?0:1;
    if (argc==2 && strcmp(argv[1],"--profile6-interrupt-state")==0) return profile6_interrupt_state()?0:1;
    if (argc>=2) fixture=fopen(argv[1],"rb");
    if (fixture) {
        size=fread(image,1,sizeof(image),fixture);
        int failed=ferror(fixture); if (fclose(fixture)!=0) failed=1;
        if (failed) size=0;
    }
    if (!fixture || size!=308 || memcmp(image,"\xd1\x24\xd2\x25\xe0\x00\xe3\x00",8)!=0 ||
        !(argc==2 || wrong || wrong_direct || wrong_smpc_report || wrong_smpc_pixel || no_smpc_input)) {
        puts("{\"status\":\"fixture_input_failure\"}"); return 2;
    }
    int ok=smpc(wrong_smpc_report,wrong_smpc_pixel,no_smpc_input) && direct(wrong_direct) && shared() && profile6() && video(image,size,wrong);
    if (a) (void)vs_instance_destroy(&a);
    if (b) (void)vs_instance_destroy(&b);
    if (!ok) return 1;
    puts("{\"status\":\"pass\",\"direct_ticks\":19,\"direct_attempts\":19,\"shared_ticks\":20,\"shared_attempts\":27,\"scu_transfers\":1,\"media\":true,\"persistence_refusals\":true,\"isolation\":true,\"waiting\":true,\"video\":true,\"frame_id\":644,\"video_attempts\":659456,\"video_chunk_invariance\":true,\"video_refusals\":true,\"smpc\":true,\"smpc_press_release\":true}");
    return 0;
}
