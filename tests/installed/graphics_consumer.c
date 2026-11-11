#define _POSIX_C_SOURCE 200809L
/* Compact public-only qualification. Literal oracles ported from this project's
 * vdp1_diagnostic_contract.c and original_graphics_game_contract.c. Local-use
 * fixture rights/provenance remain in their manifests; no generated oracle. */
#include "virtuasaturn/core.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define BYTES 143360
#define BASE 0x06004000
#define START 2097152U
#define STEP 524288U
#define CHECK(c,s) do { if(!(c)) { failure=s; goto done; } } while(0)
static const char *failure="none";
static int wrong_semantic,wrong_pixel,withheld,wrong_marker,wrong_composed;
static double now(void) {struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return -1;return (double)t.tv_sec+(double)t.tv_nsec/1e9;}
static uint32_t word(const uint8_t *p) {return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static unsigned pixel(const uint8_t *p,unsigned x,unsigned y) {unsigned i=2*(y*320+x);return (unsigned)p[i]<<8|p[i+1];}
static int load(const char *path,uint8_t *p,size_t *n) {
    FILE *f=fopen(path,"rb");if(!f)return 0;
    *n=fread(p,1,65536,f);int extra=fgetc(f),bad=ferror(f);fclose(f);
    return !bad&&extra==EOF&&*n&&!(*n&1);
}
static int unavailable(vs_instance *m) {
    uint8_t p[BYTES];vs_video_frame_info i,b;
    memset(p,0xa5,sizeof p);memset(&i,0x5a,sizeof i);memcpy(&b,&i,sizeof i);
    if(vs_instance_copy_video_frame(m,p,sizeof p,&i)!=VS_NOT_READY||memcmp(&i,&b,sizeof i))return 0;
    for(unsigned k=0;k<sizeof p;k++)if(p[k]!=0xa5)return 0;
    return 1;
}
static int advance(vs_instance *m,uint64_t *tick,uint64_t end,int split,int *overlap) {
    const unsigned chunks[]={1,17,997,4096,211};unsigned k=0;
    while(*tick<end) {
        uint64_t n=split?chunks[k++%5]:4096;vs_advance_result r;vs_graphics_work_info w;
        if(n>end-*tick)n=end-*tick;
        if(vs_instance_advance(m,n,&r)!=VS_OK||r.fault_kind||r.total_ticks<*tick||
           vs_instance_graphics_work_get(m,&w)!=VS_OK||w.last_device_units>n)return 0;
        if(overlap&&w.edsr==2&&w.drawing_surface==1) {
            uint8_t row[16];const uint8_t expected[]={0x83,0xe0,0x80,0x1f,0x80,0,0x80,0x1f,0x83,0xe0,0,0,0x80,0,0,0};
            if(vs_instance_read_memory(m,0x05c80c06,row,sizeof row)!=VS_OK||memcmp(row,expected,sizeof row))return 0;
            *overlap=1;
        }
        *tick=r.total_ticks;
        if(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT)return 1;
        if(r.consumed_ticks!=n)return 0;
    }return 1;
}
static int equal_frames(vs_instance *a,vs_instance *b,uint64_t id,uint8_t *p) {
    uint8_t q[BYTES];vs_video_frame_info i,j;
    return vs_instance_copy_video_frame(a,p,BYTES,&i)==VS_OK&&
        vs_instance_copy_video_frame(b,q,sizeof q,&j)==VS_OK&&i.width==320&&i.height==224&&
        i.row_stride_bytes==640&&i.frame_id==id&&j.width==i.width&&j.height==i.height&&
        j.row_stride_bytes==i.row_stride_bytes&&j.frame_id==id&&!memcmp(p,q,sizeof q);
}
static int diagnostic(const uint8_t *image,size_t size) {
    vs_instance *a=NULL,*b=NULL;int ok=0,overlap=0,other_overlap=0;uint64_t ta=0,tb=0;
    uint8_t report[22],p[BYTES];vs_graphics_work_info w;
    const uint8_t marker[]={0x56,0x53,0x44,0x31,0x42,0x41,0x53,0x45,0xf1,2,0xff,0xff,0xcc,0,0,0x1f,0,0,0,0};
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&a)==VS_OK&&
        vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&b)==VS_OK,"diagnostic_create");
    CHECK(vs_instance_load_direct(a,image,size,BASE,BASE)==VS_OK&&unavailable(a)&&
        advance(a,&ta,4096,0,NULL)&&ta==75,"diagnostic_baseline");
    CHECK(vs_instance_read_memory(a,0x06020200,report,sizeof marker)==VS_OK&&
        !memcmp(report,marker,sizeof marker)&&word(report)==(0x56534431U+(unsigned)wrong_marker)&&unavailable(a),"diagnostic_marker");
    CHECK(vs_instance_load_direct(a,image,size,BASE,0x06004230)==VS_OK&&
        vs_instance_load_direct(b,image,size,BASE,0x06004230)==VS_OK,"diagnostic_load");ta=tb=0;
    CHECK(advance(a,&ta,320000,0,&overlap)&&advance(b,&tb,320000,1,&other_overlap)&&ta==tb&&
        ta==269196&&overlap&&other_overlap,"diagnostic_overlap");
    CHECK(vs_instance_graphics_work_get(a,&w)==VS_OK&&w.job==VS_GRAPHICS_JOB_CHANGED&&
        w.total_device_units==202844&&w.composition_pixels==71680&&w.command_words==64&&
        w.source_reads==20&&w.drawing_writes==8&&w.erase_pixels==131072,"diagnostic_completion");
    CHECK(equal_frames(a,b,1,p),"diagnostic_partition");
    const unsigned end[]={0x1f,0x4210,0x4210,0x4210,0x4210};
    const unsigned row[]={0x3e0,0x1f,0,0x1f,0x3e0,0x4210,0,0x4210};
    for(unsigned k=0;k<5;k++)CHECK(pixel(p,3+k,2)==end[k],"diagnostic_border");
    for(unsigned k=0;k<8;k++)CHECK(pixel(p,3+k,3)==row[k],"diagnostic_composition");
    CHECK(pixel(p,4,2)==0x4210U+(unsigned)wrong_composed,"diagnostic_composition");
    CHECK(pixel(p,319,0)==0&&pixel(p,0,1)==0,"diagnostic_border");ok=1;
