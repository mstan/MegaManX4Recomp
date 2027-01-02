#include "mmx4_coop_internal.h"
#include "mod_memory.h"
#include "gpu.h"
#include "ws_view_anchor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static uint8_t memory[32u*1024u*1024u];
static unsigned split=1,local=1,tiles;
static int menu_personal,menu_shared;
static int bounds_enabled,bounds_min,bounds_max;
static WsViewAnchor sampled_view;
void gpu_ws_set_view_bounds_override(int on,int minimum,int maximum){bounds_enabled=on;bounds_min=minimum;bounds_max=maximum;}
int mmx4_coop_lifecycle_personal_menus(void){return menu_personal;}
int mmx4_coop_lifecycle_shared_menu(void){return menu_shared;}
void gpu_ws_set_native_scene_predicate(int (*predicate)(void)){(void)predicate;}
uint8_t psx_mod_read_byte(uint32_t p){return memory[p&0x1ffffffu];}
uint16_t psx_mod_read_half(uint32_t p){return psx_mod_read_byte(p)|(uint16_t)psx_mod_read_byte(p+1)<<8;}
uint32_t psx_mod_read_word(uint32_t p){return psx_mod_read_half(p)|(uint32_t)psx_mod_read_half(p+2)<<16;}
void psx_mod_write_byte(uint32_t p,uint8_t v){memory[p&0x1ffffffu]=v;}
void psx_mod_write_half(uint32_t p,uint16_t v){psx_mod_write_byte(p,(uint8_t)v);psx_mod_write_byte(p+1,(uint8_t)(v>>8));}
void psx_mod_write_word(uint32_t p,uint32_t v){psx_mod_write_half(p,(uint16_t)v);psx_mod_write_half(p+2,(uint16_t)(v>>16));}
void psx_mod_counter_add(const char *name,uint32_t amount){if(!strcmp(name,"mmx4.renderer.tiles"))tiles+=amount;}
int mmx4_coop_split_views(void){return (int)split;}
int mmx4_coop_split_bounds_pending(uint32_t actor){(void)actor;return 0;}
int mmx4_coop_ready(void){return 1;}
int mmx4_coop_projected(void){return 0;}
int mmx4_coop_alive(unsigned seat){(void)seat;return 1;}
int mmx4_coop_lifecycle_script_owner(void){return -1;}
int mmx4_coop_split_camera_copy(unsigned seat,uint8_t camera[0xFC]){(void)seat;(void)camera;return 0;}
int psx_mod_local_view_scope(void){return (int)local;}
static int side_margin;
int32_t psx_mod_widescreen_x_margin(void){return side_margin;}
int32_t psx_mod_widescreen_view_x_margin(void){return side_margin/2;}
static int wide;
static WsViewAnchor layer_view[3];
static unsigned tagged_layer=99;
int gpu_ws_bg2d_get_view(unsigned layer,WsViewAnchor *view){(void)layer;if(!wide)return 0;*view=sampled_view;return 320;}
void gpu_ws_bg2d_set_layer_view(unsigned layer,const WsViewAnchor *view){layer_view[layer]=*view;}
void psx_mod_tag_world_primitive_layer(uint32_t p,unsigned layer){(void)p;tagged_layer=layer;}
void gpu_ws_bg2d_begin_view_layer(unsigned l,uint32_t p,unsigned m){
    (void)p;(void)m;
    if(!l)sampled_view=ws_view_anchor(53,(int16_t)psx_mod_read_half(0x801419BAu),
        bounds_enabled?bounds_min:(int16_t)psx_mod_read_half(0x801419CEu),
        bounds_enabled?bounds_max:(int16_t)psx_mod_read_half(0x801419CCu));
}
void gpu_ws_bg2d_end_view_layer(unsigned l,uint32_t p){(void)l;(void)p;}
void gpu_ws_bg2d_set_host_arena(uint32_t p,uint32_t n){(void)p;(void)n;}
void gpu_ws_bg2d_set_parent_links(int enabled){(void)enabled;}
void gpu_ws_set_view_anchor(uint32_t a,uint32_t b,uint32_t c,uint32_t d){(void)a;(void)b;(void)c;(void)d;}
void gpu_ws_bg2d_configure(uint32_t a,uint32_t b,uint32_t c,uint32_t d,uint32_t e,uint32_t f,uint32_t g,uint32_t h){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;}
void gpu_ws_tag_hud_prim(uint32_t p,int a){(void)p;(void)a;}
static unsigned tagged_layer;
void psx_mod_tag_world_primitive(uint32_t p,int w){(void)p;(void)w;tagged_layer=0;}
uint32_t psx_mod_alloc_gpu_dma_memory(uint32_t n,uint32_t a){(void)n;(void)a;return 0x01000000u;}
uint32_t psx_mod_memory_alloc(uint32_t n,uint32_t a){static uint32_t next=0x801E0000u;uint32_t p=next;(void)a;next+=(n+15u)&~15u;return p;}
int psx_mod_register_activation_plugin(const char *id,PSXModActivationCallback fn){(void)id;(void)fn;return 1;}
int psx_mod_register_function_entry_plugin(const char *id,uint32_t p,PSXModFunctionEntryCallback fn){(void)id;(void)p;(void)fn;return 1;}
int psx_mod_register_function_filter_plugin(const char *id,uint32_t p,PSXModFunctionFilterCallback fn){(void)id;(void)p;(void)fn;return 1;}
int psx_mod_register_instruction_plugin(const char *id,uint32_t p,uint32_t w,PSXModFunctionEntryCallback fn){(void)id;(void)p;(void)w;(void)fn;return 1;}
int psx_mod_netplay_is_active(void){return 1;}
int psx_mod_netplay_aspect(void){return 0;}
int psx_mod_set_fixed_display_aspect(uint32_t n,uint32_t d){(void)n;(void)d;return 1;}
int psx_mod_set_adaptive_display_aspect(uint32_t n,uint32_t d){(void)n;(void)d;return 1;}
int psx_mod_option_value(const char *p,const char *f,const char *o,char *v,uint32_t n){(void)p;(void)f;(void)o;(void)v;(void)n;return 0;}
static void original_scan(CPUState *cpu);
static unsigned full_table;
static void original_test(CPUState *cpu,uint32_t p);
void psx_dispatch_call(CPUState *cpu,uint32_t p,uint32_t c){(void)c;
    if(p==0x80028FECu)original_scan(cpu);
    if(p==0x8002B1E8u || p==0x8002B318u)original_test(cpu,p);
}
#include "../src/mods/mmx4_widescreen_plugin.c"
/* 80028FEC over one rectangle, with an object table that can be full. */
static void original_scan(CPUState *cpu){
    uint32_t record=psx_mod_read_word(0x800F43C8u+psx_mod_read_byte(MMX4_PLAY+12u)*8u+psx_mod_read_byte(MMX4_PLAY+13u)*4u);
    PSXPlacementRect r={(int32_t)cpu->gpr[4],(int32_t)cpu->gpr[5],(int32_t)cpu->gpr[6],(int32_t)cpu->gpr[7]};
    for(;psx_mod_read_byte(record+3u)!=255u;record+=8u){
        if((psx_mod_read_byte(record)&0x81u) || !psx_placement_contains(r,(int16_t)psx_mod_read_half(record+4u),
            (int16_t)psx_mod_read_half(record+6u)))continue;
        CPUState call={0};call.gpr[31]=0x8002916Cu;call.gpr[18]=record+3u;call.gpr[19]=record;
        if(mmx4_extra_placement(&call,0x800293E8u) || full_table)continue;
        psx_mod_write_byte(record,(uint8_t)(psx_mod_read_byte(record)|1u));
        call.gpr[17]=1;mmx4_placement_spawned(&call,0x80029284u);
    }
}
/* 8002B1E8 and 8002B318: a border around the original view. */
static void original_test(CPUState *cpu,uint32_t p){
    if(mmx4_actor_bounds(cpu,p))return;
    uint32_t actor=cpu->gpr[4],b=LAYERS+psx_mod_read_byte(actor+0x14u)*0x54u;
    unsigned screen=psx_mod_read_byte(actor+0x14u)&0x80u; /* Screen coordinates: no camera. */
    unsigned x=(uint16_t)(psx_mod_read_half(actor+10u)-(screen?0:psx_mod_read_half(b+10u))+cpu->gpr[5]);
    unsigned y=(uint16_t)(psx_mod_read_half(actor+14u)-(screen?248u:psx_mod_read_half(b+14u))+cpu->gpr[6]);
    unsigned in=x<(uint16_t)(cpu->gpr[5]*2u+320u) && y<(uint16_t)(cpu->gpr[6]*2u+240u);
    if(p==0x8002B318u)psx_mod_write_byte(actor+3u,(uint8_t)in);else cpu->gpr[2]=!in;
}
static int awake(int x,unsigned border){
    const uint32_t actor=0x80120000u;CPUState cpu={0};
    psx_mod_write_half(actor+10u,(uint16_t)x);psx_mod_write_half(actor+14u,300);
    cpu.gpr[4]=actor;cpu.gpr[5]=cpu.gpr[6]=border;psx_dispatch_call(&cpu,0x8002B1E8u,0);
    CPUState draw={0};draw.gpr[4]=actor;draw.gpr[5]=draw.gpr[6]=border;psx_dispatch_call(&draw,0x8002B318u,0);
    CHECK(psx_mod_read_byte(actor+3u)==!cpu.gpr[2]);
    CHECK(psx_mod_read_half(actor+10u)==(uint16_t)x);
    return !cpu.gpr[2];
}
/* #146: an enemy acts at most as far outside the wide picture as the original
 * lets it act outside its own, at every place in the room. */
