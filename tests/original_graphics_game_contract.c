#define _POSIX_C_SOURCE 200809L
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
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
static const char *capture_dir;
static uint64_t readiness_tick,consumed_ticks,requested_ticks;
static unsigned fault_kind,completed_checkpoints;
static int split_invariance;
static unsigned observed_jobs,partial_checks;
static uint64_t initial_device_units,initial_cpu_attempts;
static int lifecycle_pass,pending_input_pass;
static uint64_t final_device_units,final_cpu_attempts;
static int measure_main=1;
static uint64_t latest_input_tick,max_action_latency;
static uint64_t first_jobs[16];
typedef struct {
    uint64_t tick,input_tick;
    uint32_t buttons,words[8];
    vs_video_frame_info frame;
    vs_graphics_work_info work;
    int semantics,pixels,split;
} observation;
static observation observations[50];
static size_t observation_count;
static int controlled(const char *name) { return strcmp(control,name)==0; }
#define REQUIRE(c,why) do { if(!(c)) { failure=why; goto done; } } while(0)
static uint32_t word(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static int capture_file(int dir,const char *name) {
    struct stat st;
    int fd=openat(dir,name,O_WRONLY|O_CREAT|O_NONBLOCK|O_NOFOLLOW,0600);
    if(fd<0)return -1;
    if(fstat(fd,&st)||!S_ISREG(st.st_mode)||ftruncate(fd,0)) {close(fd);return -1;}
    return fd;
}
static int capture(const char *name,const uint8_t *frame,const observation *o) {
    if(!capture_dir)return 1;
    int dir=open(capture_dir,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
    if(dir<0)return 0;
    char filename[64];snprintf(filename,sizeof filename,"%s.rgb555",name);
    int fd=capture_file(dir,filename);
    if(fd<0){close(dir);return 0;}
    size_t n=0;
    while(n<FRAME_BYTES){ssize_t count=write(fd,frame+n,FRAME_BYTES-n);if(count<=0){close(fd);close(dir);return 0;}n+=(size_t)count;}
    if(close(fd)){close(dir);return 0;}
    snprintf(filename,sizeof filename,"%s.json",name);
    fd=capture_file(dir,filename);close(dir);
    if(fd<0)return 0;
    FILE *f=fdopen(fd,"w");if(!f){close(fd);return 0;}
    fprintf(f,"{\"schema_version\":1,\"fixture\":\"original-four-cell-graphics\","
        "\"origin\":\"public_copy_video_frame\",\"tick\":%" PRIu64 ",\"frame_id\":%" PRIu64 ","
        "\"width\":320,\"height\":224,\"stride\":640,\"bytes\":143360,\"words\":[",
        o->tick,o->frame.frame_id);
    for(unsigned k=0;k<8;k++)fprintf(f,"%s%u",k?",":"",o->words[k]);
    fputs("]}\n",f);int error=ferror(f);return fclose(f)==0&&!error;
}
static int advance(vs_instance *m,uint64_t *tick,uint64_t end,int split) {
    static const uint64_t chunks[]={1,17,997,4096,211}; size_t i=0;
    uint8_t before[FRAME_BYTES],after[FRAME_BYTES]; vs_video_frame_info bi,ai;
    vs_graphics_work_info work;
    while(*tick<end) {
        uint64_t n=split?chunks[i++%5]:4096; vs_advance_result r;
        if(n>end-*tick)n=end-*tick;
        int prior=vs_instance_copy_video_frame(m,before,sizeof before,&bi);
        if(!split&&measure_main)requested_ticks+=n;
        if(vs_instance_advance(m,n,&r)!=VS_OK)return 0;
        *tick=r.total_ticks;
        if(!split&&measure_main)consumed_ticks=*tick;
        fault_kind=(unsigned)r.fault_kind;
        if(r.consumed_ticks!=n||r.fault_kind!=VS_GUEST_FAULT_NONE) {
            fprintf(stderr,"advance fault kind=%u pc=%08x address=%08x tick=%" PRIu64 "\n",
                    (unsigned)r.fault_kind,r.fault_pc,r.fault_address,r.total_ticks);
            return 0;
        }
        if(vs_instance_graphics_work_get(m,&work)!=VS_OK || work.last_device_units>n ||
           work.last_cpu_attempts!=r.consumed_instructions || work.total_device_units>*tick ||
           work.total_cpu_attempts!=r.total_instructions || work.transaction_units>468992 ||
           work.composition_pixels>71680 || work.erase_pixels>71680)return 0;
        observed_jobs|=1U<<work.job;
        if(!split&&measure_main&&!first_jobs[work.job])first_jobs[work.job]=*tick;
        if(!split&&measure_main&&latest_input_tick&&work.job==VS_GRAPHICS_JOB_CHANGED&&
           vs_instance_copy_video_frame(m,after,sizeof after,&ai)==VS_OK&&prior==VS_OK&&ai.frame_id>bi.frame_id&&
           *tick-latest_input_tick>max_action_latency)max_action_latency=*tick-latest_input_tick;
        if(work.job==VS_GRAPHICS_JOB_FETCH || work.job==VS_GRAPHICS_JOB_READ ||
           work.job==VS_GRAPHICS_JOB_WRITE || work.job==VS_GRAPHICS_JOB_DRAWN ||
           work.job==VS_GRAPHICS_JOB_ERASE || work.job==VS_GRAPHICS_JOB_ERASED ||
           work.job==VS_GRAPHICS_JOB_COMPOSING) {
            int current=vs_instance_copy_video_frame(m,after,sizeof after,&ai);
            if(current!=prior || (current==VS_OK && (ai.frame_id!=bi.frame_id ||
               memcmp(before,after,sizeof before))))return 0;
            ++partial_checks;
        }
    } return 1;
}
static int pixels(const uint8_t *p,unsigned cell,unsigned mask,unsigned count,unsigned won,int wrong) {
    const unsigned xs[]={32,96,160,224};
    for(unsigned c=0;c<4;c++) {
        unsigned x=xs[c]; unsigned offsets[]={2*(140*320+x+1),2*(164*320+x+18),2*(114*320+x+22)};
        unsigned expected[]={0x7c00,c==cell?0x7fff:0, c!=1&&!(mask&(1U<<c))?0x03ff:0};
        for(unsigned k=0;k<3;k++)if(((unsigned)p[offsets[k]]<<8|p[offsets[k]+1])!=expected[k]+(wrong&&c==0&&k==0?1U:0U))return 0;
        for(unsigned y=0;y<16;y++)for(unsigned dx=0;dx<16;dx++) {
            unsigned o=2*((160+y)*320+x+16+dx);
            unsigned e=c==cell&&((dx>=4&&dx<=11)||(y>=4&&y<=11))?0x7fff:0;
            if(((unsigned)p[o]<<8|p[o+1])!=e)return 0;
        }
        for(unsigned y=0;y<8;y++)for(unsigned dx=0;dx<8;dx++) {
            const unsigned widths[]={2,4,6,8,8,6,4,2};unsigned w=widths[y];
            unsigned o=2*((112+y)*320+x+20+dx);
            unsigned e=c!=1&&!(mask&(1U<<c))&&dx>=(8-w)/2&&dx<(8+w)/2?0x03ff:0;
            if(((unsigned)p[o]<<8|p[o+1])!=e)return 0;
        }
    }
    for(unsigned k=0;k<3;k++) { unsigned o=2*(34*320+138+16*k); if(((unsigned)p[o]<<8|p[o+1])!=(k<count?0x03e0:0x0421))return 0; }
    const unsigned blank[]={0,2*(223*320+319),2*(64*320+63),2*(64*320+128)};
    for(size_t k=0;k<sizeof blank/sizeof blank[0];k++)if(p[blank[k]]||p[blank[k]+1])return 0;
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
static int unavailable(vs_instance *m) {
    uint8_t p[FRAME_BYTES];vs_video_frame_info i,b;
    memset(p,0xa5,sizeof p);memset(&i,0x5a,sizeof i);memcpy(&b,&i,sizeof i);
    if(vs_instance_copy_video_frame(m,p,sizeof p,&i)!=VS_NOT_READY||memcmp(&i,&b,sizeof i))return 0;
    for(size_t k=0;k<sizeof p;k++)if(p[k]!=0xa5)return 0;
    return 1;
}
static int lifecycle(const uint8_t *image,size_t size,const uint8_t *initial,const uint8_t *won) {
    vs_instance *m=NULL;uint64_t t=0;uint8_t p[FRAME_BYTES],state[32];
    vs_video_frame_info info;vs_graphics_work_info w;int ok=0;
    REQUIRE(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,&m)==VS_OK&&
        vs_instance_load_direct(m,image,size,0x06004000,0x06004000)==VS_OK&&unavailable(m),"lifecycle_load");
    /* Separate fixed timestamp, inside initial composition. Input remains held
     * through the next guest sample; host never waits for completion to set it. */
    REQUIRE(advance(m,&t,460000,0)&&vs_instance_graphics_work_get(m,&w)==VS_OK&&
        w.job==VS_GRAPHICS_JOB_COMPOSING&&unavailable(m),"pending_input_stage");
    vs_input_event event={460000,36};
    REQUIRE(vs_instance_schedule_input(m,&event,1)==VS_OK&&advance(m,&t,1048576,0)&&
        vs_instance_read_memory(m,0x06020400,state,sizeof state)==VS_OK&&
        word(state+8)==0&&word(state+12)==1&&word(state+16)==1&&
        vs_instance_copy_video_frame(m,p,sizeof p,&info)==VS_OK&&pixels(p,0,1,1,0,0),"pending_input_semantics");
    pending_input_pass=1;
    for(unsigned reset=0;reset<2;reset++) {
        REQUIRE(vs_instance_load_direct(m,image,size,0x06004000,0x06004000)==VS_OK,"lifecycle_reload");t=0;
        REQUIRE(advance(m,&t,INPUT_START,0)&&vs_instance_copy_video_frame(m,p,sizeof p,&info)==VS_OK&&
            info.frame_id==1&&!memcmp(p,initial,sizeof p),"lifecycle_initial");
        event=(vs_input_event){INPUT_START,36};
        REQUIRE(vs_instance_schedule_input(m,&event,1)==VS_OK&&advance(m,&t,INPUT_START+100000,0)&&
            vs_instance_graphics_work_get(m,&w)==VS_OK&&w.job==VS_GRAPHICS_JOB_COMPOSING,"lifecycle_pending");
        if(reset) {
            REQUIRE(vs_instance_reset(m)==VS_OK&&unavailable(m)&&
                vs_instance_graphics_work_get(m,&w)==VS_OK&&!w.total_device_units&&!w.total_cpu_attempts&&
                w.job==VS_GRAPHICS_JOB_IDLE,"reset_cancels");
        }
        REQUIRE(vs_instance_load_direct(m,image,size,0x06004000,0x06004000)==VS_OK&&unavailable(m)&&
            vs_instance_graphics_work_get(m,&w)==VS_OK&&!w.total_device_units&&!w.total_cpu_attempts,
            "reload_cancels");t=0;
        REQUIRE(advance(m,&t,INPUT_START,0)&&vs_instance_copy_video_frame(m,p,sizeof p,&info)==VS_OK&&
            info.frame_id==1&&!memcmp(p,initial,sizeof p),"reload_initial");
        const unsigned buttons[]={36,0,8,0,40,0,40};
        for(size_t k=0;k<sizeof buttons/sizeof buttons[0];k++) {
            event=(vs_input_event){INPUT_START+k*STEP,buttons[k]};
            REQUIRE(vs_instance_schedule_input(m,&event,1)==VS_OK&&
                advance(m,&t,INPUT_START+(k+1)*STEP,0),"reload_advance");
        }
        REQUIRE(vs_instance_read_memory(m,0x06020400,state,sizeof state)==VS_OK&&
            word(state+8)==3&&word(state+12)==13&&word(state+16)==3&&word(state+20)==1&&
            vs_instance_copy_video_frame(m,p,sizeof p,&info)==VS_OK&&info.frame_id==5&&
            !memcmp(p,won,sizeof p)&&pixels(p,3,13,3,1,0),"reload_ending");
    }
    lifecycle_pass=1;ok=1;
done:vs_instance_destroy(&m);return ok;
}
static int run(const uint8_t *image,size_t size) {
    vs_instance *m=NULL,*other=NULL; uint64_t tick=0,other_tick=0;
    uint8_t state[32],second_state[32],frame[FRAME_BYTES],second_frame[FRAME_BYTES],initial_frame[FRAME_BYTES],won_frame[FRAME_BYTES];
    vs_video_frame_info info,second_info; vs_video_capability_info capability;
    int ok=0; uint32_t previous_counter=0,previous_buttons=0;
    REQUIRE(vs_instance_create(controlled("unsupported-profile")?VS_PROFILE_DIRECT_DIAGNOSTIC:
            VS_PROFILE_DIRECT_LOAD_GRAPHICS,&m)==VS_OK,"create");
    REQUIRE(vs_instance_load_direct(m,image,size,0x06004000,0x06004000)==VS_OK,
        controlled("unsupported-profile")?"unsupported_profile":"load");
    if(controlled("unsupported-profile")) {
        REQUIRE(vs_instance_copy_video_frame(m,frame,sizeof frame,&info)==VS_OK,"unsupported_profile");
    }
    REQUIRE(unavailable(m),"before_first_not_ready");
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
    {vs_graphics_work_info w; REQUIRE(vs_instance_graphics_work_get(m,&w)==VS_OK,"ready_work");
     initial_device_units=w.total_device_units; initial_cpu_attempts=w.total_cpu_attempts;}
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
    REQUIRE(vs_instance_graphics_work_get(m,&initial->work)==VS_OK,"initial_work");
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
    REQUIRE(capture("initial",frame,initial),"capture_initial");
    uint64_t previous_id=info.frame_id;
    for(size_t i=0;i<sizeof schedule/sizeof schedule[0];i++) {
        const checkpoint *e=&schedule[i]; vs_input_event event={tick,controlled("no-input")?0:e->buttons};
        latest_input_tick=event.timestamp;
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
        const observation *previous=&observations[observation_count-2];
        int changed=previous->words[2]!=e->cell||previous->words[3]!=e->mask||
                    previous->words[4]!=e->count||previous->words[5]!=e->won||
                    ((e->buttons&16)&&!(previous->words[6]&16));
        /* Every changed visual state publishes once; stable polls never publish.
         * Start always redraws, including from an already initial state. */
        REQUIRE(info.frame_id==previous_id+(changed?1U:0U),"publication_identity");
        previous_id=info.frame_id;
        REQUIRE(vs_instance_graphics_work_get(m,&o->work)==VS_OK,"checkpoint_work");
        {vs_graphics_work_info second;
         REQUIRE(vs_instance_graphics_work_get(other,&second)==VS_OK&&
            second.total_cpu_attempts==o->work.total_cpu_attempts&&
            second.total_device_units==o->work.total_device_units&&second.job==o->work.job,
            "split_work");}
        o->frame=info; o->pixels=pixels(frame,e->cell,e->mask,e->count,e->won,0);
        REQUIRE(o->pixels,"game_pixels");
        REQUIRE(vs_instance_read_memory(other,0x06020400,second_state,sizeof second_state)==VS_OK&&
                memcmp(state,second_state,sizeof state)==0,"split_semantics");
        REQUIRE(vs_instance_copy_video_frame(other,second_frame,sizeof second_frame,&second_info)==VS_OK&&
                info.width==320&&info.height==224&&info.row_stride_bytes==640&&
                info.frame_id>0&&second_info.frame_id==info.frame_id&&
                memcmp(frame,second_frame,sizeof frame)==0,"split_full_frame");
        if(e->buttons&16) REQUIRE(memcmp(frame,initial_frame,sizeof frame)==0,"fresh_restart_raster");
        if(i==24)memcpy(won_frame,frame,sizeof frame);
        o->split=1; completed_checkpoints++;
        if(i==24)REQUIRE(capture("win",frame,o),"capture_win");
        if(i==28)REQUIRE(capture("replay",frame,o),"capture_replay");
    }
    final_device_units=observations[observation_count-1].work.total_device_units;
    final_cpu_attempts=observations[observation_count-1].work.total_cpu_attempts;
    measure_main=0;
    REQUIRE(lifecycle(image,size,initial_frame,won_frame),failure);
    split_invariance=1; ok=1;
done:
    vs_instance_destroy(&m); vs_instance_destroy(&other); return ok;
}
int main(int argc,char **argv) {
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY]; struct stat st; int fd=-1,ok=0; size_t size=0;
    if(argc<3||strcmp(argv[1],"--fixture")) { failure="arguments"; goto done; }
    for(int i=3;i<argc;i++) {
        if(!strcmp(argv[i],"--capture-dir")&&i+1<argc&&!capture_dir) {capture_dir=argv[++i];continue;}
        const char *options[]={"wrong-semantic","wrong-pixel","no-input","missing-frame","truncated-frame","malformed-frame","unsupported-profile"};
        int found=0;
        for(size_t k=0;k<sizeof options/sizeof options[0];k++)
            if(!strcmp(control,"none")&&strncmp(argv[i],"--",2)==0&&strcmp(argv[i]+2,options[k])==0) {control=options[k];found=1;}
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
           "\"completed_checkpoints\":%u,\"split_invariance\":%s,"
           "\"work\":{\"initial_cpu\":%" PRIu64 ",\"initial_units\":%" PRIu64 ","
           "\"final_cpu\":%" PRIu64 ",\"final_units\":%" PRIu64 ",\"jobs\":%u,\"partial_checks\":%u,"
           "\"max_action_latency\":%" PRIu64 ",\"first_erase\":%" PRIu64 ","
           "\"first_composition\":%" PRIu64 ",\"first_changed\":%" PRIu64 "},"
           "\"lifecycle_pass\":%s,\"pending_input_pass\":%s,\"observations\":[",
           ok?"pass":"fail",failure,controlled("unsupported-profile")?1U:4U,size,
           VS_BUILD_COMPILER_ID,VS_BUILD_COMPILER_VERSION,VS_BUILD_CONFIGURATION,control,
           readiness_tick,READY_LIMIT,INPUT_START,STEP,requested_ticks,consumed_ticks,fault_kind,
           completed_checkpoints,split_invariance?"true":"false",initial_cpu_attempts,initial_device_units,
           final_cpu_attempts,final_device_units,observed_jobs,partial_checks,max_action_latency,
           first_jobs[VS_GRAPHICS_JOB_ERASE],first_jobs[VS_GRAPHICS_JOB_COMPOSING],first_jobs[VS_GRAPHICS_JOB_CHANGED],
           lifecycle_pass?"true":"false",pending_input_pass?"true":"false");
    for(size_t i=0;i<observation_count;i++) {
        const observation *o=&observations[i];
        printf("%s{\"input_tick\":%" PRIu64 ",\"buttons\":%u,\"tick\":%" PRIu64 ",\"words\":[",i?",":"",o->input_tick,o->buttons,o->tick);
        for(size_t k=0;k<8;k++)printf("%s%u",k?",":"",o->words[k]);
        printf("],\"frame\":{\"width\":%u,\"height\":%u,\"stride\":%u,\"id\":%" PRIu64 "},"
               "\"cpu\":%" PRIu64 ",\"units\":%" PRIu64 ",\"job\":%u,"
               "\"semantic_pass\":%s,\"pixel_pass\":%s,\"split_pass\":%s}",
               o->frame.width,o->frame.height,o->frame.row_stride_bytes,o->frame.frame_id,
               o->work.total_cpu_attempts,o->work.total_device_units,(unsigned)o->work.job,
               o->semantics?"true":"false",o->pixels?"true":"false",o->split?"true":"false");
    }
    puts("]}");
    return ok?0:1;
}