done:vs_instance_destroy(&a);vs_instance_destroy(&b);return ok;
}
static int pixels(const uint8_t *p,unsigned cell,unsigned mask,unsigned count,unsigned won) {
    const unsigned xs[]={32,96,160,224},widths[]={2,4,6,8,8,6,4,2};
    for(unsigned c=0;c<4;c++) {
        unsigned x=xs[c];
        if(pixel(p,x+1,140)!=(0x7c00U+(wrong_pixel&&c==0))||
           pixel(p,x+18,164)!=(c==cell?0x7fffU:0)||
           pixel(p,x+22,114)!=(c!=1&&!(mask&(1U<<c))?0x03ffU:0))return 0;
        for(unsigned y=0;y<16;y++)for(unsigned dx=0;dx<16;dx++)
            if(pixel(p,x+16+dx,160+y)!=(c==cell&&((dx>=4&&dx<=11)||(y>=4&&y<=11))?0x7fffU:0))return 0;
        for(unsigned y=0;y<8;y++)for(unsigned dx=0;dx<8;dx++)
            if(pixel(p,x+20+dx,112+y)!=(c!=1&&!(mask&(1U<<c))&&dx>=(8-widths[y])/2&&dx<(8+widths[y])/2?0x03ffU:0))return 0;
    }
    for(unsigned k=0;k<3;k++)if(pixel(p,138+16*k,34)!=(k<count?0x03e0U:0x0421U))return 0;
    return !pixel(p,0,0)&&!pixel(p,319,223)&&!pixel(p,63,64)&&!pixel(p,128,64)&&pixel(p,100,68)==(won?0x03e0U:0);
}
static int game(const uint8_t *image,size_t size) {
    /* Fixed absolute boundaries; expected cells/masks/counts are authored rules. */
    const unsigned buttons[]={36,0,8,0,40,0,40,0,16,0};
    const unsigned cells[]={1,0,0,1,1,2,2,3,3,1,1};
    const unsigned masks[]={0,1,1,1,1,5,5,13,13,0,0};
    const unsigned counts[]={0,1,1,1,1,2,2,3,3,0,0};
    const unsigned ids[]={1,2,2,3,3,4,4,5,5,6,6};
    vs_instance *a=NULL,*b=NULL;int ok=0;uint64_t ta=0,tb=0;uint8_t state[32],other[32],p[BYTES],initial[BYTES];
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&a)==VS_OK&&
        vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&b)==VS_OK,"game_create");
    CHECK(vs_instance_load_direct(a,image,size,BASE,BASE)==VS_OK&&
        vs_instance_load_direct(b,image,size,BASE,BASE)==VS_OK&&unavailable(a),"game_load");
    for(unsigned k=0;k<11;k++) {
        uint64_t end=START+(uint64_t)k*STEP;
        if(k) {
            vs_input_event e={end-STEP,withheld?0:buttons[k-1]};
            CHECK(vs_instance_schedule_input(a,&e,1)==VS_OK&&vs_instance_schedule_input(b,&e,1)==VS_OK,"input_boundary");
        }
        CHECK(advance(a,&ta,end,0,NULL)&&advance(b,&tb,end,1,NULL)&&ta==end&&tb==end,"game_advance");
        CHECK(vs_instance_read_memory(a,0x06020400,state,sizeof state)==VS_OK&&
            vs_instance_read_memory(b,0x06020400,other,sizeof other)==VS_OK&&!memcmp(state,other,sizeof state),"game_partition_state");
        CHECK(word(state)==0x56534747&&word(state+4)==1&&word(state+8)==cells[k]+(wrong_semantic&&k==0)&&
            word(state+12)==masks[k]&&word(state+16)==counts[k]&&word(state+20)==(k==7||k==8)&&
            word(state+24)==(k?buttons[k-1]&60:0)&&word(state+28)>0,"game_semantic");
        CHECK(equal_frames(a,b,ids[k],p),"game_partition_frame");
        CHECK(pixels(p,cells[k],masks[k],counts[k],k==7||k==8),"game_pixel");
        if(!k)memcpy(initial,p,sizeof p);
        if(k>=9)CHECK(!memcmp(initial,p,sizeof p),"replay_frame");
    }
    vs_advance_result r,before;memset(&r,0xa5,sizeof r);memcpy(&before,&r,sizeof r);
    CHECK(vs_instance_advance(a,4097,&r)==VS_LIMIT_EXCEEDED&&!memcmp(&r,&before,sizeof r)&&
        equal_frames(a,b,6,p),"refusal_retains");
    vs_input_event past={ta-1,32};CHECK(vs_instance_schedule_input(a,&past,1)==VS_INVALID_ARGUMENT,"past_input");
    CHECK(vs_instance_reset(a)==VS_OK&&unavailable(a)&&vs_instance_advance(a,1,&r)==VS_OK&&
        r.stop_reason==VS_ADVANCE_STOP_NO_IMAGE,"reset");ok=1;
