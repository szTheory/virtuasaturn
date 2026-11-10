#include "virtuasaturn/core.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { (void)fprintf(stderr,"line %d: %s\n",__LINE__,#x); return 0; } } while (0)

/* Original test data, not copied media. Small unsigned operands avoid overflow. */
static void sectors(uint8_t *bytes, unsigned int first, unsigned int count)
{
    for (unsigned int s=0;s<count;++s)
        for (unsigned int i=0;i<2048;++i)
            bytes[s*2048+i]=(uint8_t)(((first+s)*17+i*3+0x5a)&255U);
}

static int copied_path(void)
{
    vs_instance *m=NULL,*peer=NULL;
    vs_media_track track={0,8};
    vs_media_descriptor descriptor={VS_MEDIA_AUTHORED_BLOCKS,{0x41},&track,1};
    vs_media_info info;
    vs_media_ticket first,next;
    vs_advance_result result;
    uint8_t response[4096],out[4100];
    size_t size=123;
    CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&m)==VS_OK);
    CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&peer)==VS_OK);
    CHECK(vs_instance_media_replace(m,&descriptor)==VS_OK);
    track.first_sector=100; descriptor.media_id[0]=0xff;
    CHECK(vs_instance_media_get(m,&info)==VS_OK && info.mounted==1);
    CHECK(info.media_id[0]==0x41 && info.tracks[0].first_sector==0 && info.total_sectors==8);
    CHECK(vs_instance_media_get(peer,&info)==VS_OK && info.mounted==0);
    CHECK(vs_instance_media_request(m,0,2,&first)==VS_OK);
    CHECK(first.request_id==1 && first.mount_generation==1 && first.sector_count==2);
    sectors(response,0,2);
    CHECK(vs_instance_media_supply(m,&first,response,sizeof(response))==VS_OK);
    (void)memset(response,0,sizeof(response));
    CHECK(vs_instance_media_request(m,2,1,&next)==VS_OK);
    for (unsigned int repeat=0;repeat<2;++repeat) {
        (void)memset(out,0xa5,sizeof(out)); size=123;
        CHECK(vs_instance_media_read(m,&first,out,sizeof(out),&size)==VS_OK && size==4096);
        CHECK(out[0]==0x5a && out[1]==0x5d && out[2]==0x60);
        CHECK(out[255]==0x57 && out[256]==0x5a && out[2047]==0x57);
        CHECK(out[2048]==0x6b && out[2049]==0x6e && out[4095]==0x68);
        CHECK(out[4096]==0xa5 && out[4099]==0xa5);
    }
    sectors(response,2,1);
    CHECK(vs_instance_media_supply(m,&next,response,2048)==VS_OK);
    CHECK(vs_instance_media_read(m,&next,out,sizeof(out),&size)==VS_OK && size==2048 && out[0]==0x7c);
    CHECK(vs_instance_advance(m,1,&result)==VS_OK && result.total_ticks==0 && result.stop_reason==VS_ADVANCE_STOP_NO_IMAGE);
    CHECK(vs_instance_destroy(&m)==VS_OK && vs_instance_destroy(&peer)==VS_OK);
    return 1;
}

static int descriptor_precedence(void)
{
    vs_instance *m=NULL;
    const vs_media_track tracks[]={{0,257},{300,0}};
    const vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{1},tracks,2};
    CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&m)==VS_OK);
    /* Full layout validation precedes the summed-total policy limit. */
    CHECK(vs_instance_media_replace(m,&d)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_destroy(&m)==VS_OK);
    return 1;
}

static const uint8_t running_image[20]={0xd1,3,0xe2,7,0x21,0x22,0,0x1b,0,0,0,0,0,0,0,0,6,0,0,0};

