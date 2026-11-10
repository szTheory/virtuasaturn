#include "virtuasaturn/core.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { (void)fprintf(stderr,"line %d: %s\n",__LINE__,#x); return 0; } } while (0)

static const uint8_t image[20]={0xd1,3,0xe2,7,0x21,0x22,0,0x1b,0,0,0,0,0,0,0,0,6,0,0,0};
static int ticket_equal(const vs_media_ticket *a,const vs_media_ticket *b)
{
    return !memcmp(a->media_id,b->media_id,16) && a->mount_generation==b->mount_generation &&
        a->request_id==b->request_id && a->first_sector==b->first_sector && a->sector_count==b->sector_count;
}
static int prepare(vs_instance **m,vs_profile_id profile,vs_media_ticket *ready,vs_media_ticket *pending)
{
    static const uint8_t direct[]={0xe0,7,0,0x1b};
    const vs_media_track track={0,8};
    const vs_media_descriptor d={VS_MEDIA_AUTHORED_BLOCKS,{0x41},&track,1};
    const vs_input_event input[]={{0,1},{4,5}};
    const vs_scu_transfer transfer={5,0x06000000,0x05c00000,4};
    vs_advance_result r;
    uint8_t bytes[2048];
    CHECK(vs_instance_create(profile,m)==VS_OK);
    if(profile==VS_PROFILE_DIRECT_DIAGNOSTIC) {
        CHECK(vs_instance_load(*m,direct,sizeof(direct),0,0)==VS_OK);
    } else {
        CHECK(vs_instance_load_shared(*m,image,sizeof(image),0,0)==VS_OK);
        CHECK(vs_instance_schedule_input(*m,input,2)==VS_OK);
        CHECK(vs_instance_schedule_scu_transfer(*m,&transfer)==VS_OK);
        CHECK(vs_instance_media_replace(*m,&d)==VS_OK);
        CHECK(vs_instance_media_request(*m,0,1,ready)==VS_OK);
        (void)memset(bytes,0x5a,sizeof(bytes));
        CHECK(vs_instance_media_supply(*m,ready,bytes,sizeof(bytes))==VS_OK);
        CHECK(vs_instance_media_request(*m,1,1,pending)==VS_OK);
    }
    CHECK(vs_instance_advance(*m,1,&r)==VS_OK && r.total_ticks==1);
    return 1;
}
static int continue_peers(vs_instance *a,vs_instance *b,vs_profile_id profile,
                          const vs_media_ticket *ar,const vs_media_ticket *ap,
                          const vs_media_ticket *br,const vs_media_ticket *bp)
{
    uint8_t aa[4096],bb[4096],bytes[2048];
    vs_advance_result ra,rb;
    vs_instance_state sa,sb;
    CHECK(vs_instance_get_state(a,&sa)==VS_OK && vs_instance_get_state(b,&sb)==VS_OK && sa.reset_generation==sb.reset_generation);
    if(profile==VS_PROFILE_SHARED_DIAGNOSTIC) {
        vs_media_info ai,bi;
        vs_media_ticket an,bn;
        size_t as=77,bs=77;
        CHECK(vs_instance_media_get(a,&ai)==VS_OK && vs_instance_media_get(b,&bi)==VS_OK);
        CHECK(ai.mounted==bi.mounted && ai.mounted && ai.track_count==bi.track_count && ai.track_count==1 &&
            ai.total_sectors==bi.total_sectors && ai.total_sectors==8 && ai.mount_generation==bi.mount_generation &&
            !memcmp(ai.media_id,bi.media_id,16));
        for(size_t i=0;i<4;++i) CHECK(ai.tracks[i].first_sector==bi.tracks[i].first_sector && ai.tracks[i].sector_count==bi.tracks[i].sector_count);
        CHECK(ticket_equal(ar,br) && ticket_equal(ap,bp));
        CHECK(vs_instance_media_read(a,ar,aa,sizeof(aa),&as)==VS_OK && vs_instance_media_read(b,br,bb,sizeof(bb),&bs)==VS_OK);
        CHECK(as==2048 && as==bs && !memcmp(aa,bb,as) && aa[0]==0x5a && aa[2047]==0x5a);
        (void)memset(bytes,0x6b,sizeof(bytes));
        CHECK(vs_instance_media_supply(a,ap,bytes,sizeof(bytes))==VS_OK && vs_instance_media_supply(b,bp,bytes,sizeof(bytes))==VS_OK);
        CHECK(vs_instance_media_read(a,ap,aa,sizeof(aa),&as)==VS_OK && vs_instance_media_read(b,bp,bb,sizeof(bb),&bs)==VS_OK);
        CHECK(as==2048 && as==bs && !memcmp(aa,bb,as) && aa[0]==0x6b && aa[2047]==0x6b);
        CHECK(vs_instance_media_request(a,2,1,&an)==VS_OK && vs_instance_media_request(b,2,1,&bn)==VS_OK && ticket_equal(&an,&bn) && an.request_id==3);
    }
    CHECK(vs_instance_advance(a,100,&ra)==VS_OK && vs_instance_advance(b,100,&rb)==VS_OK);
    CHECK(ra.requested_ticks==rb.requested_ticks && ra.consumed_ticks==rb.consumed_ticks && ra.total_ticks==rb.total_ticks &&
        ra.stop_reason==rb.stop_reason && ra.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT &&
        ra.fault_kind==rb.fault_kind && ra.fault_kind==VS_GUEST_FAULT_NONE &&
        ra.fault_pc==rb.fault_pc && ra.fault_opcode==rb.fault_opcode && ra.fault_address==rb.fault_address &&
        ra.fault_pc_valid==rb.fault_pc_valid && ra.fault_opcode_valid==rb.fault_opcode_valid && ra.fault_address_valid==rb.fault_address_valid &&
        ra.total_instructions==rb.total_instructions && ra.consumed_instructions==rb.consumed_instructions &&
        ra.consumed_scu_transfers==rb.consumed_scu_transfers && ra.fault_cpu==rb.fault_cpu && ra.fault_cpu_valid==rb.fault_cpu_valid);
    CHECK(ra.total_ticks==(profile==VS_PROFILE_SHARED_DIAGNOSTIC?6:2));
    CHECK(vs_instance_read_memory(a,0,aa,sizeof(aa))==VS_OK && vs_instance_read_memory(b,0,bb,sizeof(bb))==VS_OK && !memcmp(aa,bb,sizeof(aa)));
    if(profile==VS_PROFILE_SHARED_DIAGNOSTIC) {
        const uint32_t addresses[]={0x06000000,0x05c00000,0x01000000};
        const size_t sizes[]={256,256,4};
        CHECK(ra.total_instructions==8 && ra.consumed_scu_transfers==1);
        for(size_t i=0;i<3;++i) {
            CHECK(vs_instance_read_memory(a,addresses[i],aa,sizes[i])==VS_OK && vs_instance_read_memory(b,addresses[i],bb,sizes[i])==VS_OK);
            CHECK(!memcmp(aa,bb,sizes[i]));
        }
        CHECK(!memcmp(aa,(uint8_t[]){0,0,0,5},4));
        CHECK(vs_instance_read_memory(a,0x05c00000,aa,4)==VS_OK && !memcmp(aa,(uint8_t[]){0,0,0,7},4));
    }
    vs_video_capability_info video; vs_audio_capability_info audio;
    CHECK(vs_video_capability(profile,&video)==VS_OK && !video.available && !video.width && !video.height && video.format==VS_VIDEO_FORMAT_NONE);
    CHECK(vs_audio_capability(profile,&audio)==VS_OK && !audio.available && !audio.channels && !audio.cadence_numerator && !audio.cadence_denominator && audio.format==VS_AUDIO_FORMAT_NONE);
    return 1;
}
static int persistence(vs_profile_id profile)
{
    for(unsigned int operation=0;operation<4;++operation) {
        for(unsigned int variant=0;variant<9;++variant) {
            vs_instance *a=NULL,*b=NULL,*target;
            vs_media_ticket ar={0},ap={0},br={0},bp={0};
            uint8_t buffer[32],before[32],*data=buffer;
            size_t extent=32,size=789,*size_pointer=&size;
            vs_status expected=VS_UNSUPPORTED,status;
            CHECK(prepare(&a,profile,&ar,&ap) && prepare(&b,profile,&br,&bp));
            for(size_t i=0;i<sizeof(buffer);++i) buffer[i]=(uint8_t)(i*7+0x51);
            (void)memcpy(before,buffer,sizeof(buffer)); target=a;
            if(variant==1) { data=NULL; extent=0; }
            if(variant==2) extent=0;
            if(variant==3) extent=SIZE_MAX;
            if(variant==4) { data=NULL; extent=1; expected=VS_INVALID_ARGUMENT; }
            if(variant==5) { target=NULL; expected=VS_INVALID_ARGUMENT; }
            if(variant==6) { target=NULL; data=NULL; extent=0; expected=VS_INVALID_ARGUMENT; }
            if(variant>=7 && (operation==1 || operation==2)) {
                size_pointer=NULL; expected=VS_INVALID_ARGUMENT;
                if(variant==8) { data=NULL; extent=0; }
            }
            if(operation==0) status=vs_instance_backup_import(target,data,extent);
            else if(operation==1) status=vs_instance_backup_export(target,data,extent,size_pointer);
            else if(operation==2) status=vs_instance_snapshot_capture(target,data,extent,size_pointer);
            else status=vs_instance_snapshot_restore(target,data,extent);
            if(status!=expected) (void)fprintf(stderr,"profile %d operation %u variant %u status %d expected %d\n",profile,operation,variant,status,expected);
            CHECK(status==expected && size==789 && !memcmp(buffer,before,sizeof(buffer)));
            CHECK(continue_peers(a,b,profile,&ar,&ap,&br,&bp));
            CHECK(vs_instance_destroy(&a)==VS_OK && vs_instance_destroy(&b)==VS_OK);
        }
    }
    return 1;
}
int main(void)
{
    int direct=persistence(VS_PROFILE_DIRECT_DIAGNOSTIC);
    int shared=persistence(VS_PROFILE_SHARED_DIAGNOSTIC);
    (void)puts("TAP version 13\n1..2");
    (void)printf("%s 1 - direct persistence pointer and unsupported preservation\n",direct?"ok":"not ok");
    (void)printf("%s 2 - shared persistence preserves active media and guest continuation\n",shared?"ok":"not ok");
    return direct && shared?0:1;
}