done:vs_instance_destroy(&a);vs_instance_destroy(&b);return ok;
}
int main(int argc,char **argv) {
    const char *d=NULL,*g=NULL;uint8_t image[65536];size_t size;
    for(int k=1;k<argc;k++) {
        if(!strcmp(argv[k],"--diagnostic")&&k+1<argc)d=argv[++k];
        else if(!strcmp(argv[k],"--game")&&k+1<argc)g=argv[++k];
        else if(!strcmp(argv[k],"--wrong-semantic"))wrong_semantic=1;
        else if(!strcmp(argv[k],"--wrong-pixel"))wrong_pixel=1;
        else if(!strcmp(argv[k],"--withheld-input"))withheld=1;
        else if(!strcmp(argv[k],"--wrong-diagnostic-marker"))wrong_marker=1;
        else if(!strcmp(argv[k],"--wrong-diagnostic-pixel"))wrong_composed=1;
        else return 2;
    }
    if(!d||!g||!load(d,image,&size))return 2;
    double start=now();if(start<0)return 2;
    int ok=diagnostic(image,size);double diagnostic_seconds=now()-start,game_seconds=0;
    if(ok) {if(!load(g,image,&size))return 2;start=now();ok=game(image,size);game_seconds=now()-start;}
    if(diagnostic_seconds<0||game_seconds<0)return 2;
    printf("{\"schema_version\":1,\"component\":\"installed-graphics-public\",\"status\":\"%s\",\"detail\":\"%s\",\"checkpoints\":%u,\"full_frame_bytes\":143360,\"timing_seconds\":{\"diagnostic\":%.9f,\"game\":%.9f}}\n",ok?"pass":"fail",failure,ok?11:0,diagnostic_seconds,game_seconds);
    return ok?0:1;
}