static int ticket_equal(const vs_media_ticket *a,const vs_media_ticket *b)
{
    return memcmp(a->media_id,b->media_id,16)==0 && a->mount_generation==b->mount_generation &&
        a->request_id==b->request_id && a->first_sector==b->first_sector && a->sector_count==b->sector_count;
}
static int info_equal(const vs_media_info *a,const vs_media_info *b)
{
    if (a->mounted!=b->mounted || memcmp(a->media_id,b->media_id,16) ||
        a->mount_generation!=b->mount_generation || a->track_count!=b->track_count || a->total_sectors!=b->total_sectors) return 0;
    for(size_t i=0;i<4;++i)
        if(a->tracks[i].first_sector!=b->tracks[i].first_sector || a->tracks[i].sector_count!=b->tracks[i].sector_count) return 0;
    return 1;
}
static int result_equal(const vs_advance_result *a,const vs_advance_result *b)
{
    return a->requested_ticks==b->requested_ticks && a->consumed_ticks==b->consumed_ticks &&
        a->total_ticks==b->total_ticks && a->stop_reason==b->stop_reason && a->fault_kind==b->fault_kind &&
        a->fault_pc==b->fault_pc && a->fault_opcode==b->fault_opcode && a->fault_address==b->fault_address &&
        a->fault_pc_valid==b->fault_pc_valid && a->fault_opcode_valid==b->fault_opcode_valid &&
        a->fault_address_valid==b->fault_address_valid && a->consumed_instructions==b->consumed_instructions &&
        a->total_instructions==b->total_instructions && a->consumed_scu_transfers==b->consumed_scu_transfers &&
        a->fault_cpu==b->fault_cpu && a->fault_cpu_valid==b->fault_cpu_valid;
}
static int running_prepare(vs_instance **m)
{
    const vs_input_event input[]={{0,1},{4,5}};
    const vs_scu_transfer transfer={5,0x06000000,0x05c00000,4};
    vs_advance_result r;
    CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,m)==VS_OK);
    CHECK(vs_instance_load_shared(*m,running_image,sizeof(running_image),0,0)==VS_OK);
    CHECK(vs_instance_schedule_input(*m,input,2)==VS_OK);
    CHECK(vs_instance_schedule_scu_transfer(*m,&transfer)==VS_OK);
    CHECK(vs_instance_advance(*m,1,&r)==VS_OK && r.total_ticks==1 && r.total_instructions==2);
    return 1;
}
static int guest_continuation(vs_instance *a,vs_instance *b)
{
    uint8_t aa[4096],bb[4096];
    const uint32_t addresses[]={0,0x06000000,0x05c00000,0x01000000};
    const size_t sizes[]={4096,256,256,4};
    vs_advance_result ra,rb;
    vs_video_capability_info v;
    vs_audio_capability_info s;
    CHECK(vs_instance_advance(a,100,&ra)==VS_OK && vs_instance_advance(b,100,&rb)==VS_OK);
    CHECK(result_equal(&ra,&rb) && ra.total_ticks==6 && ra.total_instructions==8 && ra.consumed_scu_transfers==1);
    for(size_t i=0;i<4;++i) {
        CHECK(vs_instance_read_memory(a,addresses[i],aa,sizes[i])==VS_OK);
        CHECK(vs_instance_read_memory(b,addresses[i],bb,sizes[i])==VS_OK && !memcmp(aa,bb,sizes[i]));
    }
    CHECK(!memcmp(aa,(uint8_t[]){0,0,0,5},4));
    CHECK(vs_instance_read_memory(a,0x05c00000,aa,4)==VS_OK && !memcmp(aa,(uint8_t[]){0,0,0,7},4));
    CHECK(vs_video_capability(VS_PROFILE_SHARED_DIAGNOSTIC,&v)==VS_OK && !v.available && !v.width && !v.height && v.format==VS_VIDEO_FORMAT_NONE);
    CHECK(vs_audio_capability(VS_PROFILE_SHARED_DIAGNOSTIC,&s)==VS_OK && !s.available && !s.channels && !s.cadence_numerator && !s.cadence_denominator && s.format==VS_AUDIO_FORMAT_NONE);
    return 1;
}
static int ready_and_pending(vs_instance *m,vs_media_ticket *ready,vs_media_ticket *pending)
{
    const vs_media_track tracks[]={{0,8},{16,8}};
    const vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{0x41,0x42},tracks,2};
    uint8_t bytes[2048];
    CHECK(vs_instance_media_replace(m,&d)==VS_OK);
    CHECK(vs_instance_media_request(m,0,1,ready)==VS_OK);
    sectors(bytes,0,1);
    CHECK(vs_instance_media_supply(m,ready,bytes,sizeof(bytes))==VS_OK);
    CHECK(vs_instance_media_request(m,1,1,pending)==VS_OK);
    return 1;
}
static int media_continuation(vs_instance *a,vs_instance *b,const vs_media_ticket *ar,
                              const vs_media_ticket *ap,const vs_media_ticket *br,const vs_media_ticket *bp)
{
    uint8_t bytes[2048],aa[2052],bb[2052];
    size_t as=0,bs=0;
    vs_media_info ai,bi;
    vs_media_ticket an,bn;
    CHECK(vs_instance_media_get(a,&ai)==VS_OK && vs_instance_media_get(b,&bi)==VS_OK && info_equal(&ai,&bi));
    CHECK(ticket_equal(ar,br) && ticket_equal(ap,bp)); /* Equal history, instance-local correlation. */
    CHECK(vs_instance_media_read(a,ar,aa,sizeof(aa),&as)==VS_OK && as==2048);
    CHECK(vs_instance_media_read(b,br,bb,sizeof(bb),&bs)==VS_OK && bs==as && !memcmp(aa,bb,as) && aa[0]==0x5a);
    sectors(bytes,1,1);
    CHECK(vs_instance_media_supply(a,ap,bytes,sizeof(bytes))==VS_OK && vs_instance_media_supply(b,bp,bytes,sizeof(bytes))==VS_OK);
    (void)memset(aa,0xa5,sizeof(aa)); (void)memset(bb,0xa5,sizeof(bb));
    CHECK(vs_instance_media_read(a,ap,aa,sizeof(aa),&as)==VS_OK && vs_instance_media_read(b,bp,bb,sizeof(bb),&bs)==VS_OK);
    CHECK(as==2048 && as==bs && !memcmp(aa,bb,sizeof(aa)) && aa[0]==0x6b && aa[2048]==0xa5);
    CHECK(vs_instance_media_request(a,2,1,&an)==VS_OK && vs_instance_media_request(b,2,1,&bn)==VS_OK && ticket_equal(&an,&bn) && an.request_id==ap->request_id+1);
    CHECK(guest_continuation(a,b));
    return 1;
}