static void actors_follow_the_picture(void){
    const int low=0,high=1000;
    psx_mod_write_byte(0x80120014u,0);psx_mod_write_byte(LAYERS,1);psx_mod_write_half(LAYERS+14u,248);
    psx_mod_write_half(LAYERS+0x1Eu,low);psx_mod_write_half(LAYERS+0x1Cu,high);
    for(side_margin=0;side_margin<=240;side_margin+=side_margin?134:106)
        for(int camera=low;camera<=high;camera+=25){
            psx_mod_write_half(LAYERS+10u,(uint16_t)camera);
            int first=camera-side_margin/2,last=camera+320+side_margin/2; /* The picture. */
            if(first<low) { last+=low-first;first=low; }
            if(last>high+320) { first-=last-high-320;last=high+320; }
            CHECK(!awake(first-33,32) && awake(first-32,32));
            CHECK(awake(last+31,32) && !awake(last+32,32));
            CHECK(!awake(first-97,96) && awake(first-96,96) && awake(last+95,96) && !awake(last+96,96));
        }
    /* A background layer has a picture of its own inside the margin. */
    psx_mod_write_byte(0x80120014u,1);psx_mod_write_half(LAYERS+0x54u+10u,500);psx_mod_write_half(LAYERS+0x54u+14u,248);
    side_margin=106;CHECK(awake(500+320+106+31,32) && !awake(500+320+106+32,32));
    psx_mod_write_byte(0x80120014u,0xFFu);CHECK(awake(351,32) && !awake(352,32)); /* On the screen itself. */
    psx_mod_write_byte(0x80120014u,0);side_margin=0;
    for(unsigned field=10;field<=0x1Eu;field+=2)psx_mod_write_half(LAYERS+field,0);
    psx_mod_write_half(LAYERS+0x54u+10u,0);psx_mod_write_half(LAYERS+0x54u+14u,0);psx_mod_write_byte(LAYERS,0);
}
static void placement(uint32_t record,unsigned category,unsigned type,int x,int y){
    psx_mod_write_byte(record,0);psx_mod_write_byte(record+1u,(uint8_t)type);psx_mod_write_byte(record+2u,0);
    psx_mod_write_byte(record+3u,(uint8_t)category);
    psx_mod_write_half(record+4u,(uint16_t)x);psx_mod_write_half(record+6u,(uint16_t)y);
}
static void scan_from(int previous,int x){
    CPUState cpu={0};cpu.gpr[29]=0x801FF000u;
    psx_mod_write_half(LAYERS+22u,(uint16_t)previous);psx_mod_write_half(LAYERS+10u,(uint16_t)x);
    mmx4_scan_view(&cpu,0x80028E24u);CHECK(cpu.gpr[29]==0x801FF000u);
}
static void wide_placements(void){
    /* Slash Beast's second section: a table that is only four-byte aligned. */
    const uint32_t table=0x800F7D3Cu,soldier=table,door=table+8u,controller=table+16u,boss=table+24u;
    split=0;side_margin=106;placement_state=0x801A0000u;full_table=0;
    psx_mod_write_byte(MMX4_PLAY+12u,8);psx_mod_write_byte(MMX4_PLAY+13u,1);
    psx_mod_write_word(0x800F43C8u+8u*8u+4u,table);
    psx_mod_write_byte(LAYERS,1);psx_mod_write_half(LAYERS+14u,248);psx_mod_write_half(LAYERS+26u,248);
    psx_mod_write_half(LAYERS+0x1Cu,4000);
    placement(soldier,0,32,1000,300);placement(door,4,8,470,300);
    placement(controller,3,6,460,300);placement(boss,0,54,465,300);psx_mod_write_byte(table+35u,255);
    CPUState reset={0};mmx4_placement_reset(&reset,0);
    /* Stage start: everything the wide view shows exists at once. */
    scan_from(48,48);CHECK(psx_mod_read_byte(door)==1 && !psx_mod_read_byte(controller) && !psx_mod_read_byte(boss));
    /* A soldier removes itself beyond 32 pixels. It must still arrive. */
    int x=500,created=0;scan_from(48,x);
    for(int still=0;x<600;++x){
        int before=psx_mod_read_byte(soldier);scan_from(x,x+1);
        if(!before && psx_mod_read_byte(soldier))++created;
        if(1000-(x+1)>320+53+32)psx_mod_write_byte(soldier,0);else ++still;
        if(still)CHECK(psx_mod_read_byte(soldier)==1);
    }
    CHECK(created>=16);
    /* Nothing exists further out than the original keeps it outside its view. */
    psx_mod_write_byte(soldier,0);scan_from(0,578);CHECK(!psx_mod_read_byte(soldier));
    scan_from(578,580);CHECK(psx_mod_read_byte(soldier)==1);x=630;scan_from(580,x);
    /* Beaten inside the picture: gone until the view has left it behind. */
    psx_mod_write_byte(soldier,0);
    for(;x<700;++x){scan_from(x,x+1);CHECK(!psx_mod_read_byte(soldier));}
    for(;x>560;--x){scan_from(x,x-1);CHECK(!psx_mod_read_byte(soldier));}
    scan_from(x,x);CHECK(!psx_mod_read_byte(soldier)); /* No repeat while the camera stands still. */
    scan_from(x,300);scan_from(300,500);CHECK(!psx_mod_read_byte(soldier));
    for(x=500;x<590;++x)scan_from(x,x+1);
    CHECK(psx_mod_read_byte(soldier)==1);
    /* No free object: tried again on the next step, not at the old edge. */
    psx_mod_write_byte(soldier,0);scan_from(x,300);full_table=1;scan_from(300,590);CHECK(!psx_mod_read_byte(soldier));
    full_table=0;scan_from(590,591);CHECK(psx_mod_read_byte(soldier)==1);
    /* Latch bits 4 to 6 ask for an earlier start, ahead of the camera only. */
    psx_mod_write_half(0x800F4336u,64);psx_mod_write_byte(soldier,0x20);
    scan_from(x,300);CHECK(psx_mod_read_byte(soldier)==0x20);
    scan_from(300,514);CHECK(psx_mod_read_byte(soldier)==0x20);scan_from(514,516);CHECK(psx_mod_read_byte(soldier)==0x21);
    /* 4:3 leaves everything to the original scan. */
    psx_mod_write_byte(soldier,0);side_margin=0;scan_from(591,660);CHECK(!psx_mod_read_byte(soldier));
    split=1;placement_state=0;psx_mod_write_byte(LAYERS,0);
    psx_mod_write_half(LAYERS+0x1Cu,0);
    for(unsigned field=10;field<=26;field+=4)psx_mod_write_half(LAYERS+field,0);
    psx_mod_write_byte(MMX4_PLAY+12u,0);psx_mod_write_byte(MMX4_PLAY+13u,0);
}
/* Only the wide strips hold a boss back. The original scan still creates it,
 * and ordinary enemies keep appearing across the whole wide view. */
