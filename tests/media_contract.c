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

int main(void)
{
    int copied=copied_path();
    int precedence=descriptor_precedence();
    (void)puts("TAP version 13\n1..2");
    (void)printf("%s 1 - copied authored media public path\n",copied?"ok":"not ok");
    (void)printf("%s 2 - complete layout precedes summed capacity\n",precedence?"ok":"not ok");
    return copied && precedence?0:1;
}