/* Every case starts from fresh equal-history public instances with ready data,
 * a newer pending ticket, sampled input and a future input/SCU continuation. */
static int refusal_peers(void)
{
    for(unsigned int n=0;n<48;++n) {
        vs_instance *a=NULL,*b=NULL;
        vs_media_ticket ar,ap,br,bp,t,sentinel;
        vs_media_info info,info_sentinel;
        vs_media_track tracks[]={{0,8},{16,8}};
        vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{9},tracks,2};
        uint8_t bytes[2048],out[2052],guard[2052];
        size_t size=77;
        vs_status status=VS_OK,expected=VS_INVALID_ARGUMENT;
        CHECK(running_prepare(&a) && running_prepare(&b));
        CHECK(ready_and_pending(a,&ar,&ap) && ready_and_pending(b,&br,&bp));
        sectors(bytes,1,1);
        (void)memset(out,0xa5,sizeof(out)); (void)memcpy(guard,out,sizeof(out));
        sentinel=(vs_media_ticket){{0xa5},123,234,345,456}; t=sentinel;
        info_sentinel=(vs_media_info){1,{0xa5},123,4,234,{{1,2},{3,4},{5,6},{7,8}}}; info=info_sentinel;
        switch(n) {
        case 0: status=vs_instance_media_replace(a,NULL); break;
        case 1: d.tracks=NULL; d.kind=(vs_media_kind)99; status=vs_instance_media_replace(a,&d); break;
        case 2: d.kind=(vs_media_kind)0; d.track_count=0; status=vs_instance_media_replace(a,&d); expected=VS_UNSUPPORTED; break;
        case 3: d.kind=(vs_media_kind)99; status=vs_instance_media_replace(a,&d); expected=VS_UNSUPPORTED; break;
        case 4: d.track_count=0; status=vs_instance_media_replace(a,&d); break;
        case 5: d.track_count=SIZE_MAX; status=vs_instance_media_replace(a,&d); expected=VS_LIMIT_EXCEEDED; break;
        case 6: tracks[1].sector_count=0; status=vs_instance_media_replace(a,&d); break;
        case 7: tracks[1]=(vs_media_track){UINT64_MAX,1}; status=vs_instance_media_replace(a,&d); expected=VS_OVERFLOW; break;
        case 8: tracks[1].first_sector=7; status=vs_instance_media_replace(a,&d); break;
        case 9: tracks[0].first_sector=32; status=vs_instance_media_replace(a,&d); break;
        case 10: tracks[0].sector_count=257; tracks[1].first_sector=300; status=vs_instance_media_replace(a,&d); expected=VS_LIMIT_EXCEEDED; break;
        case 11: status=vs_instance_media_request(a,0,0,&t); break;
        case 12: status=vs_instance_media_request(a,0,5,&t); expected=VS_LIMIT_EXCEEDED; break;
        case 13: status=vs_instance_media_request(a,UINT64_MAX,1,&t); expected=VS_OVERFLOW; break;
        case 14: status=vs_instance_media_request(a,8,1,&t); break;
        case 15: status=vs_instance_media_request(a,7,2,&t); break;
        case 16: status=vs_instance_media_request(a,15,2,&t); break;
        case 17: status=vs_instance_media_request(a,23,2,&t); break;
        case 18: status=vs_instance_media_request(a,2,1,&t); expected=VS_LIMIT_EXCEEDED; break;
        case 19: status=vs_instance_media_request(a,2,1,NULL); break;
        case 20: status=vs_instance_media_supply(a,NULL,bytes,2048); break;
        case 21: status=vs_instance_media_supply(a,&ap,NULL,0); break;
        case 22: t=ap; t.media_id[15]^=1; status=vs_instance_media_supply(a,&t,bytes,2048); t=sentinel; break;
        case 23: t=ap; ++t.mount_generation; status=vs_instance_media_supply(a,&t,bytes,2048); t=sentinel; break;
        case 24: t=ap; ++t.request_id; status=vs_instance_media_supply(a,&t,bytes,2048); t=sentinel; break;
        case 25: t=ap; ++t.first_sector; status=vs_instance_media_supply(a,&t,bytes,2048); t=sentinel; break;
        case 26: t=ap; ++t.sector_count; status=vs_instance_media_supply(a,&t,bytes,2048); t=sentinel; break;
        case 27: status=vs_instance_media_supply(a,&ap,bytes,2047); break;
        case 28: status=vs_instance_media_supply(a,&ap,bytes,2049); break;
        case 29: status=vs_instance_media_supply(a,&ap,bytes,SIZE_MAX); break;
        case 30: status=vs_instance_media_supply(a,&ar,bytes,2048); break;
        case 31: status=vs_instance_media_read(a,&ar,out,2047,&size); expected=VS_LIMIT_EXCEEDED; break;
        case 32: status=vs_instance_media_read(a,&ap,out,2052,&size); break;
        case 33: t=ar; t.media_id[0]^=1; status=vs_instance_media_read(a,&t,out,2052,&size); t=sentinel; break;
        case 34: t=ar; ++t.mount_generation; status=vs_instance_media_read(a,&t,out,2052,&size); t=sentinel; break;
        case 35: t=ar; ++t.request_id; status=vs_instance_media_read(a,&t,out,2052,&size); t=sentinel; break;
        case 36: t=ar; ++t.first_sector; status=vs_instance_media_read(a,&t,out,2052,&size); t=sentinel; break;
        case 37: t=ar; ++t.sector_count; status=vs_instance_media_read(a,&t,out,2052,&size); t=sentinel; break;
        case 38: status=vs_instance_media_read(a,NULL,out,2052,&size); break;
        case 39: status=vs_instance_media_read(a,&ar,NULL,0,&size); break;
        case 40: status=vs_instance_media_read(a,&ar,out,2052,NULL); break;
        case 41: status=vs_instance_media_get(a,NULL); break;
        case 42: status=vs_instance_media_get(NULL,&info); break;
        case 43: status=vs_instance_media_eject(NULL); break;
        case 44: status=vs_instance_load_shared(a,running_image,19,0,0); break;
        case 45: status=vs_instance_load(a,running_image,sizeof(running_image),0,0); expected=VS_UNSUPPORTED; break;
        case 46: status=vs_instance_media_request(NULL,0,1,&t); break;
        case 47: status=vs_instance_media_read(NULL,&ar,out,2052,&size); break;
        }
        if(status!=expected) (void)fprintf(stderr,"refusal case %u status %d expected %d\n",n,status,expected);
        CHECK(status==expected && size==77 && !memcmp(out,guard,sizeof(out)) && ticket_equal(&t,&sentinel) && info_equal(&info,&info_sentinel));
        CHECK(media_continuation(a,b,&ar,&ap,&br,&bp));
        CHECK(vs_instance_destroy(&a)==VS_OK && vs_instance_destroy(&b)==VS_OK);
    }
    return 1;
}

