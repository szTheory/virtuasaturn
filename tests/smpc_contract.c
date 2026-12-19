#include "../src/core.c"
#include "../src/onchip.c"
#include "../src/vdp2.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"smpc_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)
#define RESULT UINT32_C(0x06020000)
#define FRAME_BYTES (320U*224U*2U)

/* Independent literal instruction seam, without GNU tools or host state writes. */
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
static size_t literal_guest(uint8_t *image) {
    cursor=literal_count=0;
    const uint32_t offsets[]={0,0xe,0x10,0x12,0x20,0x28,0x3c,0x70,0x72,0x74,0x76,0x78,0x7c,0xf8};
    const uint32_t values[]={0x8000,0,0x44ef,0xffff,0x101,0x32,0,0,0,0,0,0x10000,0x10000,1};
    for(size_t i=0;i<14;++i) store(0x05f80000U+offsets[i],values[i],(i==11||i==12)?2:1);
    store(0x20100063,1,0); store(0x20100001,0,0);
    store(0x20100003,0xca,0); store(0x20100005,0xf0,0); store(0x2010001f,0x10,0);
    const uint32_t regs[]={0x63,0x61,0x21,0x23,0x25,0x27};
    for(size_t i=0;i<6;++i) {
        literal(1,0x20100000U+regs[i]); emit(0x6010); /* MOV.B @R1,R0 */
        literal(1,RESULT+(uint32_t)i); emit(0x2100);
    }
    /* Signed byte load of OREG2: FF becomes -1. Pressed A gives FB. */
    emit(0xe2ff); literal(1,0x20100025); emit(0x6010); emit(0x3020);
    emit(0x8902); /* released skips green write */
    literal(1,0x05e00000); literal(0,0x03e0); emit(0x2101);
    emit(0xaffe); emit(0x0009);
    if(cursor&1U) emit(0x0009);
    for(size_t i=0;i<literal_count;++i) {
        size_t target=cursor;
        words[loads[i]]|=(uint16_t)(((BASE+(uint32_t)(target*2))-((BASE+(uint32_t)(loads[i]*2)+4)&~3U))/4);
        emit((uint16_t)(literals[i]>>16)); emit((uint16_t)literals[i]);
    }
    for(size_t i=0;i<cursor;++i) { image[2*i]=(uint8_t)(words[i]>>8); image[2*i+1]=(uint8_t)words[i]; }
    return cursor*2;
}
static int run_literal(uint32_t buttons) {
    uint8_t image[1024], report[6], frame[FRAME_BYTES]; vs_video_frame_info info;
    const size_t size=literal_guest(image); vs_instance *machine=NULL; vs_advance_result result;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD,&machine)==VS_OK);
    CHECK(vs_instance_load_direct(machine,image,size,BASE,BASE)==VS_OK);
    vs_input_event event={0,buttons};
    CHECK(vs_instance_schedule_input(machine,&event,1)==VS_OK);
    CHECK(vs_instance_advance(machine,1024,&result)==VS_OK);
    CHECK(result.consumed_ticks==1024 && result.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_read_memory(machine,RESULT,report,sizeof report)==VS_OK);
    CHECK(report[0]==0 && report[1]==0xcc && report[2]==0xf1 && report[3]==2);
    CHECK(report[4]==(buttons?0xfb:0xff) && report[5]==0xff);
    CHECK(vs_instance_copy_video_frame(machine,frame,sizeof frame,&info)==VS_OK);
    CHECK(frame[0]==(buttons?3:0) && frame[1]==(buttons?0xe0:0));
    vs_instance_destroy(&machine); return 1;
}
static int issue(vs_instance *m) {
    return write_guest_data_ex(m,0x20100063,1,1,NULL) && write_guest_data_ex(m,0x20100001,1,0,NULL) &&
           write_guest_data_ex(m,0x20100003,1,0xca,NULL) && write_guest_data_ex(m,0x20100005,1,0xf0,NULL) &&
           write_guest_data_ex(m,0x2010001f,1,0x10,NULL);
}
static int access_refusals(void) {
    vs_instance *m=NULL,*before=malloc(sizeof *before); CHECK(before!=NULL);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD,&m)==VS_OK);
    const uint32_t addresses[]={0x00100063,0x20100000,0x20100002,0x20100007,0x20100021,0x20100061,0x201000ff};
    for(size_t i=0;i<sizeof addresses/sizeof addresses[0];++i) {
        *before=*m; CHECK(!write_guest_data_ex(m,addresses[i],1,1,NULL)); CHECK(memcmp(before,m,sizeof *m)==0);
    }
    const uint32_t rejected[][3]={{0x20100063,2,1},{0x20100060,4,1},{0x20100063,1,3},
        {0x2010001f,1,0x10},{0x20100003,1,0xca}};
    for(size_t i=0;i<sizeof rejected/sizeof rejected[0];++i) {
        *before=*m; CHECK(!write_guest_data_ex(m,rejected[i][0],rejected[i][1],rejected[i][2],NULL));
        CHECK(memcmp(before,m,sizeof *m)==0);
    }
    CHECK(write_guest_data_ex(m,0x20100063,1,1,NULL));
    const uint32_t unsupported[][2]={{0x20100001,0x80},{0x20100001,0x40},{0x20100001,0xc0},
        {0x20100003,0xcb},{0x20100005,0},{0x2010001f,0x11},{0x2010001f,0x10}};
    for(size_t i=0;i<sizeof unsupported/sizeof unsupported[0];++i) {
        *before=*m; CHECK(!write_guest_data_ex(m,unsupported[i][0],1,unsupported[i][1],NULL));
        CHECK(memcmp(before,m,sizeof *m)==0);
    }
    CHECK(vs_instance_reset(m)==VS_OK); m->logical_buttons=1U<<5; CHECK(issue(m));
    for(uint32_t address=0x20100001;address<=0x20100063;address+=2) {
        *before=*m; CHECK(!write_guest_data_ex(m,address,1,0,NULL)); CHECK(memcmp(before,m,sizeof *m)==0);
    }
    CHECK(smpc_read(m,0x20100001,1)==NULL && smpc_read(m,0x2010001f,1)==NULL);
    CHECK(smpc_read(m,0x20100021,2)==NULL && smpc_read(m,0x20100028,1)==NULL);
    m->diagnostic_ticks=1; m->logical_buttons=0; complete_smpc(m);
    CHECK(m->smpc_oreg[2]==0xfb && m->smpc_sf==0 && m->smpc_sr==0xcc);
    free(before); vs_instance_destroy(&m); return 1;
}
static int advance(vs_instance *m,uint64_t target,int uneven) {
    const uint64_t chunks[]={1,7,31,2,509}; size_t i=0; vs_advance_result r;
    while(m->diagnostic_ticks<target) {
        uint64_t n=uneven?chunks[i++%5]:4096;
        if(n>target-m->diagnostic_ticks) n=target-m->diagnostic_ticks;
        CHECK(vs_instance_advance(m,n,&r)==VS_OK && r.consumed_ticks==n &&
              r.fault_kind==VS_GUEST_FAULT_NONE && r.stop_reason==VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
    }
    return 1;
}
static int prepare(vs_instance **m,const uint8_t *image,size_t size,uint32_t buttons,int release) {
    vs_input_event events[]={{0,buttons},{4096,0}};
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD,m)==VS_OK);
    CHECK(vs_instance_load_direct(*m,image,size,BASE,BASE)==VS_OK);
    CHECK(vs_instance_schedule_input(*m,events,release?2:1)==VS_OK);
    events[0].buttons=0xdeadbeef; events[1].timestamp=0; /* copied caller storage */
    return 1;
}
static int source_path(const uint8_t *image,size_t size,int wrong_report,int wrong_pixel,int no_effect) {
    static const uint8_t vectors[][2]={{0xef,0xff},{0xdf,0xff},{0xbf,0xff},{0x7f,0xff},
        {0xf7,0xff},{0xfb,0xff},{0xfe,0xff},{0xfd,0xff},{0xff,0xbf},{0xff,0xdf},
        {0xff,0xef},{0xff,0xf7},{0xff,0x7f},{0,7},{0xff,0xff}};
    uint8_t bytes[24],other[24],frame[FRAME_BYTES],second[FRAME_BYTES];
    vs_video_frame_info info,other_info;
    for(size_t bit=0;bit<15;++bit) {
        vs_instance *m=NULL;
        CHECK(prepare(&m,image,size,bit<13?(1U<<bit):(bit==13?0x1fffU:0),0));
        CHECK(advance(m,1024,0));
        CHECK(vs_instance_read_memory(m,RESULT,bytes,sizeof bytes)==VS_OK);
        CHECK(bytes[0]==0 && bytes[1]==0xcc && bytes[2]==0xf1 && bytes[3]==2);
        CHECK(bytes[4]==vectors[bit][0] && bytes[5]==vectors[bit][1]);
        CHECK(read_u32_be(bytes+8)==1 && read_u32_be(bytes+20)==(bit==14?0U:1U));
        CHECK(vs_instance_copy_video_frame(m,frame,sizeof frame,&info)==VS_OK);
        CHECK(frame[0]==(bit==14?0:3) && frame[1]==(bit==14?0:0xe0));
        vs_instance_destroy(&m);
    }
    vs_instance *a=NULL,*b=NULL;
    CHECK(prepare(&a,image,size,no_effect?0:1U<<5,1));
    CHECK(prepare(&b,image,size,no_effect?0:1U<<5,1));
    const uint64_t times[]={1024,4096,8192};
    const uint32_t phases[]={1,2,3}; const uint16_t colors[]={0x03e0,0x03ff,0x7c00};
    for(size_t stage=0;stage<3;++stage) {
        CHECK(advance(a,times[stage],0) && advance(b,times[stage],1));
        CHECK(vs_instance_read_memory(a,RESULT,bytes,sizeof bytes)==VS_OK);
        CHECK(vs_instance_read_memory(b,RESULT,other,sizeof other)==VS_OK && memcmp(bytes,other,sizeof bytes)==0);
        CHECK(bytes[4]==(stage==2?0xff:(wrong_report?0xfa:0xfb)) && bytes[5]==0xff);
        CHECK(read_u32_be(bytes+20)==phases[stage]);
        CHECK(read_u32_be(bytes+8)==stage+1 && read_u32_be(bytes+12)==(stage==0?1U:2U) &&
              read_u32_be(bytes+16)==(stage==2?1U:0U));
        CHECK(vs_instance_copy_video_frame(a,frame,sizeof frame,&info)==VS_OK);
        CHECK(vs_instance_copy_video_frame(b,second,sizeof second,&other_info)==VS_OK);
        CHECK(info.frame_id==times[stage]/1024 && info.frame_id==other_info.frame_id && memcmp(frame,second,sizeof frame)==0);
        const uint16_t color=(uint16_t)(colors[stage]+(wrong_pixel?1U:0U));
        CHECK(frame[0]==(uint8_t)(color>>8) && frame[1]==(uint8_t)color);
        for(size_t pixel=2;pixel<sizeof frame;++pixel) CHECK(frame[pixel]==0);
    }
    vs_instance_destroy(&a); vs_instance_destroy(&b); return 1;
}
static int scheduling_and_lifecycle(void) {
    uint8_t image[1024];size_t size=literal_guest(image); vs_instance *m=NULL,*before=malloc(sizeof *before);
    CHECK(before!=NULL && vs_instance_create(VS_PROFILE_DIRECT_LOAD,&m)==VS_OK);
    CHECK(vs_instance_load_direct(m,image,size,BASE,BASE)==VS_OK);
    vs_input_event exact[]={{56,1U<<5},{57,0}};
    CHECK(vs_instance_schedule_input(m,exact,2)==VS_OK);
    CHECK(advance(m,56,0)); CHECK(!m->smpc_pending);
    vs_advance_result r; CHECK(vs_instance_advance(m,0,&r)==VS_OK && r.consumed_ticks==0);
    CHECK(advance(m,57,0)); CHECK(m->smpc_pending && m->smpc_snapshot==(1U<<5) && m->smpc_sf==1);
    CHECK(advance(m,58,0)); CHECK(!m->smpc_pending && m->logical_buttons==0 && m->smpc_oreg[2]==0xfb);
    CHECK(issue(m)); CHECK(advance(m,60,0)); CHECK(m->smpc_oreg[2]==0xff);
    const vs_input_event bad[][2]={{{60,0x2000},{61,0}},{{59,0},{61,0}},{{UINT64_MAX,0},{61,0}},{{60,1},{60,0}}};
    for(size_t i=0;i<4;++i) {
        *before=*m; CHECK(vs_instance_schedule_input(m,bad[i],2)==VS_INVALID_ARGUMENT);
        CHECK(memcmp(m,before,sizeof *m)==0);
    }
    *before=*m; CHECK(vs_instance_schedule_input(m,NULL,1)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_schedule_input(NULL,NULL,0)==VS_INVALID_ARGUMENT);
    CHECK(vs_instance_schedule_input(m,NULL,0)==VS_OK && memcmp(m,before,sizeof *m)==0);
    vs_input_event events[VS_SHARED_INPUT_CAPACITY];
    for(size_t i=0;i<VS_SHARED_INPUT_CAPACITY;++i) events[i]=(vs_input_event){100+i,1};
    CHECK(vs_instance_schedule_input(m,events,VS_SHARED_INPUT_CAPACITY)==VS_OK);
    *before=*m; CHECK(vs_instance_schedule_input(m,events,1)==VS_LIMIT_EXCEEDED);
    CHECK(memcmp(m,before,sizeof *m)==0);
    CHECK(vs_instance_reset(m)==VS_OK);
    vs_input_event one={100,1}; CHECK(vs_instance_schedule_input(m,&one,1)==VS_OK);
    *before=*m; CHECK(vs_instance_schedule_input(m,&one,1)==VS_INVALID_ARGUMENT && memcmp(m,before,sizeof *m)==0);
    for(unsigned op=0;op<2;++op) {
        CHECK(vs_instance_load_direct(m,image,size,BASE,BASE)==VS_OK);
        m->logical_buttons=1; CHECK(issue(m)); CHECK(vs_instance_schedule_input(m,&one,1)==VS_OK);
        *before=*m; CHECK(vs_instance_load_direct(m,image,size,BASE+1,BASE)==VS_INVALID_ARGUMENT);
        CHECK(memcmp(m,before,sizeof *m)==0);
        memset(&r,0xa5,sizeof r);vs_advance_result guard=r;
        CHECK(vs_instance_advance(m,4097,&r)==VS_LIMIT_EXCEEDED && memcmp(&r,&guard,sizeof r)==0 && memcmp(m,before,sizeof *m)==0);
        if(op) CHECK(vs_instance_reset(m)==VS_OK);
        else CHECK(vs_instance_load_direct(m,image,size,BASE,BASE)==VS_OK);
        CHECK(!m->logical_buttons && !m->input_count && !m->smpc_pending && !m->smpc_sf && !m->smpc_sr);
        CHECK(m->smpc_oreg[0]==0 && m->smpc_oreg[2]==0);
    }
    free(before);vs_instance_destroy(&m);return 1;
}
/* Only the otherwise unreachable cumulative counter is injected. The guest is
 * paused at its real COMREG store, with an earlier completed report retained. */
