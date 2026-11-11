#define _POSIX_C_SOURCE 200809L
#include "virtuasaturn/core.h"
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef VS_BUILD_COMPILER_ID
#define VS_BUILD_COMPILER_ID "unspecified"
#define VS_BUILD_COMPILER_VERSION "unspecified"
#define VS_BUILD_CONFIGURATION "unspecified"
#endif

#define FRAME_BYTES (320U*224U*2U)
#define READY_LIMIT UINT64_C(2097152)
#define INPUT_START UINT64_C(2097152)
#define STEP UINT64_C(524288)
static const char *failure="none";
static const char *control="none";
static uint64_t readiness_tick,consumed_ticks,requested_ticks;
static unsigned fault_kind,completed_checkpoints;
static int split_invariance;
typedef struct {
    uint64_t tick,input_tick;
    uint32_t buttons,words[8];
    vs_video_frame_info frame;
    int semantics,pixels,split;
} observation;
static observation observations[50];
static size_t observation_count;
static int controlled(const char *name) { return strcmp(control,name)==0; }
#define REQUIRE(c,why) do { if(!(c)) { failure=why; goto done; } } while(0)
static uint32_t word(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static int advance(vs_instance *m,uint64_t *tick,uint64_t end,int split) {
    static const uint64_t chunks[]={1,17,997,4096,211}; size_t i=0;
    while(*tick<end) {
        uint64_t n=split?chunks[i++%5]:4096; vs_advance_result r;
        if(n>end-*tick)n=end-*tick;
        if(!split)requested_ticks+=n;
        if(vs_instance_advance(m,n,&r)!=VS_OK)return 0;
        *tick=r.total_ticks;
        if(!split)consumed_ticks=*tick;
        fault_kind=(unsigned)r.fault_kind;
        if(r.consumed_ticks!=n||r.fault_kind!=VS_GUEST_FAULT_NONE) {
            fprintf(stderr,"advance fault kind=%u pc=%08x address=%08x tick=%" PRIu64 "\n",
                    (unsigned)r.fault_kind,r.fault_pc,r.fault_address,r.total_ticks);
            return 0;
        }
    } return 1;
}
static int pixels(const uint8_t *p,unsigned cell,unsigned mask,unsigned count,unsigned won,int wrong) {
    const unsigned xs[]={32,96,160,224};
    for(unsigned c=0;c<4;c++) {
        unsigned x=xs[c]; unsigned offsets[]={2*(140*320+x+1),2*(164*320+x+18),2*(114*320+x+22)};
        unsigned expected[]={0x7c00,c==cell?0x7fff:0, c!=1&&!(mask&(1U<<c))?0x03ff:0};
        for(unsigned k=0;k<3;k++)if(((unsigned)p[offsets[k]]<<8|p[offsets[k]+1])!=expected[k]+(wrong&&c==0&&k==0?1U:0U))return 0;
    }
    for(unsigned k=0;k<3;k++) { unsigned o=2*(34*320+138+16*k); if(((unsigned)p[o]<<8|p[o+1])!=(k<count?0x03e0:0x0421))return 0; }
    unsigned o=2*(68*320+100); return ((unsigned)p[o]<<8|p[o+1])==(won?0x03e0:0);
}
typedef struct { uint32_t buttons,cell,mask,count,won; const char *name; } checkpoint;
/* Independently authored rules, not generated from guest symbols or observations. */
static const checkpoint schedule[]={
    {32,1,0,0,0,"wrong-cell A"},{32,1,0,0,0,"held A"},{0,1,0,0,0,"release"},
    {4,0,0,0,0,"left"},{4,0,0,0,0,"held left"},{0,0,0,0,0,"release"},
    {4,0,0,0,0,"left bound"},{0,0,0,0,0,"release"},
    {32,0,1,1,0,"first token"},{0,0,1,1,0,"release"},
    {32,0,1,1,0,"duplicate"},{0,0,1,1,0,"release"},
    {12,0,1,1,0,"opposing"},{0,0,1,1,0,"release"},
    {8,1,1,1,0,"right"},{8,1,1,1,0,"held right"},{0,1,1,1,0,"release"},
    {40,2,5,2,0,"move before collect"},{40,2,5,2,0,"hold combined"},{0,2,5,2,0,"release"},
    {8,3,5,2,0,"right endpoint"},{0,3,5,2,0,"release"},
    {8,3,5,2,0,"right bound"},{0,3,5,2,0,"release"},
    {32,3,13,3,1,"win"},{0,3,13,3,1,"release"},
    {36,3,13,3,1,"terminal move collect"},{0,3,13,3,1,"release"},
    {60,1,0,0,0,"Start priority after win"},{60,1,0,0,0,"held Start"},
    {0,1,0,0,0,"release"},{36,0,1,1,0,"left before A"},{0,0,1,1,0,"release"},
    {56,1,0,0,0,"Start priority before win"},{56,1,0,0,0,"held Start"},
    {0,1,0,0,0,"release"},{1,1,0,0,0,"ignored Up"},{0,1,0,0,0,"release"},
    {36,0,1,1,0,"replay first"},{0,0,1,1,0,"release"},
    {8,1,1,1,0,"replay move"},{0,1,1,1,0,"release"},
    {40,2,5,2,0,"replay second"},{0,2,5,2,0,"release"},
    {40,3,13,3,1,"replay won"},{0,3,13,3,1,"release"},
    {16,1,0,0,0,"fresh restart"},{16,1,0,0,0,"held fresh restart"},
    {0,1,0,0,0,"final release"}
};
static int run(const uint8_t *image,size_t size) {
    vs_instance *m=NULL,*other=NULL; uint64_t tick=0,other_tick=0;
    uint8_t state[32],second_state[32],frame[FRAME_BYTES],second_frame[FRAME_BYTES],initial_frame[FRAME_BYTES];
    vs_video_frame_info info,second_info; vs_video_capability_info capability;
    int ok=0; uint32_t previous_counter=0,previous_buttons=0;
    REQUIRE(vs_instance_create(controlled("unsupported-profile")?VS_PROFILE_DIRECT_DIAGNOSTIC:
            VS_PROFILE_DIRECT_LOAD_GRAPHICS,&m)==VS_OK,"create");
    REQUIRE(vs_instance_load_direct(m,image,size,0x06004000,0x06004000)==VS_OK,"load");
    if(controlled("missing-frame")) {
        /* Real not-ready public copy before guest VDP2 initialization. */
        REQUIRE(vs_instance_copy_video_frame(m,frame,sizeof frame,&info)==VS_OK,"frame_unavailable");
    }
    while(tick<READY_LIMIT) {
        REQUIRE(advance(m,&tick,tick+4096,0),"guest_fault");
        REQUIRE(vs_instance_read_memory(m,0x06020400,state,sizeof state)==VS_OK,"memory");
        if(word(state)==0x56534747)break;
    }
    REQUIRE(word(state)==0x56534747,"ready_magic");
    readiness_tick=tick;
    REQUIRE(tick<=INPUT_START&&advance(m,&tick,INPUT_START,0),"readiness_deadline");
    REQUIRE(vs_instance_read_memory(m,0x06020400,state,sizeof state)==VS_OK,"memory");
    observation *initial=&observations[observation_count++]; initial->tick=tick;
    for(size_t k=0;k<8;k++)initial->words[k]=word(state+4*k);
    initial->semantics=word(state+4)==1&&word(state+8)==(controlled("wrong-semantic")?2U:1U)&&
        word(state+12)==0&&word(state+16)==0&&word(state+20)==0&&word(state+24)==0;
    REQUIRE(initial->semantics,"initial_semantics");
    REQUIRE(vs_video_capability(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&capability)==VS_OK&&capability.available&&
            capability.format==VS_VIDEO_FORMAT_RGB555_BE&&capability.width==320&&capability.height==224,"frame_capability");
    REQUIRE(vs_instance_copy_video_frame(m,frame,controlled("truncated-frame")?sizeof frame-1:sizeof frame,&info)==VS_OK,"frame_capacity");
    if(controlled("malformed-frame"))info.row_stride_bytes=1; /* Observation-seam fault only. */
    REQUIRE(info.width==320&&info.height==224&&info.row_stride_bytes==640&&info.frame_id>0,"frame_geometry");
    initial->frame=info;
    initial->pixels=pixels(frame,1,0,0,0,controlled("wrong-pixel"));
    REQUIRE(initial->pixels,"initial_pixels");
    memcpy(initial_frame,frame,sizeof frame);
    REQUIRE(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&other)==VS_OK&&
            vs_instance_load_direct(other,image,size,0x06004000,0x06004000)==VS_OK&&
            advance(other,&other_tick,INPUT_START,1),"fresh_split_start");
    REQUIRE(vs_instance_read_memory(other,0x06020400,second_state,sizeof second_state)==VS_OK&&
            memcmp(state,second_state,sizeof state)==0&&
            vs_instance_copy_video_frame(other,second_frame,sizeof second_frame,&second_info)==VS_OK&&
            info.frame_id==second_info.frame_id&&memcmp(frame,second_frame,sizeof frame)==0,"initial_split_invariance");
    initial->split=1;
    for(size_t i=0;i<9;i++) {
        const checkpoint *e=&schedule[i]; vs_input_event event={tick,controlled("no-input")?0:e->buttons};
        REQUIRE(vs_instance_schedule_input(m,&event,1)==VS_OK,"input");
        REQUIRE(vs_instance_schedule_input(other,&event,1)==VS_OK,"split_input");
        REQUIRE(advance(m,&tick,tick+STEP,0),"guest_fault");
        REQUIRE(advance(other,&other_tick,tick,1),"split_guest_fault");
        REQUIRE(vs_instance_read_memory(m,0x06020400,state,sizeof state)==VS_OK,"memory");
        observation *o=&observations[observation_count++]; o->tick=tick; o->input_tick=event.timestamp; o->buttons=event.buttons;
        for(size_t k=0;k<8;k++)o->words[k]=word(state+4*k);
        o->semantics=word(state)==0x56534747&&word(state+4)==1&&word(state+8)==e->cell&&
            word(state+12)==e->mask&&word(state+16)==e->count&&word(state+20)==e->won;
        if(!o->semantics) {
            fprintf(stderr,"checkpoint %zu %s\n",i,e->name); failure="game_semantics"; goto done;
        }
        REQUIRE((controlled("no-input")||word(state+24)==(e->buttons&60))&&word(state+28)>0,"edge_history_counter");
        if((e->buttons&16)&&!(previous_buttons&16)) {
            REQUIRE(word(state+28)<previous_counter,"restart_counter_reset");
        } else if(i>0) REQUIRE(word(state+28)>previous_counter,"completed_samples_progress");
        previous_counter=word(state+28); previous_buttons=e->buttons;
        REQUIRE(vs_instance_copy_video_frame(m,frame,sizeof frame,&info)==VS_OK,"frame_capacity");
        o->frame=info; o->pixels=pixels(frame,e->cell,e->mask,e->count,e->won,0);
        REQUIRE(o->pixels,"game_pixels");
        REQUIRE(vs_instance_read_memory(other,0x06020400,second_state,sizeof second_state)==VS_OK&&
                memcmp(state,second_state,sizeof state)==0,"split_semantics");
        REQUIRE(vs_instance_copy_video_frame(other,second_frame,sizeof second_frame,&second_info)==VS_OK&&
                info.width==320&&info.height==224&&info.row_stride_bytes==640&&
                info.frame_id>0&&second_info.frame_id==info.frame_id&&
                memcmp(frame,second_frame,sizeof frame)==0,"split_full_frame");
        if(e->buttons&16) REQUIRE(memcmp(frame,initial_frame,sizeof frame)==0,"fresh_restart_raster");
        o->split=1; completed_checkpoints++;
    }
    split_invariance=1; ok=1;
done:
    vs_instance_destroy(&m); vs_instance_destroy(&other); return ok;
}
int main(int argc,char **argv) {
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY]; struct stat st; int fd=-1,ok=0; size_t size=0;
    if((argc!=3&&argc!=4)||strcmp(argv[1],"--fixture")) { failure="arguments"; goto done; }
    if(argc==4) {
        const char *options[]={"wrong-semantic","wrong-pixel","no-input","missing-frame","truncated-frame","malformed-frame","unsupported-profile"};
        int found=0;
        for(size_t k=0;k<sizeof options/sizeof options[0];k++)
            if(strncmp(argv[3],"--",2)==0&&strcmp(argv[3]+2,options[k])==0) {control=options[k];found=1;}
        if(!found) {failure="arguments";goto done;}
    }
    fd=open(argv[2],O_RDONLY|O_NONBLOCK);
    if(fd<0||fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||(uint64_t)st.st_size>sizeof image) { failure="image_admission"; goto done; }
    size=(size_t)st.st_size;
    for(size_t n=0;n<size;) { ssize_t r=read(fd,image+n,size-n); if(r<=0) { failure="image_read"; goto done; } n+=(size_t)r; }
    { uint8_t extra; if(read(fd,&extra,1)!=0) {failure="image_changed";goto done;} }
    ok=run(image,size);