static int layout_and_missing(void)
{
    vs_instance *m=NULL,*direct=NULL;
    vs_media_track tracks[]={{10,64},{74,64},{200,64},{UINT64_MAX-64,64}};
    vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{3},tracks,4};
    vs_media_ticket ticket={{0},0,0,0,0},old;
    vs_media_info info;
    uint8_t bytes[8192],out[8193]; size_t size=99;
    CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&m)==VS_OK);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC,&direct)==VS_OK);
    CHECK(vs_instance_media_request(m,0,0,&ticket)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_media_request(m,0,5,&ticket)==VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_media_request(m,UINT64_MAX,1,&ticket)==VS_OVERFLOW);
    CHECK(vs_instance_media_request(m,0,1,&ticket)==VS_NOT_READY);
    CHECK(vs_instance_media_supply(m,&ticket,bytes,0)==VS_NOT_READY);
    CHECK(vs_instance_media_read(m,&ticket,out,0,&size)==VS_NOT_READY && size==99 && ticket.request_id==0);
    CHECK(vs_instance_media_replace(direct,NULL)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_media_replace(direct,&d)==VS_UNSUPPORTED);
    d.tracks=NULL; CHECK(vs_instance_media_replace(direct,&d)==VS_INVALID_ARGUMENT); d.tracks=tracks;
    CHECK(vs_instance_media_eject(direct)==VS_UNSUPPORTED);
    CHECK(vs_instance_media_get(direct,NULL)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_media_get(direct,&info)==VS_UNSUPPORTED);
    CHECK(vs_instance_media_request(direct,0,0,&ticket)==VS_UNSUPPORTED);
    CHECK(vs_instance_media_request(direct,0,0,NULL)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_media_supply(direct,&ticket,NULL,0)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_media_supply(direct,&ticket,bytes,SIZE_MAX)==VS_UNSUPPORTED);
    CHECK(vs_instance_media_read(direct,&ticket,NULL,0,&size)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_media_read(direct,&ticket,out,0,&size)==VS_UNSUPPORTED && size==99);
    CHECK(vs_instance_media_replace(m,&d)==VS_OK);
    CHECK(vs_instance_media_get(m,&info)==VS_OK && info.track_count==4 && info.total_sectors==256);
    CHECK(vs_instance_media_request(m,9,1,&ticket)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_media_request(m,73,2,&ticket)==VS_INVALID_ARGUMENT); /* Adjacent crossing. */
    CHECK(vs_instance_media_request(m,138,1,&ticket)==VS_INVALID_ARGUMENT); /* Gap. */
    CHECK(vs_instance_media_request(m,UINT64_MAX-4,4,&ticket)==VS_OK);
    (void)memset(bytes,0x42,sizeof(bytes)); (void)memset(out,0xa5,sizeof(out));
    CHECK(vs_instance_media_supply(m,&ticket,bytes,sizeof(bytes))==VS_OK);
    CHECK(vs_instance_media_supply(m,&ticket,bytes,sizeof(bytes))==VS_NOT_READY);
    CHECK(vs_instance_media_read(m,&ticket,out,sizeof(out),&size)==VS_OK && size==8192 && out[0]==0x42 && out[8191]==0x42 && out[8192]==0xa5);
    old=ticket;
    CHECK(vs_instance_media_request(m,10,1,&ticket)==VS_OK && ticket.request_id==old.request_id+1);
    CHECK(vs_instance_media_read(m,&old,out,SIZE_MAX,&size)==VS_OK && size==8192);
    CHECK(vs_instance_destroy(&m)==VS_OK && vs_instance_destroy(&direct)==VS_OK);
    return 1;
}

