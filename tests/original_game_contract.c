#define _POSIX_C_SOURCE 200809L
#include "virtuasaturn/core.h"
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FRAME_BYTES (320U*224U*2U)
#define READY_LIMIT UINT64_C(1048576)
#define STEP UINT64_C(65536)
static const char *failure="none";
#define REQUIRE(c,why) do { if(!(c)) { failure=why; goto done; } } while(0)
static uint32_t word(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static int advance(vs_instance *m,uint64_t *tick,uint64_t end,int split) {
    static const uint64_t chunks[]={1,17,997,4096,211}; size_t i=0;
    while(*tick<end) {
        uint64_t n=split?chunks[i++%5]:4096; vs_advance_result r;
        if(n>end-*tick)n=end-*tick;
        if(vs_instance_advance(m,n,&r)!=VS_OK||r.consumed_ticks!=n||r.fault_kind!=VS_GUEST_FAULT_NONE)return 0;
        *tick=r.total_ticks;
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
    vs_instance *m=NULL; uint64_t tick=0; uint8_t state[32],frame[FRAME_BYTES]; vs_video_frame_info info; int ok=0;
    REQUIRE(vs_instance_create(VS_PROFILE_DIRECT_LOAD,&m)==VS_OK,"create");
    REQUIRE(vs_instance_load_direct(m,image,size,0x06004000,0x06004000)==VS_OK,"load");
    while(tick<READY_LIMIT) {
        REQUIRE(advance(m,&tick,tick+4096,0),"guest_fault");
        REQUIRE(vs_instance_read_memory(m,0x06020000,state,sizeof state)==VS_OK,"memory");
        if(word(state)==0x56534739)break;
    }
    REQUIRE(word(state)==0x56534739,"ready_magic");
    REQUIRE(word(state+4)==1&&word(state+8)==1&&word(state+12)==0&&word(state+16)==0&&word(state+20)==0,"initial_semantics");
    REQUIRE(vs_instance_copy_video_frame(m,frame,sizeof frame,&info)==VS_OK,"frame");
    REQUIRE(pixels(frame,1,0,0,0,0),"initial_pixels");
    for(size_t i=0;i<sizeof schedule/sizeof schedule[0];i++) {
        const checkpoint *e=&schedule[i]; vs_input_event event={tick,e->buttons};
        REQUIRE(vs_instance_schedule_input(m,&event,1)==VS_OK,"input");
        REQUIRE(advance(m,&tick,tick+STEP,0),"guest_fault");
        REQUIRE(vs_instance_read_memory(m,0x06020000,state,sizeof state)==VS_OK,"memory");
        if(!(word(state+8)==e->cell&&word(state+12)==e->mask&&word(state+16)==e->count&&word(state+20)==e->won)) {
            fprintf(stderr,"checkpoint %zu %s\n",i,e->name); failure="game_semantics"; goto done;
        }
        REQUIRE(word(state+24)==(e->buttons&60)&&word(state+28)>0,"edge_history_counter");
        REQUIRE(vs_instance_copy_video_frame(m,frame,sizeof frame,&info)==VS_OK&&
                pixels(frame,e->cell,e->mask,e->count,e->won,0),"game_pixels");
    }
    ok=1;
done:
    vs_instance_destroy(&m); return ok;
}
int main(int argc,char **argv) {
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY]; struct stat st; int fd=-1,ok=0; size_t size=0;
    if(argc!=3||strcmp(argv[1],"--fixture")) { failure="arguments"; goto done; }
    fd=open(argv[2],O_RDONLY|O_NONBLOCK);
    if(fd<0||fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||(uint64_t)st.st_size>sizeof image) { failure="image_admission"; goto done; }
    size=(size_t)st.st_size;
    for(size_t n=0;n<size;) { ssize_t r=read(fd,image+n,size-n); if(r<=0) { failure="image_read"; goto done; } n+=(size_t)r; }
    { uint8_t extra; if(read(fd,&extra,1)!=0) {failure="image_changed";goto done;} }
    ok=run(image,size);
done:
    if(fd>=0)close(fd);
    printf("{\"schema_version\":1,\"component\":\"original-game\",\"status\":\"%s\",\"detail\":\"%s\"}\n",ok?"pass":"fail",failure);
    return ok?0:1;
}