done:
    if(fd>=0)close(fd);
    printf("{\"schema_version\":1,\"component\":\"original-four-cell-graphics\",\"status\":\"%s\",\"detail\":\"%s\","
           "\"profile\":%u,\"fixture\":\"original-four-cell-graphics/program.bin\",\"image_bytes\":%zu,"
           "\"build\":{\"compiler\":\"%s\",\"compiler_version\":\"%s\",\"configuration\":\"%s\"},"
           "\"control\":\"%s\",\"readiness_tick\":%" PRIu64 ",\"readiness_limit\":%" PRIu64 ","
           "\"input_start\":%" PRIu64 ",\"step_ticks\":%" PRIu64 ",\"per_call_limit\":4096,"
           "\"requested_ticks\":%" PRIu64 ",\"consumed_ticks\":%" PRIu64 ",\"fault_kind\":%u,"
           "\"completed_checkpoints\":%u,\"split_invariance\":%s,\"observations\":[",
           ok?"pass":"fail",failure,controlled("unsupported-profile")?1U:4U,size,
           VS_BUILD_COMPILER_ID,VS_BUILD_COMPILER_VERSION,VS_BUILD_CONFIGURATION,control,
           readiness_tick,READY_LIMIT,INPUT_START,STEP,requested_ticks,consumed_ticks,fault_kind,
           completed_checkpoints,split_invariance?"true":"false");
    for(size_t i=0;i<observation_count;i++) {
        const observation *o=&observations[i];
        printf("%s{\"input_tick\":%" PRIu64 ",\"buttons\":%u,\"tick\":%" PRIu64 ",\"words\":[",i?",":"",o->input_tick,o->buttons,o->tick);
        for(size_t k=0;k<8;k++)printf("%s%u",k?",":"",o->words[k]);
        printf("],\"frame\":{\"width\":%u,\"height\":%u,\"stride\":%u,\"id\":%" PRIu64 "},"
               "\"semantic_pass\":%s,\"pixel_pass\":%s,\"split_pass\":%s}",
               o->frame.width,o->frame.height,o->frame.row_stride_bytes,o->frame.frame_id,
               o->semantics?"true":"false",o->pixels?"true":"false",o->split?"true":"false");
    }
    puts("]}");
    return ok?0:1;
}