static int missing_peers(void)
{
    for(unsigned int mode=0;mode<3;++mode) {
        vs_instance *a=NULL,*b=NULL;
        vs_media_ticket ar={{0},0,0,0,0},ap=ar,br=ar,bp=ar,t={{0xa5},11,22,33,44};
        const vs_media_ticket sentinel=t;
        const vs_media_track tracks[]={{0,8},{16,8}};
        const vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{0x41,0x42},tracks,2};
        uint8_t bytes[2048],out[2048]; size_t size=77;
        CHECK(running_prepare(&a) && running_prepare(&b));
        sectors(bytes,0,1); (void)memset(out,0xa5,sizeof(out));
        if(mode!=0) CHECK(vs_instance_media_replace(a,&d)==VS_OK && vs_instance_media_replace(b,&d)==VS_OK);
        if(mode==1) {
            CHECK(vs_instance_media_request(a,0,1,&ar)==VS_OK && vs_instance_media_request(b,0,1,&br)==VS_OK);
            CHECK(vs_instance_media_supply(a,&ar,bytes,sizeof(bytes))==VS_OK && vs_instance_media_supply(b,&br,bytes,sizeof(bytes))==VS_OK);
            CHECK(vs_instance_media_supply(a,&ar,bytes,sizeof(bytes))==VS_NOT_READY);
        } else if(mode==0) {
            CHECK(vs_instance_media_request(a,0,1,&t)==VS_NOT_READY && ticket_equal(&t,&sentinel));
            CHECK(vs_instance_media_replace(a,&d)==VS_OK && vs_instance_media_replace(b,&d)==VS_OK);
        } else {
            CHECK(vs_instance_media_read(a,&ar,out,sizeof(out),&size)==VS_NOT_READY && size==77);
            for(size_t i=0;i<sizeof(out);++i) CHECK(out[i]==0xa5);
        }
        if(mode!=1) {
            CHECK(vs_instance_media_request(a,0,1,&ar)==VS_OK && vs_instance_media_request(b,0,1,&br)==VS_OK);
            CHECK(vs_instance_media_supply(a,&ar,bytes,sizeof(bytes))==VS_OK && vs_instance_media_supply(b,&br,bytes,sizeof(bytes))==VS_OK);
        }
        CHECK(vs_instance_media_request(a,1,1,&ap)==VS_OK && vs_instance_media_request(b,1,1,&bp)==VS_OK);
        CHECK(media_continuation(a,b,&ar,&ap,&br,&bp));
        CHECK(vs_instance_destroy(&a)==VS_OK && vs_instance_destroy(&b)==VS_OK);
    }
    return 1;
}