static void boss_placements(void){
    static const uint8_t bosses[]={0,8,18,33,43,54,56,57,60,61,64,65,66,68,69,70,73,74,75};
    const uint32_t record=0x80110000u;CPUState cpu={0};
    split=0;placement_state=0;
    for(unsigned category=0;category<3;++category)for(unsigned type=0;type<128;++type){
        int boss=!category && memchr(bosses,(int)type,sizeof bosses)!=NULL;
        psx_mod_write_byte(record+1,(uint8_t)type);psx_mod_write_byte(record+3,(uint8_t)category);
        cpu.gpr[31]=0x8002916Cu;cpu.gpr[18]=record+3u;
        supplemental_scan=1;cpu.gpr[2]=123;
        CHECK(mmx4_extra_placement(&cpu,0x800293E8u)==boss);
        CHECK(cpu.gpr[2]==(boss?0u:123u));
        supplemental_scan=0;cpu.gpr[2]=123;
        CHECK(!mmx4_extra_placement(&cpu,0x800293E8u) && cpu.gpr[2]==123);
    }
    split=1;
}
/* Tiles the game stamps into its live ring only must reach the wide view,
 * including outside the native 320px; a lasting map change replaces them. */
static void tile_stamps(void){
    const uint32_t list=0x80120000u,strip=0x80120100u,first=0x80120200u,second=0x80120220u;CPUState cpu={0};
    split=0;stamp_state=0x80180000u;
    psx_mod_write_byte(MMX4_PLAY+12u,4);psx_mod_write_byte(MMX4_PLAY+13u,1);
    psx_mod_write_word(0x80119388u+(4u*2u+1u)*4u,list);psx_mod_write_word(list+3u*4u,strip);
    psx_mod_write_byte(strip,1);psx_mod_write_byte(strip+4u,2u*2u+1u); /* Two across. */
    psx_mod_write_half(strip+6u,16);psx_mod_write_half(strip+8u,0);
    psx_mod_write_word(strip+12u,first);psx_mod_write_byte(strip+16u,1);
    psx_mod_write_byte(strip+20u,1);psx_mod_write_byte(strip+24u,2u*2u); /* Two down. */
    psx_mod_write_half(strip+26u,0);psx_mod_write_half(strip+28u,0xFFF0u);
    psx_mod_write_word(strip+32u,second);psx_mod_write_byte(strip+36u,0);
    psx_mod_write_half(first,0x8072);psx_mod_write_half(first+2,0);
    psx_mod_write_half(second,0x111);psx_mod_write_half(second+2,0x222);
    cpu.gpr[4]=3;cpu.gpr[5]=4000;cpu.gpr[6]=736;
    CHECK(stamped_tile(1,4016,736,7)==7);
    mmx4_tile_patch(&cpu,0x800DABE4u);CHECK(!psx_mod_read_word(stamp_state));
    mmx4_tile_patch(&cpu,0x800DA984u);CHECK(psx_mod_read_word(stamp_state)==4u);
    CHECK(stamped_tile(1,4016,736,7)==0x8072 && stamped_tile(1,4032,736,7)==0);
    CHECK(stamped_tile(1,4000,720,7)==0x111 && stamped_tile(1,4000,736,7)==0x222);
    CHECK(stamped_tile(1,4000,752,7)==7 && stamped_tile(0,4016,736,7)==7 && stamped_tile(1,-16,736,7)==7);
    psx_mod_write_half(first,0x8022);mmx4_tile_patch(&cpu,0x800DA984u);
    CHECK(stamped_tile(1,4016,736,7)==0x8022 && psx_mod_read_word(stamp_state)==4u);
    mmx4_tile_patch(&cpu,0x800DABE4u);CHECK(stamped_tile(1,4016,736,7)==7 && stamped_tile(1,4000,720,7)==7);
    mmx4_tile_patch(&cpu,0x800DA984u);CHECK(stamped_tile(1,4016,736,7)==0x8022);
    placement_state=0x801A0000u;mmx4_placement_reset(&cpu,0);
    CHECK(!psx_mod_read_word(stamp_state) && stamped_tile(1,4016,736,7)==7);
    for(int i=0;i<200;++i){cpu.gpr[5]=(uint32_t)(i*48);mmx4_tile_patch(&cpu,0x800DA984u);}
    for(int i=0;i<200;++i)CHECK(stamped_tile(1,i*48+16,736,7)==0x8022);
    /* Two animation-only scenery types and the Ride Armor may start across the wide view. */
    for(unsigned type=0;type<64;++type){
        psx_mod_write_byte(0x80110001u,(uint8_t)type);psx_mod_write_byte(0x80110003u,3);
        CHECK(placement_is_trackable(0x80110000u)==(type==23||type==29||type==30));
    }
    mmx4_placement_reset(&cpu,0);stamp_state=0;placement_state=0;split=1;
    psx_mod_write_byte(MMX4_PLAY+12u,0);psx_mod_write_byte(MMX4_PLAY+13u,0);
}
static void set_word(unsigned layer,int32_t fixed){psx_mod_write_word(LAYERS+layer*0x54u+8u,(uint32_t)fixed);}
static int32_t get_word(unsigned layer){return (int32_t)psx_mod_read_word(LAYERS+layer*0x54u+8u);}
/* Layer pixel shown at the left edge of the wide view, padding excluded. */
static int wide_left(unsigned layer){
    CPUState cpu={0};mmx4_bg_begin(&cpu,0x80026AA0u);
    cpu.gpr[4]=layer;mmx4_bg_end(&cpu,0x80026894u);
    WsViewAnchor v=layer_view[layer];
    return (get_word(layer)>>16)-(v.shift+53-v.pad_left);
}
/* The stage scripts' own arithmetic, for one camera step in 16.16. */
static int32_t half_step(int32_t step){return step/2;}
static void scripted_layers(void){
    enum {MIN=1000,MAX=1700}; /* The wide view stands still in 1000..1053 and 1647..1700. */
    static const struct {int stage,section,layer,quarters;} scenes[]={
        {1,1,1,6},{1,1,1,3},{2,0,2,0},{7,0,1,2},{7,0,2,1},{7,1,1,2},{7,1,2,1},
        {8,0,1,0},{8,1,1,0},{8,1,2,0},{8,1,1,4},{8,1,2,4},{10,0,1,2},{11,1,1,0}};
    split=0;wide=1;
    psx_mod_write_half(LAYERS+0x1C,MAX);psx_mod_write_half(LAYERS+0x1E,MIN);
    for(unsigned n=0;n<sizeof scenes/sizeof scenes[0];++n) {
        unsigned layer=(unsigned)scenes[n].layer;int stage=scenes[n].stage,q=scenes[n].quarters;
        uint32_t record=LAYERS+layer*0x54u;
        psx_mod_write_byte(MMX4_PLAY+12,(uint8_t)stage);psx_mod_write_byte(MMX4_PLAY+13,(uint8_t)scenes[n].section);
        psx_mod_write_byte(record+4,5);psx_mod_write_half(record+0x40,q==6?0x28:0xB60);
        for(unsigned i=0;i<8;++i)psx_mod_write_byte(0x80169cb8u+i,stage==8&&q==4?(uint8_t)"\1\2\0\0\0\1\2\1"[i]:0);
        int32_t camera=MIN*65536;set_word(0,camera);set_word(layer,3000*65536+((-53*q*16384)&0xffff)); /* The view starts on a whole pixel. */
        int before=0,middle=0,seen=0;
        /* There and back, by steps that leave a fraction in every word. */
        for(int back=0;back<2;++back)for(;;) {
            int whole=camera>>16;
            if(stage==1) {
                int late=(whole-0x960)>>1;
                psx_mod_write_half(record+10,(uint16_t)(q==6?whole+(whole>>1)+0x28:late+(late>>1)+0xB60));
            }
            int left=wide_left(layer);
            int zone=whole-MIN<=53?1:MAX-whole<=53?2:0;
            if(zone) {if(seen==zone)CHECK(left==before);before=left;}
            if(whole==1350 && !back)middle=left;
            if(whole==1354 && !back && zone==0) {
                int moved=left-middle;CHECK(moved>=q-1 && moved<=q+1);
            }
            seen=zone;
            if(stage==11)CHECK(layer_view[layer].shift==53);
            int32_t step=back?-93457:93457;
            if(camera+step<MIN*65536 || camera+step>MAX*65536)break;
            camera+=step;set_word(0,camera);
            if(stage!=1)set_word(layer,get_word(layer)+(q==4?step:q==2?half_step(step):q==1?half_step(half_step(step)):0));
        }
    }
    /* A layer whose script is not known keeps the foreground's view. */
    psx_mod_write_byte(MMX4_PLAY+12,15);set_word(0,MIN*65536);wide_left(1);
    CHECK(layer_view[1].shift==sampled_view.shift);
    /* Sprites follow the layer they are placed on; screen objects do not. */
    CPUState cpu={0};const uint32_t object=0x80120000u;cpu.gpr[4]=object;
    for(int layer=-1;layer<3;++layer)for(int late=0;late<2;++late) {
        psx_mod_write_byte(object+(late?0x37u:0x14u),(uint8_t)layer);
        psx_mod_write_word(0x1f800100u,0x80130000u);mmx4_object_begin(&cpu,late?0x80024920u:0x80024334u);
        psx_mod_write_word(0x1f800100u,0x80130028u);tagged_layer=99;mmx4_object_end(&cpu,0);
        CHECK(tagged_layer==(layer>0?(unsigned)layer:0u));
    }
    split=1;psx_mod_write_byte(object+0x14u,2);psx_mod_write_word(0x1f800100u,0x80130000u);
    mmx4_object_begin(&cpu,0x80024334u);psx_mod_write_word(0x1f800100u,0x80130028u);
    mmx4_object_end(&cpu,0);CHECK(tagged_layer==0);
    split=0;
    /* Stairways: the native view in the centre, wherever the camera is. */
    psx_mod_write_byte(MMX4_PLAY+12,3);psx_mod_write_byte(MMX4_PLAY+13,0);cpu.gpr[4]=0;
    psx_mod_write_byte(LAYERS+4,2);psx_mod_write_byte(LAYERS+0x58,5);
    for(int x=MIN;x<=MAX;x+=50) {
        set_word(0,x*65536);mmx4_bg_begin(&cpu,0);
        CHECK(sampled_view.shift==0 && sampled_view.pad_left==53 && sampled_view.pad_right==53);
    }
    psx_mod_write_byte(LAYERS+4,1);mmx4_bg_begin(&cpu,0);CHECK(!bounds_enabled);
    /* Last Sigma room: one steady room through every camera limit he sets. */
    static const int limits[][2]={{1056,1728},{1040,1152},{1104,1104},{1104,1152}};
    psx_mod_write_byte(MMX4_PLAY+12,12);psx_mod_write_byte(MMX4_PLAY+13,1);
    psx_mod_write_half(LAYERS+14,512);set_word(0,1104*65536);
    for(unsigned i=0;i<4;++i) {
        psx_mod_write_half(LAYERS+0x1E,(uint16_t)limits[i][0]);psx_mod_write_half(LAYERS+0x1C,(uint16_t)limits[i][1]);
        mmx4_bg_begin(&cpu,0);
        CHECK(sampled_view.left==58 && sampled_view.right==48 && !sampled_view.pad_left);
    }
    psx_mod_write_half(LAYERS+14,256);psx_mod_write_half(LAYERS+0x1E,1056);psx_mod_write_half(LAYERS+0x1C,1088);
    mmx4_bg_begin(&cpu,0);CHECK(!bounds_enabled); /* The room above him. */
    psx_mod_write_half(LAYERS+14,0);
    wide=0;split=1;
}
/* Cyber Peacock: a400px room whose rear layer ends at768. The whole view must
 * be covered by its art, without moving while the camera does. */
