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
int mmx4_coop_ready(void){return 1;}
int mmx4_coop_projected(void){return 0;}
int mmx4_coop_alive(unsigned seat){(void)seat;return 1;}
int mmx4_coop_lifecycle_script_owner(void){return -1;}
int mmx4_coop_split_camera_copy(unsigned seat,uint8_t camera[0xFC]){(void)seat;(void)camera;return 0;}
int psx_mod_local_view_scope(void){return (int)local;}
int32_t psx_mod_widescreen_x_margin(void){return 0;}
int gpu_ws_bg2d_get_view(unsigned layer,WsViewAnchor *view){(void)layer;(void)view;return 0;}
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
void psx_mod_tag_world_primitive(uint32_t p,int w){(void)p;(void)w;}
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
void psx_dispatch_call(CPUState *cpu,uint32_t p,uint32_t c){(void)cpu;(void)p;(void)c;}
#include "../src/mods/mmx4_widescreen_plugin.c"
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
    /* The two animation-only scenery types may start across the wide view. */
    for(unsigned type=0;type<64;++type){
        psx_mod_write_byte(0x80110001u,(uint8_t)type);psx_mod_write_byte(0x80110003u,3);
        CHECK(placement_is_trackable(0x80110000u)==(type==23||type==29));
    }
    mmx4_placement_reset(&cpu,0);stamp_state=0;placement_state=0;split=1;
    psx_mod_write_byte(MMX4_PLAY+12u,0);psx_mod_write_byte(MMX4_PLAY+13u,0);
}
int main(void){
    tile_stamps();
    boss_placements();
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