static int lifecycle(void)
{
    for(unsigned int route=0;route<4;++route) {
        vs_instance *a=NULL,*b=NULL;
        vs_media_ticket ar,ap,br,bp,new_ticket;
        vs_media_info before,after;
        const vs_media_track tracks[]={{0,8},{16,8}};
        const vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{0x41,0x42},tracks,2};
        uint8_t bytes[2048],out[2048]; size_t size=79;
        vs_advance_result r;
        CHECK(running_prepare(&a) && running_prepare(&b));
        CHECK(ready_and_pending(a,&ar,&ap) && ready_and_pending(b,&br,&bp));
        CHECK(vs_instance_media_get(a,&before)==VS_OK);
        if(route==0) CHECK(vs_instance_reset(a)==VS_OK);
        if(route==1) CHECK(vs_instance_load_shared(a,running_image,sizeof(running_image),0,0)==VS_OK);
        if(route==2) CHECK(vs_instance_media_eject(a)==VS_OK);
        if(route==3) CHECK(vs_instance_media_replace(a,&d)==VS_OK);
        CHECK(vs_instance_media_get(a,&after)==VS_OK);
        if(route<2) CHECK(info_equal(&before,&after));
        else CHECK(after.mount_generation==before.mount_generation+1);
        sectors(bytes,1,1); (void)memset(out,0xa5,sizeof(out));
        CHECK(vs_instance_media_supply(a,&ap,bytes,sizeof(bytes))==VS_NOT_READY);
        CHECK(vs_instance_media_read(a,&ar,out,sizeof(out),&size)==VS_NOT_READY && size==79);
        for(size_t i=0;i<sizeof(out);++i) CHECK(out[i]==0xa5);
        if(route==2) {
            CHECK(!after.mounted && !after.track_count && !after.total_sectors);
            for(size_t i=0;i<16;++i) CHECK(after.media_id[i]==0);
            for(size_t i=0;i<4;++i) CHECK(!after.tracks[i].first_sector && !after.tracks[i].sector_count);
            CHECK(vs_instance_media_eject(a)==VS_OK);
            CHECK(vs_instance_media_get(a,&before)==VS_OK && info_equal(&before,&after));
            CHECK(vs_instance_media_replace(a,&d)==VS_OK);
        }
        CHECK(vs_instance_media_request(a,1,1,&new_ticket)==VS_OK && new_ticket.request_id==ap.request_id+1);
        CHECK(vs_instance_media_supply(a,&ap,bytes,sizeof(bytes))==VS_INVALID_ARGUMENT);
        CHECK(vs_instance_media_supply(a,&new_ticket,bytes,sizeof(bytes))==VS_OK);
        CHECK(vs_instance_media_read(a,&ar,out,sizeof(out),&size)==VS_INVALID_ARGUMENT && size==79);
        if(route>=2) CHECK(guest_continuation(a,b));
        else {
            CHECK(vs_instance_advance(a,100,&r)==VS_OK && r.consumed_scu_transfers==0);
            CHECK(r.total_ticks==(route==0?0:4) && r.total_instructions==(route==0?0:8));
            CHECK(vs_instance_read_memory(a,0x01000000,out,4)==VS_OK && !memcmp(out,(uint8_t[]){0,0,0,0},4));
        }
        CHECK(vs_instance_destroy(&a)==VS_OK && vs_instance_destroy(&b)==VS_OK);
    }
    return 1;
}

int main(void)
{
    int copied=copied_path();
    int precedence=descriptor_precedence();
    int refusals=refusal_peers(),bounds=layout_and_missing(),life=lifecycle(),missing=missing_peers();
    (void)puts("TAP version 13\n1..6");
    (void)printf("%s 1 - copied authored media public path\n",copied?"ok":"not ok");
    (void)printf("%s 2 - complete layout precedes summed capacity\n",precedence?"ok":"not ok");
    (void)printf("%s 3 - refusal sentinels and matched active continuation\n",refusals?"ok":"not ok");
    (void)printf("%s 4 - exact layout bounds missing and unsupported precedence\n",bounds?"ok":"not ok");
    (void)printf("%s 5 - lifecycle invalidates work and retains specified state\n",life?"ok":"not ok");
    (void)printf("%s 6 - not-ready refusals preserve active peer continuation\n",missing?"ok":"not ok");
    return copied && precedence && refusals && bounds && life && missing?0:1;
}