static void room_backdrop(void){
    const uint32_t map=0x80100000u,blocks=0x80101000u,descriptors=0x80104000u,rear=LAYERS+2*0x54u;
    split=0;wide=1;
    psx_mod_write_word(0x1F800004u,map);psx_mod_write_word(0x1F800008u,blocks);
    psx_mod_write_word(0x1F80000Cu,descriptors);psx_mod_write_word(0x1F800108u,0x80103000u);
    psx_mod_write_byte(0x80172224u,6);psx_mod_write_half(0x8013BD48u,6);
    for(unsigned i=0;i<18;++i)psx_mod_write_byte(map+i,i==13||i==14);
    for(unsigned i=0;i<256;++i)psx_mod_write_half(blocks+512u+i*2,1);
    psx_mod_write_word(descriptors+4,0x00010000u);
    psx_mod_write_byte(MMX4_PLAY+12,6);psx_mod_write_byte(MMX4_PLAY+13,1);
    psx_mod_write_half(LAYERS+0x1E,992);psx_mod_write_half(LAYERS+0x1C,1072);
    psx_mod_write_byte(rear+4,3);psx_mod_write_half(rear+0x40,192);
    psx_mod_write_byte(rear+0x4D,0);psx_mod_write_byte(rear+0x4E,5);
    for(int x=992;x<=1072;++x) {
        set_word(0,x*65536);set_word(2,(x/4+192)*65536);
        CHECK(wide_left(2)==368 && layer_view[2].pad_left==13);
    }
    /* Not enough art on the other side, or a view that scrolls: unchanged. */
    psx_mod_write_byte(map+13,0);CHECK(wide_left(2)==440);psx_mod_write_byte(map+13,1);
    psx_mod_write_half(LAYERS+0x28,500);CHECK(wide_left(2)==440);psx_mod_write_half(LAYERS+0x28,0);
    psx_mod_write_byte(map+15,1);CHECK(wide_left(2)==440);
    memset(&memory[LAYERS&0x1FFFFFFu],0,0xFC);
    psx_mod_write_byte(MMX4_PLAY+12,0);psx_mod_write_byte(MMX4_PLAY+13,0);
    wide=0;split=1;tiles=0;
}
/* The train's wrap range (800D9B48) slides by one screen each time a new screen
 * reaches native pixel335. Fill the tile ring as the game does, a column at a
 * time, and compare every wide column with what the game showed there. */