static int prepare_terminal_issue(vs_instance **m,uint64_t tick) {
    uint8_t image[1024]; const size_t size=literal_guest(image);
    CHECK(prepare(m,image,size,1U,0));
    CHECK(advance(*m,1,0) && issue(*m) && advance(*m,56,0));
    CHECK((*m)->cpus[0].pc==BASE+112 && (*m)->smpc_sf==1 && !(*m)->smpc_pending);
    CHECK((*m)->smpc_sr==0xcc && (*m)->smpc_oreg[2]==0xef && (*m)->smpc_snapshot==1);
    (*m)->diagnostic_ticks=tick;
    return 1;
}
static int terminal_issue(void) {
    vs_instance *m=NULL,*before=malloc(sizeof *before); vs_advance_result r,guard;
    CHECK(before!=NULL && prepare_terminal_issue(&m,UINT64_MAX-1));
    /* SF/parameter writes are earlier operations. Refuse only COMREG, atomically. */
    for(unsigned end=0;end<2;++end) {
        m->diagnostic_ticks=UINT64_MAX-end; *before=*m;
        CHECK(!write_guest_data_ex(m,0x2010001f,1,0x10,NULL));
        CHECK(memcmp(m,before,sizeof *m)==0);
    }
    vs_input_event press={UINT64_MAX-1,1U<<5};
    CHECK(vs_instance_schedule_input(m,&press,1)==VS_OK); *before=*m;
    CHECK(vs_instance_advance(m,0,&r)==VS_OK && r.consumed_ticks==0 && memcmp(m,before,sizeof *m)==0);
    memset(&r,0xa5,sizeof r); guard=r;
    CHECK(vs_instance_advance(m,2,&r)==VS_OVERFLOW && memcmp(m,before,sizeof *m)==0 && memcmp(&r,&guard,sizeof r)==0);
    CHECK(vs_instance_advance(m,1,&r)==VS_OK && r.consumed_ticks==1 && r.total_ticks==UINT64_MAX);
    CHECK(r.consumed_instructions==1 && r.total_instructions==57 && r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_DATA_RANGE && r.fault_pc==BASE+112 && r.fault_opcode==0x2100 &&
          r.fault_address==0x2010001f && r.fault_address_valid && r.fault_opcode_valid);
    CHECK(m->logical_buttons==(1U<<5) && m->input_count==0);
    CHECK(m->smpc_pending==before->smpc_pending && m->smpc_sf==before->smpc_sf &&
          m->smpc_sr==before->smpc_sr && m->smpc_snapshot==before->smpc_snapshot && m->smpc_due==before->smpc_due);
    CHECK(memcmp(m->smpc_oreg,before->smpc_oreg,sizeof m->smpc_oreg)==0 &&
          memcmp(m->smpc_ireg,before->smpc_ireg,sizeof m->smpc_ireg)==0);
    *before=*m; memset(&r,0xa5,sizeof r); guard=r;
    CHECK(vs_instance_advance(m,1,&r)==VS_OVERFLOW && memcmp(m,before,sizeof *m)==0 && memcmp(&r,&guard,sizeof r)==0);
    CHECK(vs_instance_advance(m,0,&r)==VS_OK && r.consumed_ticks==0 && memcmp(m,before,sizeof *m)==0);
    vs_instance_destroy(&m);

    vs_instance *split=NULL;
    CHECK(prepare_terminal_issue(&m,UINT64_MAX-2) && prepare_terminal_issue(&split,UINT64_MAX-2));
    vs_input_event events[]={{UINT64_MAX-2,1U<<5},{UINT64_MAX-1,0}};
    CHECK(vs_instance_schedule_input(m,events,2)==VS_OK && vs_instance_schedule_input(split,events,2)==VS_OK);
    *before=*m; memset(&r,0xa5,sizeof r); guard=r;
    CHECK(vs_instance_advance(m,3,&r)==VS_OVERFLOW && memcmp(m,before,sizeof *m)==0 && memcmp(&r,&guard,sizeof r)==0);
    CHECK(vs_instance_advance(split,1,&r)==VS_OK && r.consumed_ticks==1 && r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(split->diagnostic_ticks==UINT64_MAX-1 && split->smpc_due==UINT64_MAX-1 &&
          split->smpc_pending && split->smpc_sf==1 && split->smpc_snapshot==(1U<<5) && split->smpc_oreg[2]==0xef);
    *before=*split;
    CHECK(vs_instance_advance(split,0,&r)==VS_OK && r.consumed_ticks==0 && memcmp(split,before,sizeof *split)==0);
    CHECK(vs_instance_advance(split,1,&r)==VS_OK && r.consumed_ticks==1 && r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_advance(m,2,&r)==VS_OK && r.consumed_ticks==2 && r.total_ticks==UINT64_MAX && r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(!m->smpc_pending && !m->smpc_sf && m->smpc_sr==0xcc && m->smpc_oreg[0]==0xf1 &&
          m->smpc_oreg[1]==2 && m->smpc_oreg[2]==0xfb && m->smpc_oreg[3]==0xff && !m->logical_buttons);
    CHECK(memcmp(m,split,sizeof *m)==0);
    free(before); vs_instance_destroy(&m); vs_instance_destroy(&split); return 1;
}
static int guest_faults(void) {
    const uint32_t addresses[]={0x20100062,0x20100064,0x20100021,0x20100060,0x00100063,0x20100063};
    const uint16_t opcodes[]={0x2100,0x2100,0x2100,0x2102,0x2100,0x2101};
    for(size_t i=0;i<6;++i) {
        uint8_t image[24]={0}; vs_instance *m=NULL; vs_advance_result r;
        const uint16_t code[]={0xd103,0xd004,opcodes[i],0xaffe,0x0009,0x0009,0x0009,0x0009};
        for(size_t w=0;w<8;++w) write_u16_be(image+2*w,code[w]);
        write_u32_be(image+16,addresses[i]);write_u32_be(image+20,1);
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD,&m)==VS_OK);
        CHECK(vs_instance_load_direct(m,image,sizeof image,BASE,BASE)==VS_OK);
        CHECK(vs_instance_advance(m,8,&r)==VS_OK && r.consumed_ticks==3 && r.total_ticks==3);
        CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT && r.fault_address==addresses[i] &&
              r.fault_pc==BASE+4 && r.fault_opcode==opcodes[i] && r.fault_address_valid && r.fault_opcode_valid);
        CHECK(r.fault_kind==(i==5?VS_GUEST_FAULT_DATA_ALIGNMENT:VS_GUEST_FAULT_DATA_RANGE));
        CHECK(m->smpc_sf==0 && !m->smpc_pending && m->smpc_sr==0);
        uint8_t guard=0xa5;CHECK(vs_instance_read_memory(m,0x20100063,&guard,1)==VS_INVALID_ARGUMENT && guard==0xa5);
        vs_instance_destroy(&m);
    }
    return 1;
}
int main(int argc,char **argv) {
    if(!run_literal(0)||!run_literal(1U<<5)||!access_refusals()) return 1;
    if(argc<2) return 2;
    uint8_t image[65537];FILE *file=fopen(argv[1],"rb"); if(!file) return 2;
    size_t size=fread(image,1,sizeof image,file);int error=ferror(file);if(fclose(file)) error=1;
    if(error||size!=440) return 2;
    int wrong_report=argc==3 && strcmp(argv[2],"--wrong-report")==0;
    int wrong_pixel=argc==3 && strcmp(argv[2],"--wrong-pixel")==0;
    int no_effect=argc==3 && strcmp(argv[2],"--no-input-effect")==0;
    if(!source_path(image,size,wrong_report,wrong_pixel,no_effect)||!scheduling_and_lifecycle()||!terminal_issue()||!guest_faults()) return 1;
    puts("SMPC literal/source guest reports, input boundaries, lifecycle and pixels passed"); return 0;
}