static void sliding_range(void){
    enum {WIDTH=40};
    const uint32_t map=0x80100000u,blocks=0x80150000u,descriptors=0x80104000u,layer=LAYERS+0x54u,ring=0x801449c8u;
    split=0;wide=1;
    psx_mod_write_word(0x1F800004u,map);psx_mod_write_word(0x1F800008u,blocks);
    psx_mod_write_word(0x1F80000Cu,descriptors);psx_mod_write_word(0x1F800108u,0x80103000u);
    psx_mod_write_byte(0x80172224u,WIDTH);psx_mod_write_half(0x8013BD48u,WIDTH);
    for(unsigned i=0;i<WIDTH;++i) { /* One descriptor, so one texel, per screen. */
        psx_mod_write_byte(map+WIDTH+i,(uint8_t)(i+1));
        for(unsigned t=0;t<256;++t)psx_mod_write_half(blocks+(i+1)*512u+t*2,(uint16_t)(i+1));
        psx_mod_write_word(descriptors+(i+1)*4,((i&15u)<<20)|((i>>4)<<16));
    }
    psx_mod_write_byte(MMX4_PLAY+12,8);psx_mod_write_byte(MMX4_PLAY+13,1);psx_mod_write_byte(layer+4,5);
    psx_mod_write_half(LAYERS+0x1E,0);psx_mod_write_half(LAYERS+0x1C,5000);set_word(0,1000*65536);
    for(int begin=9;begin<=14;++begin) {
        int foreseen=0;
        int first=2,last=13,x=8*256,edge=(x+335)>>8,sliding=0,wrapped=0;uint8_t shown[32],early[32]={0};
        for(int c=x/16;c<x/16+32;++c)shown[c&31]=(uint8_t)(c/16);
        for(int frame=0;frame<900;++frame,x+=8) {
            int now=(x+335)>>8;
            if(now!=edge) {
                if(sliding && last<29) {++first;++last;}
                if(now==begin)sliding=1;
                edge=now;
            }
            if(x>=(last+1)*256){x=first*256+x-(last+1)*256;edge=(x+335)>>8;}
            int screen=(x+335)>>8;if(screen>last){screen=screen-last-1+first;++wrapped;}
            int column=((x+335)>>4)&31;shown[column]=(uint8_t)screen;
            /* The wide view showed this column before the game filled it. */
            if(early[column]){CHECK(early[column]==screen);early[column]=0;++foreseen;}
            for(unsigned r=0;r<32;++r)psx_mod_write_half(ring+r*64u+(unsigned)column*2u,(uint16_t)(screen+1));
            /* The game also refills the column just left of its view, with the
             * present range. Nobody sees that in 4:3; the wide view must keep
             * what the player saw there. */
            int left=(x-16)>>8,behind=left<first?left+last-first+1:left>last?left-last-1+first:left;
            for(unsigned r=0;r<32;++r)psx_mod_write_half(ring+r*64u+((unsigned)(x-16)>>4&31u)*2u,(uint16_t)(behind+1));
            if(frame<64)continue; /* The ring now holds this run's columns. */
            set_word(1,x*65536);psx_mod_write_byte(layer+0x4D,(uint8_t)first);psx_mod_write_byte(layer+0x4E,(uint8_t)last);
            psx_mod_write_byte(0x801721E7u,(uint8_t)sliding);psx_mod_write_byte(0x80169CD5u,sliding?last<29?1:0xFF:2);
            CPUState cpu={0};mmx4_bg_begin(&cpu,0);cpu.gpr[4]=1;mmx4_bg_end(&cpu,0);
            uint32_t p=arena+PSX_CAPCOM_BG_LAYER_BYTES;
            /* Four columns left of the view, then the native ones. */
            for(int c=0;c<4+20+3;++c,p+=32u) {
                unsigned uv=psx_mod_read_word(p+12u),drawn=((uv>>12)&15u)|((uv>>4)&15u)<<4;
                int at=x/16-4+c;
                if(at>(x+335)/16) {
                    /* Not foreseeable: the panorama's own jump, or a slide
                     * that has not been triggered yet. */
                    if(!early[at&31] && at*16<(last+1)*256+(sliding && last<29)*256)early[at&31]=(uint8_t)drawn;
                } else CHECK(drawn==shown[(unsigned)at&31u]);
            }
        }
        CHECK(wrapped>0 && foreseen>100);
    }
    memset(&memory[LAYERS&0x1FFFFFFu],0,0xFC);
    psx_mod_write_byte(MMX4_PLAY+12,0);psx_mod_write_byte(MMX4_PLAY+13,0);
    psx_mod_write_byte(0x801721E7u,0);psx_mod_write_byte(0x80169CD5u,0);
    wide=0;split=1;tiles=0;
}
int main(void){
    tile_stamps();
    arena=0x01000000u;sliding_range();
    scripted_layers();room_backdrop();
    boss_placements();wide_placements();actors_follow_the_picture();
    CHECK(!native_coop_menu());menu_personal=1;CHECK(native_coop_menu());
    menu_personal=0;menu_shared=1;CHECK(native_coop_menu());menu_shared=0;
    CHECK(!native_coop_menu()); /* World classification resumes immediately. */
    arena=0x01000000u;
    const uint32_t map=0x80100000u,blocks=0x80101000u,descriptors=0x80102000u,packet=0x80103000u;
    psx_mod_write_word(0x1F800004u,map);psx_mod_write_word(0x1F800008u,blocks);
    psx_mod_write_word(0x1F80000Cu,descriptors);psx_mod_write_word(0x1F800108u,packet);
    psx_mod_write_byte(0x80172224u,2);psx_mod_write_half(0x8013BD48u,2);
    psx_mod_write_byte(LAYERS+0x4Eu,1);
    psx_mod_write_byte(map,1);psx_mod_write_byte(map+1,2);
    for(unsigned i=0;i<256;++i){psx_mod_write_half(blocks+512u+i*2,1);psx_mod_write_half(blocks+1024u+i*2,2);}
    psx_mod_write_word(descriptors+4,0x00010000u);psx_mod_write_word(descriptors+8,0x00020000u);
    CPUState cpu={0};cpu.gpr[4]=0;
    /* Native horizontal quake80028A48 adds signed+45 to camera+0A
     * after follow/clamp. Its draw phase must not move the wide room anchor
     * or make a camera just outside its limits fall back to a centred view. */
    psx_mod_write_byte(MMX4_PLAY+12,1);
    const int cameras[]={0,20,5100,5120};
    const int magnitudes[]={-8,-1,0,1,8};
    for(unsigned i=0;i<sizeof cameras/sizeof cameras[0];++i)
    for(unsigned j=0;j<sizeof magnitudes/sizeof magnitudes[0];++j)
    for(int phase=0;phase<2;++phase) {
        int delta=phase?magnitudes[j]:0;
        psx_mod_write_half(LAYERS+0x0A,(uint16_t)(cameras[i]+delta));
        psx_mod_write_half(LAYERS+0x1C,5120);psx_mod_write_half(LAYERS+0x1E,0);
        psx_mod_write_half(LAYERS+0x34,0x10);psx_mod_write_byte(LAYERS+0x36,5);
        psx_mod_write_byte(LAYERS+0x3E,phase?0:0x80);
        psx_mod_write_byte(LAYERS+0x45,(uint8_t)magnitudes[j]);
        uint8_t guest[0x54];memcpy(guest,&memory[LAYERS&0x1FFFFFFu],sizeof guest);
        mmx4_bg_begin(&cpu,0x80026AA0u);
        WsViewAnchor expected=ws_view_anchor(53,cameras[i],0,5120);
        CHECK(sampled_view.left==expected.left && sampled_view.right==expected.right);
        CHECK(sampled_view.shift==expected.shift && sampled_view.pad_left==expected.pad_left && sampled_view.pad_right==expected.pad_right);
        CHECK(!memcmp(guest,&memory[LAYERS&0x1FFFFFFu],sizeof guest));
    }
    psx_mod_write_half(LAYERS+0x34,0);psx_mod_write_byte(LAYERS+0x36,0);
    psx_mod_write_byte(LAYERS+0x3E,0);psx_mod_write_byte(LAYERS+0x45,0);
    psx_mod_write_half(LAYERS+0x0A,0);
    psx_mod_write_byte(MMX4_PLAY+12,0);
    psx_mod_write_byte(MMX4_PLAY,6);
    psx_mod_write_half(LAYERS+0x1C,2976);psx_mod_write_half(LAYERS+0x1E,2976);
    uint8_t native_bounds[0x10];memcpy(native_bounds,&memory[(LAYERS+0x1C)&0x1FFFFFFu],sizeof native_bounds);
    mmx4_bg_begin(&cpu,0x80026AA0u);
    CHECK(bounds_enabled && bounds_min==0 && bounds_max==2976);
    CHECK(!memcmp(native_bounds,&memory[(LAYERS+0x1C)&0x1FFFFFFu],sizeof native_bounds));
    /* Quake composes with the existing continuous-world camera lock. */
    psx_mod_write_half(LAYERS+0x0A,2980);psx_mod_write_half(LAYERS+0x34,0x10);
    psx_mod_write_byte(LAYERS+0x3E,0);psx_mod_write_byte(LAYERS+0x45,4);
    mmx4_bg_begin(&cpu,0x80026AA0u);
    CHECK(sampled_view.shift==53 && sampled_view.left==106 && sampled_view.right==0);
    CHECK(!memcmp(native_bounds,&memory[(LAYERS+0x1C)&0x1FFFFFFu],sizeof native_bounds));
    psx_mod_write_half(LAYERS+0x34,0);psx_mod_write_byte(LAYERS+0x45,0);
    psx_mod_write_half(LAYERS+0x0A,0);
    psx_mod_write_byte(MMX4_PLAY+12,2);mmx4_bg_begin(&cpu,0x80026AA0u);CHECK(!bounds_enabled);
    psx_mod_write_byte(MMX4_PLAY+12,0);psx_mod_write_half(LAYERS+0x1E,0);
    mmx4_bg_begin(&cpu,0x80026AA0u);CHECK(!bounds_enabled);
    mmx4_bg_end(&cpu,0x80026894u);
    CHECK(tiles==22u*16u);
    CHECK((psx_mod_read_word(arena+12)&0xFFFFu)==0x10u);
    /* Canonical scrolling replaces the shared ring, while this camera and
     * its authored world position stay fixed. The local pixels keep tile 1. */
    for(unsigned i=0;i<32u*32u;++i)psx_mod_write_half(0x801441C8u+i*2,2);
    mmx4_bg_end(&cpu,0x80026894u);
    CHECK(tiles==2u*22u*16u && (psx_mod_read_word(arena+12)&0xFFFFu)==0x10u);
    split=0;mmx4_bg_end(&cpu,0x80026894u);CHECK(tiles==2u*22u*16u);
    /* A P2-led shared scene hands the canonical camera across the stage.
     * At native4:3 its ring can still contain P1's previous room. Render
     * the same authored tiles in this canonical pass, even outside a local
     * redraw; disabling Split retains the retail pass. */
    split=1;local=0;mmx4_bg_end(&cpu,0x80026894u);
    CHECK(tiles==3u*22u*16u && (psx_mod_read_word(arena+12)&0xFFFFu)==0x10u);
    split=0;mmx4_bg_end(&cpu,0x80026894u);CHECK(tiles==3u*22u*16u);
    split=1;
    /* Storm/Slash panoramas wrap the authored screen interval. The native
     * producer273F8 wraps a column left of screen2 onto the final screen;
     * an independent renderer must not turn that column into black space. */
    for(unsigned stage=7;stage<=8;++stage) {
        psx_mod_write_byte(MMX4_PLAY+12,(uint8_t)stage);
        psx_mod_write_byte(0x80172224u,8);psx_mod_write_half(0x8013BD48u,8);
        cpu.gpr[4]=2;uint32_t camera=LAYERS+2*0x54u;
        psx_mod_write_byte(camera+0x4D,2);psx_mod_write_byte(camera+0x4E,7);
        for(unsigned col=0;col<8;++col)psx_mod_write_byte(map+16+col,col==7?2:1);
        psx_mod_write_half(camera+10,496);local=1;
        unsigned before=tiles;mmx4_bg_end(&cpu,0x80026894u);
        CHECK(tiles-before==22u*16u);
        uint32_t packets=arena+2u*PSX_CAPCOM_BG_LAYER_BYTES;
        CHECK((psx_mod_read_word(packets+12)&0xFFFFu)==0x20u);
        CHECK((psx_mod_read_word(packets+32+12)&0xFFFFu)==0x10u);
        int x=-16,y=0;unsigned mirror=0;uint16_t bank=0;
        background_tile_policy(2,&x,&y,&mirror,&bank);CHECK(x==1520);
        x=2048;background_tile_policy(2,&x,&y,&mirror,&bank);CHECK(x==512);
        x=-16;background_tile_policy(0,&x,&y,&mirror,&bank);CHECK(x==-16);
        psx_mod_write_byte(camera+0x4E,8);x=496;
        background_tile_policy(2,&x,&y,&mirror,&bank);CHECK(x==496);
    }
    puts("mmx4_coop_background_test: PASS");return 0;
}
