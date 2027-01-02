#include "mod_capcom_bg2d.h"
#include "execution_profile.h"
#include "cpu_state.h"
#include "mod_memory.h"
#include "mod_visible_placements.h"
#include "mod_netplay.h"
#include "mmx4_coop_internal.h"
#include "mmx4_coop_snapshot.h"
#include <string.h>

#define LAYERS 0x801419b0u
#define PKG "mmx4.enhancement.widescreen"
static uint32_t arena, object_begin, placement_state;
#define PLACEMENT_COUNT 4096u
#define PLACEMENT_STATE_BYTES (32u+PLACEMENT_COUNT/8u)
/* Live tile stamps: a header word (entries in use), then {key, tile, live}. */
static uint32_t stamp_state;
#define STAMP_SLOTS 4096u
#define STAMP_PROBES 64u
#define STAMP_STATE_BYTES (8u+STAMP_SLOTS*8u)
static int object_pending, object_screen, supplemental_scan;
static int looking; /* An actor is moved for one of its own bounds tests. */
static unsigned scan_distance; /* Which records a supplemental scan is for. */
static uint32_t view_object_begin;
static int view_object_pending,view_object_screen,view_supplemental_scan;
/* Background layer the pending object's sprites are placed on; 0: foreground. */
static unsigned object_layer,view_object_layer;
int mmx4_widescreen_snapshot_ready(void) {
    return !supplemental_scan && !looking && !psx_mod_local_view_scope();
}
int mmx4_widescreen_snapshot(Mmx4SnapshotIO *snapshot) {
    mmx4_snapshot_fixed(snapshot,arena);
    mmx4_snapshot_fixed(snapshot,placement_state);
    mmx4_snapshot_fixed(snapshot,stamp_state);
    MMX4_SNAPSHOT_U32(snapshot,object_begin);
    MMX4_SNAPSHOT_BOOL(snapshot,object_pending);
    MMX4_SNAPSHOT_BOOL(snapshot,object_screen);
    mmx4_snapshot_fixed(snapshot,0); /* No suspended placement scan. */
    if(snapshot->mode==MMX4_SNAPSHOT_READ) {
        supplemental_scan=looking=0;
        view_object_begin=0;
        view_object_pending=view_object_screen=view_supplemental_scan=0;
        object_layer=view_object_layer=0;
    }
    return snapshot->ok;
}
void mmx4_widescreen_view_save(void) {
    view_object_begin=object_begin;view_object_pending=object_pending;
    view_object_screen=object_screen;view_supplemental_scan=supplemental_scan;
    view_object_layer=object_layer;
}
void mmx4_widescreen_view_restore(void) {
    object_begin=view_object_begin;object_pending=view_object_pending;
    object_screen=view_object_screen;supplemental_scan=view_supplemental_scan;
    object_layer=view_object_layer;
}
static const PSXCapcomBackground background = {0x8013e2f0u,0x8013bd50u,3u,8u,0x7900u,0};

/* Animated scenery (Magma Dragoon's lava bubbles, for one) is not in the
 * authored map. The game has two routines that place a tile patch by world
 * position: 800DABE4 changes the map and the ring, 800DA984 the ring only, and
 * only inside the 320px view. The wide view draws the map, so everything
 * placed by the second one stood still (#114). Remember those tiles for the
 * whole layer and draw them over the map; a lasting map change replaces them.
 * Kept in guest-side mod memory, so save states and rewind carry them. */
static uint32_t stamp_slot(uint32_t key,int create) {
    uint32_t hash=(key*2654435761u)>>20;
    for(unsigned i=0;i<STAMP_PROBES;++i) {
        uint32_t slot=stamp_state+8u+((hash+i)&(STAMP_SLOTS-1u))*8u;
        uint32_t used=psx_mod_read_word(slot);
        if(used==key)return slot;
        if(!used) {
            if(!create)return 0;
            psx_mod_write_word(slot,key);
            psx_mod_write_word(stamp_state,psx_mod_read_word(stamp_state)+1u);
            return slot;
        }
    }
    if(create)psx_mod_counter_add("mmx4.renderer.stamp-dropped",1);
    return 0;
}
static uint32_t stamp_key(unsigned layer,int column,int row) {
    if(layer>2u || column<0 || row<0 || column>0x3fff || row>0x3fff)return 0;
    return 0x80000000u|layer<<28|(uint32_t)row<<14|(uint32_t)column;
}
static uint16_t stamped_tile(unsigned layer,int x,int y,uint16_t authored) {
    uint32_t key=stamp_key(layer,psx_capcom_floor_div(x,16),psx_capcom_floor_div(y,16));
    uint32_t slot=key?stamp_slot(key,0):0;
    return slot && psx_mod_read_half(slot+6u)?psx_mod_read_half(slot+4u):authored;
}
/* a0 patch index, a1/a2 world pixel. A patch is a list of 20-byte strips:
 * layer, length*2+horizontal at +4, x/y offset at +6/+8, tiles at +C, and a
 * nonzero byte at +10 when another strip follows. */
static void mmx4_tile_patch(CPUState *cpu,uint32_t address) {
    int lasting=address==0x800dabe4u;
    if(!stamp_state || (lasting && !psx_mod_read_word(stamp_state)))return;
    unsigned scene=((unsigned)psx_mod_read_byte(MMX4_PLAY+12u)*2u+psx_mod_read_byte(MMX4_PLAY+13u))*4u;
    uint32_t list=psx_mod_read_word(0x80119388u+scene);
    if(!psx_capcom_ram_range(list,4u))return;
    uint32_t strip=psx_mod_read_word(list+(cpu->gpr[4]&0xffu)*4u);
    for(unsigned n=0;n<64u && psx_capcom_ram_range(strip,20u);++n,strip+=20u) {
        unsigned layer=psx_mod_read_byte(strip),shape=psx_mod_read_byte(strip+4u);
        int x=(int16_t)(cpu->gpr[5]+psx_mod_read_half(strip+6u));
        int y=(int16_t)(cpu->gpr[6]+psx_mod_read_half(strip+8u));
        uint32_t tiles=psx_mod_read_word(strip+12u);
        for(unsigned i=0;i<shape/2u && psx_capcom_ram_range(tiles+i*2u,2u);++i) {
            uint32_t key=stamp_key(layer,x/16,y/16); /* Retail truncates toward zero. */
            uint32_t slot=key?stamp_slot(key,!lasting):0;
            if(slot) {
                psx_mod_write_half(slot+4u,psx_mod_read_half(tiles+i*2u));
                psx_mod_write_half(slot+6u,lasting?0u:1u);
            }
            if(shape&1u)x+=16;else y+=16;
        }
        if(!psx_mod_read_byte(strip+16u))break;
    }
    if(!lasting)psx_mod_counter_add("mmx4.renderer.tile-stamps",1);
}

/* Original layer function tables are800F3140/800F3164. Their horizontal
 * helpers80027EE8..80027FA4 and80028390..8002844C use arithmetic shifts.
 * Preserve that integer mapping and signed rounding in the shared view. */
static int scroll_mapping(unsigned mode, int x, int *value) {
    switch (mode) {
    case 1: case 4: *value=psx_capcom_floor_div(x,2); return 1;
    case 2: *value=x; return 1;
    case 3: *value=psx_capcom_floor_div(x,4); return 1;
    case 6: *value=psx_capcom_floor_div(x,2)+psx_capcom_floor_div(x,4); return 1;
    case 7: *value=x+psx_capcom_floor_div(x,4); return 1;
    case 8: *value=x+psx_capcom_floor_div(x,2); return 1;
    default: return 0;
    }
}
/* Mode5 has no scroll function: stage scripts move those layers. Returns how
 * many quarter pixels the script moves the layer per camera pixel, or -1 when
 * this scene has no known script. */
static int scripted_rate(unsigned layer,int camera,int scroll,int offset) {
    int section=(int8_t)psx_mod_read_byte(MMX4_PLAY+13u);
    switch((int8_t)psx_mod_read_byte(MMX4_PLAY+12u)) {
    case 1: /* Web Spider800D9008 and800D9138, which includes the boss area. */
        if(section==1 && layer==1) {
            int late=psx_capcom_floor_div(camera-0x960,2);
            if(scroll==(int16_t)(camera+psx_capcom_floor_div(camera,2)+offset))return 6;
            if(scroll==(int16_t)(late+psx_capcom_floor_div(late,2)+offset))return 3;
        }
        break;
    case 2: if(layer==2)return 0; break; /* Frost Walrus's snow. */
    case 7: return layer==1?2:1; /* Storm Owl800DA358, on top of a drift. */
    case 8: { /* Slash Beast's train800D9330: the scenery passes by itself.
               * Once the train stands (800D96C0), it scrolls with the view. */
        const uint32_t script=0x80169cb8u;
        return section==1 && psx_mod_read_byte(script) && psx_mod_read_byte(script+5u)==1u &&
            psx_mod_read_byte(script+6u)==2u && psx_mod_read_byte(script+7u)?4:0;
    }
    case 10: if(layer==1)return 2; break; /* Space port800DA90C, with a drift. */
    case 11: if(section==1 && layer==1)return 0; break; /* The Final Weapon. */
    }
    return -1;
}
/* Pixels of a scripted layer to show left of its native window. The layer must
 * stand still while the wide view does, although the native camera still moves
 * inside it: take back the part of the scroll that came from the camera's place
 * in the wide view. In the middle of a room this is the centred native view,
 * to the pixel that the camera's own fraction can add. */
static int scripted_origin(int rate,unsigned layer,WsViewAnchor fg,int camera,int scroll) {
    int centre=(fg.left+fg.right)/2,away=fg.left-centre;
    int stage=(int8_t)psx_mod_read_byte(MMX4_PLAY+12u);
    if(stage==11)return fg.left+fg.right; /* Its picture is cut off at the right. */
    if(stage==1) { /* Whole-pixel formulas; repeat their rounding. */
        int from=rate==6?camera:psx_capcom_floor_div(camera-0x960,2);
        int to=rate==6?camera-away:psx_capcom_floor_div(camera-away-0x960,2);
        return centre+from+psx_capcom_floor_div(from,2)-to-psx_capcom_floor_div(to,2);
    }
    /* Accumulated in16.16 from the camera's own16.16 steps. The small bias
     * keeps the scripts' lost low bits from showing as one-pixel steps. */
    int64_t fine=(int32_t)psx_mod_read_word(LAYERS+layer*0x54u+8u);
    int64_t moved=((int64_t)away*65536+psx_mod_read_half(LAYERS+8u))*rate/4;
    int64_t still=fine-moved+0x80;
    int whole=(int)((still-(still&0xffff))/65536);
    return centre+scroll-whole;
}
static int backdrop_column(const PSXCapcomTileMap *map,int column,int top,
                           PSXCapcomTilePolicy policy) {
    /* Whole rows only: a quake moves the view by less than one. */
    for(int row=psx_capcom_floor_div(top+15,16);row*16+16<=top+240;++row) {
        int x=column*16,y=row*16;unsigned mirror=0;uint16_t bank=0;
        policy(map->layer,&x,&y,&mirror,&bank);
        uint16_t tile=psx_capcom_map_tile(map,x,y);
        if(!tile)return 0;
        uint32_t desc=map->descriptors+(tile&0x3fffu)*4u;
        if(!psx_capcom_ram_range(desc,4u) || psx_mod_read_byte(desc+3u)==255u)return 0;
    }
    return 1;
}
/* A backdrop drawn for a320px view can end inside a room that the wide view
 * shows whole (Cyber Peacock's hexagons). That view never moves, so slide
 * the backdrop until its own art fills it, if there is enough on the other
 * side. Returns the pixels to add to the left of the native window. */
static int backdrop_fit(const PSXCapcomTileMap *map,int left,int width,int top,
                        PSXCapcomTilePolicy policy) {
    int first=psx_capcom_floor_div(left,16),last=psx_capcom_floor_div(left+width-1,16);
    int solid_first=backdrop_column(map,first,top,policy);
    if(solid_first==backdrop_column(map,last,top,policy))return 0;
    int step=solid_first?-1:1,column=solid_first?last:first;
    while(column!=(solid_first?first:last) && !backdrop_column(map,column,top,policy))column+=step;
    int shift=solid_first?(column+1)*16-(left+width):column*16-left;
    int from=psx_capcom_floor_div(left+shift,16),to=psx_capcom_floor_div(left+shift+width-1,16);
    for(int i=from;i<=to;++i)if(!backdrop_column(map,i,top,policy))return 0;
    return -shift;
}
/* Screens of the current layer that the game filled one panorama length earlier
 * than its present wrap range says; bit n is screen earlier_base+n. */
static int earlier_base;
static unsigned earlier_screens;
static int arriving_screen; /* About to join the wrap range; 0 if none. */
static void background_tile_policy(unsigned layer,int *x,int *y,
                                   unsigned *mirror_x,uint16_t *bank) {
    (void)y;(void)mirror_x;(void)bank;
    if(!layer || layer>=3)return;
    uint32_t camera=LAYERS+layer*0x54u;
    unsigned first=psx_mod_read_byte(camera+0x4Du),last=psx_mod_read_byte(camera+0x4Eu);
    unsigned width=psx_mod_read_byte(0x80172224u);
    if(first>last || last>=width)return;
    /* Native273F8..274D4 wraps the scrolling producer's columns between
     * these inclusive map screens. Background planes can cross either end
     * while their camera is still inside the adjacent screen. Resolve that
     * same authored panorama here instead of dropping those tiles. Keep
     * foreground edges and physical camera/terrain coordinates unchanged. */
    int start=(int)first*256,period=(int)(last-first+1)*256;
    int column=(*x-start)%period;if(column<0)column+=period;
    if(arriving_screen && psx_capcom_floor_div(*x,256)==arriving_screen)return;
    unsigned screen=(unsigned)(psx_capcom_floor_div(*x,256)-earlier_base);
    *x=start+column;
    if(screen<32u && (earlier_screens>>screen&1u))*x-=period;
}
/* Slash Beast's train leaves its tunnel by sliding the wrap range one screen
 * at a time (800D9B48). The game wraps a column once, when it enters the
 * native view, and keeps it in the tile ring; asking the present range again
 * put the open country beside a tunnel the game was still showing. It depends
 * on where the panorama is when the change starts. Let the ring decide. The
 * game refills the columns at x-16 and x+336 every frame (800272D0/800272E4),
 * so the ring speaks only for the native view; a screen that has left it for
 * the wide view's left side keeps the answer it had there. */
typedef struct { uint32_t map;int scroll,period;unsigned known,earlier; } PanoramaMemory;
static PanoramaMemory panorama[3]; /* Bit n is a screen with number n modulo 32. */
static void find_earlier_screens(const PSXCapcomTileMap *map,int scroll,int top) {
    enum { ROWS=15 };
    PanoramaMemory *seen=&panorama[map->layer];
    earlier_screens=0;
    if(map->left_screen>map->right_screen || map->right_screen>=map->width ||
       (!map->left_screen && map->right_screen+1u==map->width)) { seen->known=0;return; }
    int period=(int)(map->right_screen-map->left_screen+1u)*256;
    int moved=scroll-seen->scroll;
    if(seen->map!=map->map || seen->period!=period)seen->known=0;
    else if(moved<=-256 || moved>=256) {
        /* The game's own wrap (800274C0) only renumbers the same screens. */
        unsigned turn=(unsigned)(period>>8)&31u,back=(32u-turn)&31u;
        if(moved+period>-256 && moved+period<256);
        else if(moved-period>-256 && moved-period<256) { unsigned t=turn;turn=back;back=t; }
        else seen->known=0;
        seen->known=seen->known>>turn|seen->known<<back;
        seen->earlier=seen->earlier>>turn|seen->earlier<<back;
    }
    seen->map=map->map;seen->period=period;seen->scroll=scroll;
    int from=psx_capcom_floor_div(scroll,16)*16,to=scroll+319; /* The native columns. */
    int base=psx_capcom_floor_div(scroll-128,256),row=psx_capcom_floor_div(top,16);
    unsigned near=0;
    PSXCapcomTileMap whole=*map;whole.left_screen=0;
    earlier_base=base;
    for(int screen=base;screen*256<=to;++screen) {
        unsigned bit=1u<<((unsigned)screen&31u);near|=bit;
        int low=screen*256>from?screen*256:from,high=screen*256+255<to?screen*256+255:to;
        if(low>high)continue; /* Only the wide view still shows it. */
        int live=(low+high)/2,x=live,y=0,now=0,before=0;unsigned mirror=0;uint16_t bank=0;
        seen->known|=bit;seen->earlier&=~bit;
        background_tile_policy(map->layer,&x,&y,&mirror,&bank);
        if(x<period)continue;
        for(int i=0;i<ROWS;++i) {
            int line=(row+i)*16;
            uint16_t tile=psx_mod_read_half(0x801441c8u+map->layer*0x800u+
                ((unsigned)(row+i)&31u)*64u+((unsigned)psx_capcom_floor_div(live,16)&31u)*2u);
            now+=tile==psx_capcom_map_tile(map,x,line);
            before+=tile==psx_capcom_map_tile(&whole,x-period,line);
        }
        if(before>now && before>=ROWS-2)seen->earlier|=bit;
    }
    seen->known&=near;
    unsigned found=0;
    for(int screen=base;screen*256<=to;++screen) {
        unsigned bit=1u<<((unsigned)screen&31u);
        if(seen->known&seen->earlier&bit)found|=1u<<(screen-base);
    }
    earlier_screens=found;
}
/* That script (state1 of its object at80169CB8) slides the range as x+335
 * enters a new screen. While that edge is still in the last allowed screen the
 * next one will join the range in time and be shown as itself, but the wide
 * view reaches it first. */
static int find_arriving_screen(const PSXCapcomTileMap *map,int scroll) {
    if(map->layer!=1 || psx_mod_read_byte(MMX4_PLAY+12u)!=8 || psx_mod_read_byte(MMX4_PLAY+13u)!=1 ||
       !psx_mod_read_byte(0x801721E7u) || psx_mod_read_byte(0x80169CD5u)!=1)return 0;
    int last=(int)map->right_screen;
    return last+1<(int)map->width && psx_capcom_floor_div(scroll+335,256)==last?last+1:0;
}
/* Camera limits of the room the wide picture stays inside. Returns whether they
 * differ from the game's own. `camera` is a three-layer camera block. */
static int room_limits(uint32_t camera,int *low,int *high) {
    /* Eregion's first dragon locks follow at2976 while it shoots the
     * door. This is a scripted camera lock, not a320px-wide room: the
     * same authored stretch behind X still exists. Retain the section's
     * native0..2976 world extent for presentation, borrowing reveal on
     * the left at its right edge. Do not change native camera/physics
     * limits or reveal beyond the unopened door. */
    int first_door=psx_mod_read_byte(MMX4_PLAY)==6 &&
        !psx_mod_read_byte(MMX4_PLAY+12) && !psx_mod_read_byte(MMX4_PLAY+13) &&
        psx_mod_read_half(camera+0x1Cu)==2976 &&
        psx_mod_read_half(camera+0x1Eu)==2976;
    /* Native80028A48 applies horizontal quake after camera follow/clamp.
     * Move the presentation bounds by that same signed phase offset:
     * the inferred room anchor stays stable while native camera/packet
     * movement still provides the authored shake. Otherwise crossing a
     * limit briefly falls back to the centred wide view. */
    int shake=(psx_mod_read_half(camera+0x34u)&0x10u) &&
        (int8_t)psx_mod_read_byte(camera+0x3Eu)>=0 ?
        (int8_t)psx_mod_read_byte(camera+0x45u):0;
    int minimum=first_door?0:(int16_t)psx_mod_read_half(camera+0x1Eu);
    int maximum=(int16_t)psx_mod_read_half(camera+0x1Cu);
    int stage=(int8_t)psx_mod_read_byte(MMX4_PLAY+12u),section=(int8_t)psx_mod_read_byte(MMX4_PLAY+13u);
    /* Split Mushroom's stairways are three320px pictures of a turning
     * tower, not a wider room: keep the native view, in the centre. */
    int stairs=stage==3 && psx_mod_read_byte(camera+4u)==2u && psx_mod_read_byte(camera+0x58u)==5u;
    /* The last Sigma room is1040..1472. The game holds the camera at1104
     * between his forms and leaves the limit open to the next room's art
     * until he appears; the room itself never changes. */
    int last_room=stage==12 && section==1 && minimum>=1040 &&
        ((minimum==1056 && maximum==1728) || (maximum<=1152 &&
          (int16_t)psx_mod_read_half(camera+14u)>=384));
    if(stairs)minimum=maximum=(int16_t)psx_mod_read_half(camera+10u)-shake;
    if(last_room) { minimum=1040;maximum=1152; }
    *low=minimum+shake;*high=maximum+shake;
    return first_door || shake || stairs || last_room;
}
void mmx4_widescreen_reveal(uint32_t camera,int *left,int *right) {
    int low,high,extra=psx_mod_widescreen_view_x_margin();
    *left=*right=0;
    if(psx_mod_widescreen_x_margin()<=0)return;
    (void)room_limits(camera,&low,&high);
    WsViewAnchor view=ws_view_anchor(extra,(int16_t)psx_mod_read_half(camera+10u),low,high);
    if(!psx_mod_read_byte(camera))view.left=view.right=extra;
    *left=view.left;*right=view.right;
}
static void mmx4_bg_begin(CPUState *cpu, uint32_t address) {
    (void)address;
    if(!cpu->gpr[4]) {
        int low,high,other=room_limits(LAYERS,&low,&high);
        gpu_ws_set_view_bounds_override(other,low,high);
    }
    gpu_ws_bg2d_begin_view_layer(cpu->gpr[4],psx_mod_read_word(0x1f800108u),6u);
#if PSX_EXECUTION_ENHANCED
    /* Offline own-view draws replace these retail tile-ring packets in
     * mmx4_bg_end. Building the discarded 21x16 list for each of three layers
     * and both views needlessly repeats the guest's packet-emission loop.
     * Leave the canonical draw and all simulation/online paths untouched.
     * Invalid authored-map setup retains the original producer as fallback. */
    if(psx_mod_local_view_scope() && !psx_mod_netplay_is_active() &&
       mmx4_coop_split_views() && arena && cpu->gpr[4]<3u) {
        unsigned width=psx_mod_read_byte(0x80172224u);
        unsigned stride=psx_mod_read_half(0x8013bd48u);
        if(width && stride>=width &&
           psx_capcom_ram_range(psx_mod_read_word(0x1f800004u),1u) &&
           psx_capcom_ram_range(psx_mod_read_word(0x1f800008u),512u) &&
           psx_capcom_ram_range(psx_mod_read_word(0x1f80000cu),4u)) {
            if(psx_mod_finish_function(cpu))
                psx_mod_counter_add("mmx4.renderer.local-retail-list-skipped",1);
        }
    }
#endif
}
static void mmx4_bg_end(CPUState *cpu, uint32_t address) {
    (void)address;
    unsigned layer=cpu->gpr[4]; uint32_t packet=psx_mod_read_word(0x1f800108u);
    gpu_ws_bg2d_end_view_layer(layer,packet);
    WsViewAnchor view;
    if (layer>=3) return;
    if (!gpu_ws_bg2d_get_view(layer,&view)) {
        /* The wide anchor is unavailable at native 4:3. Both Split's local
         * pass and its canonical shared scenes need authored tiles: the
         * ring can still contain the previous owner's distant room when
         * P2 commits a door/section scene or becomes the survivor. */
        if(!mmx4_coop_split_views())return;
        view=(WsViewAnchor){0,16,0,0,0};
    }
    uint32_t b=LAYERS+layer*0x54u;
    int sx=(int16_t)psx_mod_read_half(b+10),sy=(int16_t)psx_mod_read_half(b+14);
    unsigned width=psx_mod_read_byte(0x80172224u),stride=psx_mod_read_half(0x8013bd48u);
    PSXCapcomTileMap map={psx_mod_read_word(0x1f800004u),psx_mod_read_word(0x1f800008u),
        psx_mod_read_word(0x1f80000cu),width,width?stride/width:0,stride,layer,
        psx_mod_read_byte(b+0x4du),psx_mod_read_byte(b+0x4eu)};
    WsViewAnchor fg;
    earlier_screens=0;arriving_screen=0;
    if (layer && gpu_ws_bg2d_get_view(0,&fg)) {
        if (!mmx4_coop_split_views() && map.height) {
            find_earlier_screens(&map,sx,sy);
            arriving_screen=find_arriving_screen(&map,sx);
        }
        int camera=(int16_t)psx_mod_read_half(LAYERS+10),now,left,origin=0,known=0,rate;
        int offset=(int16_t)psx_mod_read_half(b+0x40);
        unsigned mode=psx_mod_read_byte(b+4);
        if (scroll_mapping(mode,camera,&now) && sx==(int16_t)(now+offset) &&
            scroll_mapping(mode,camera-fg.left,&left)) { origin=now-left;known=1; }
        else if (mode==5u && (rate=scripted_rate(layer,camera,sx,offset))>=0) {
            origin=scripted_origin(rate,layer,fg,camera,sx);known=1;
        }
        if (known) {
            if (fg.pad_left+fg.pad_right>0 && map.height &&
                psx_mod_read_half(LAYERS+0x28u)==psx_mod_read_half(LAYERS+0x2Au))
                origin+=backdrop_fit(&map,sx-origin,gpu_ws_bg2d_get_view(0,&fg)+fg.left+fg.right,
                                     sy,background_tile_policy);
            view=psx_capcom_scroll_view(fg,origin,0);
        }
        if (!mmx4_coop_split_views())gpu_ws_bg2d_set_layer_view(layer,&view);
    }
    if(mmx4_coop_split_views() && view.left<=0 && view.right<=0)view.right=16;
    if(earlier_screens)map.left_screen=0; /* The policy keeps to the range. */
    if(arriving_screen)map.right_screen=(unsigned)arriving_screen;
    PSXCapcomBackground live=background;
    if(stamp_state && psx_mod_read_word(stamp_state))live.tile_override=stamped_tile;
    int packets=psx_capcom_background_render(&live,arena,psx_mod_read_word(0x1f800000u),
        &map,sx,sy,view,packet,background_tile_policy);
    if (packets>=0) psx_mod_counter_add("mmx4.renderer.tiles",(uint32_t)packets);
    else psx_mod_counter_add("mmx4.renderer.invalid-layer",1);
}
static void finish_objects(uint32_t end) {
    if (object_pending && end>=object_begin && end-object_begin<=1000u*40u) {
        for (uint32_t p=object_begin;p<end;p+=40u) {
            if (object_layer) psx_mod_tag_world_primitive_layer(p,object_layer);
            else psx_mod_tag_world_primitive(p,!object_screen);
            if (object_screen) gpu_ws_tag_hud_prim(p,0);
        }
    }
    object_pending=0;
}
static void mmx4_object_begin(CPUState *cpu, uint32_t address) {
    uint32_t packet=psx_mod_read_word(0x1f800100u);finish_objects(packet);
    unsigned selector=address==0x80024334u?0x14u:0x37u;
    int layer=(int8_t)psx_mod_read_byte(cpu->gpr[4]+selector);
    object_screen=layer<0;
    object_layer=layer>0 && layer<3 && !mmx4_coop_split_views()?(unsigned)layer:0u;
    object_begin=packet;object_pending=1;
}
static void mmx4_object_end(CPUState *cpu, uint32_t address) {
    (void)cpu;(void)address;finish_objects(psx_mod_read_word(0x1f800100u));
}
/* 8002B1E8 (may live) and 8002B318 (is drawn) test a border around the original
 * view. Put that border around the picture instead: actors that were awake one
 * whole extra width away shot from where nobody could see them (#146). The
 * picture is off centre at a room's ends and both tests are symmetric, so the
 * actor is moved by the difference while they look. Sprites on a background
 * layer have that layer's own picture, anywhere inside the margin. */
static int mmx4_actor_bounds(CPUState *cpu, uint32_t address) {
    int margin=psx_mod_widescreen_x_margin();
    uint32_t actor=cpu->gpr[4];int layer=(int8_t)psx_mod_read_byte(actor+0x14u);
    /* With split cameras the test first runs once per player, each with his own
     * camera: whichever hook comes first, the picture is the seat's. */
    if(looking || margin<=0 || layer<0 || mmx4_coop_split_bounds_pending(actor))return 0;
    if(layer) { cpu->gpr[5]+=(uint32_t)margin;return 0; }
    int left,right;mmx4_widescreen_reveal(LAYERS,&left,&right);
    cpu->gpr[5]+=(uint32_t)((left+right+1)/2);
    int shift=(right-left)/2;
    if(!shift)return 0;
    unsigned x=psx_mod_read_half(actor+10u);
    psx_mod_write_half(actor+10u,(uint16_t)(x-(unsigned)shift));
    looking=1;psx_dispatch_call(cpu,address,cpu->gpr[31]);looking=0;
    psx_mod_write_half(actor+10u,(uint16_t)x);
    return 1;
}
static int mmx4_fixed_draw(CPUState *cpu, uint32_t address) {
    if (psx_mod_widescreen_x_margin()<=0 || (int8_t)psx_mod_read_byte(cpu->gpr[4]+0x14u)<0)return 0;
    cpu->gpr[5]=address==0x8002b288u?32u:96u;
    cpu->gpr[6]=address==0x8002b288u?32u:80u;
    psx_dispatch_call(cpu,0x8002b318u,cpu->gpr[31]);return 1;
}
static int mmx4_fixed_lifetime(CPUState *cpu, uint32_t address) {
    (void)address;
    if (psx_mod_widescreen_x_margin()<=0 || (int8_t)psx_mod_read_byte(cpu->gpr[4]+0x14u)<0)return 0;
    cpu->gpr[5]=64;cpu->gpr[6]=64;
    psx_dispatch_call(cpu,0x8002b1e8u,cpu->gpr[31]);return 1;
}
static void mmx4_placement_reset(CPUState *cpu,uint32_t address) {
    (void)cpu;(void)address;
    if(placement_state)for(unsigned i=0;i<PLACEMENT_STATE_BYTES;i+=4)
        psx_mod_write_word(placement_state+i,0);
    if(stamp_state && psx_mod_read_word(stamp_state))for(unsigned i=0;i<STAMP_STATE_BYTES;i+=4)
        psx_mod_write_word(stamp_state+i,0);
}
static int placement_index(uint32_t record,unsigned *index) {
    uint32_t base=psx_mod_read_word(placement_state);
    if(!base || record<base || ((record-base)&7u) || record-base>=PLACEMENT_COUNT*8u)return 0;
    *index=(record-base)/8u;return 1;
}
static int placement_is_trackable(uint32_t record) {
    return mmx4_placement_prefetched(psx_mod_read_byte(record+3u),psx_mod_read_byte(record+1u));
}
static void mmx4_placement_spawned(CPUState *cpu,uint32_t address) {
    (void)address;unsigned index;
    if(mmx4_coop_split_views())return;
    /* Guarded original successful-allocation latch, not an allocation attempt.
     * Failed allocations must remain eligible on a later native scan. */
    if(!placement_state || !cpu->gpr[17] || !placement_is_trackable(cpu->gpr[19]) ||
       !placement_index(cpu->gpr[19],&index))return;
    uint32_t p=placement_state+32u+index/8u;
    psx_mod_write_byte(p,psx_mod_read_byte(p)|(1u<<(index&7u)));
    psx_mod_counter_add("mmx4.renderer.placement-visited",1);
}
/* Enemy types whose handler (table 800F24A4) registers itself as the current
 * boss in801721E0. Their setup owns the encounter: it locks the player with
 * 80036AE4, commits the arena camera limits and starts the speech. Creating
 * one before the player has walked to the original trigger loses that lock, so
 * Gunner Sigma (74) could be hit while his health was still empty and died at
 * once (#102). They start from the original scan only. */
static int placement_is_boss(unsigned category,unsigned type) {
    static const uint8_t types[]={0,8,18,33,43,54,56,57,60,61,64,65,66,68,69,70,73,74,75};
    if(category)return 0;
    for(unsigned i=0;i<sizeof types;++i)if(types[i]==type)return 1;
    return 0;
}
static int mmx4_extra_placement(CPUState *cpu, uint32_t address) {
    (void)address;
    if(mmx4_coop_split_views())return 0;
    if (cpu->gpr[31]!=0x8002916cu)return 0;
    /* The original scanner's s2 points at record+3; s3 retains its latch.
     * Categories0..2 are ordinary enemy/item allocators. Scripted categories
     * remain native. Intro type31 is an authored enemy, not a script trigger. */
    uint32_t record=cpu->gpr[18];unsigned category=psx_mod_read_byte(record);
    if(supplemental_scan && placement_is_boss(category,psx_mod_read_byte(record-2u))) {
        cpu->gpr[2]=0;psx_mod_counter_add("mmx4.renderer.boss-prefetch-waits",1);return 1;
    }
    if (placement_is_trackable(record-3u)) {
        unsigned index;
        if(supplemental_scan && (psx_mod_read_byte(record-3u)>>4&7u)!=scan_distance) {
            cpu->gpr[2]=0;return 1;
        }
        if(placement_state && psx_mod_widescreen_x_margin()>0 && placement_index(record-3u,&index) &&
           (psx_mod_read_byte(placement_state+32u+index/8u)&(1u<<(index&7u)))) {
            cpu->gpr[2]=0;psx_mod_counter_add("mmx4.renderer.respawn-suppressed",1);return 1;
        }
        if(supplemental_scan)psx_mod_counter_add("mmx4.renderer.extra-enemy",1);
        return 0;
    }
    if(!supplemental_scan)return 0;
    cpu->gpr[2]=0;return 1;
}
static unsigned split_cameras(uint8_t cameras[2][0xFC]) {
    if(!mmx4_coop_split_views() || !mmx4_coop_ready() || mmx4_coop_projected() ||
       psx_mod_local_view_scope())return 0;
    int owner=mmx4_coop_lifecycle_script_owner();unsigned count=0;
    for(unsigned seat=0;seat<2;++seat)
        if(mmx4_coop_alive(seat) && (owner<0 || owner==(int)seat) &&
           mmx4_coop_split_camera_copy(seat,cameras[count]))++count;
    return count;
}
/* Intro controller category3/type7 scans a separate twelve-record table,
 * 8010B464, through800B6EB4. Reuse that scanner and its successful-allocation
 * latches/pool, including the original vertical window. The bounded full-view
 * scan also notices a stationary window resize; the native controller scans
 * only when a layer scrolls. Beam geometry and animation stay native. */
static void mmx4_searchlight_scan(CPUState *cpu, uint32_t address) {
    (void)address;int margin=psx_mod_widescreen_x_margin();
    uint8_t cameras[2][0xFC];unsigned count=split_cameras(cameras);
    if(psx_mod_local_view_scope() || (margin<=0 && !count))return;
    CPUState saved=*cpu;
    for(unsigned view=0;view<(count?count:1u);++view)for(unsigned layer=0;layer<3;++layer) {
        uint32_t b=LAYERS+layer*0x54u;
        int x=(int16_t)psx_mod_read_half(b+10),y=(int16_t)psx_mod_read_half(b+14);
        if(count) {
            const uint8_t *shadow=cameras[view]+layer*0x54u;
            x=(int16_t)((uint16_t)shadow[10]|(uint16_t)shadow[11]<<8);
            y=(int16_t)((uint16_t)shadow[14]|(uint16_t)shadow[15]<<8);
        }
        *cpu=saved;cpu->gpr[29]-=32u;
        uint32_t arg=cpu->gpr[29]+16u,old=psx_mod_read_word(arg);
        PSXPlacementRect window=mmx4_placement_window(x,y,margin,margin);
        cpu->gpr[4]=(uint32_t)window.left;cpu->gpr[5]=(uint32_t)window.right;
        cpu->gpr[6]=(uint32_t)window.top;cpu->gpr[7]=(uint32_t)window.bottom;
        psx_mod_write_word(arg,saved.gpr[4]);cpu->gpr[31]=0x800b6cb4u;
        psx_dispatch_call(cpu,0x800b6eb4u,cpu->gpr[31]);
        psx_mod_write_word(arg,old);
        if(cpu->muldiv_ts_done>saved.muldiv_ts_done)saved.muldiv_ts_done=cpu->muldiv_ts_done;
        if(cpu->gte_ts_done>saved.gte_ts_done)saved.gte_ts_done=cpu->gte_ts_done;
    }
    *cpu=saved;psx_mod_counter_add("mmx4.renderer.searchlight-scan",1);
}
static int mmx4_searchlight_visible(CPUState *cpu, uint32_t address) {
    (void)address;int margin=psx_mod_widescreen_x_margin();
    uint8_t cameras[2][0xFC];unsigned count=split_cameras(cameras);
    uint32_t actor=cpu->gpr[4];int layer=(int8_t)psx_mod_read_byte(actor+0x37u);
    if((margin<=0 && !count) || layer<0 || layer>=3)return 0;
    /* Original800D4024 tests the origin and beam centre against its extents,
     * with uint16 wrap. Expand only those X tests; preserve both Y tests and
     * the original return value convention. State2 retires an invisible beam,
     * so widening spawning alone would immediately destroy fringe beams. */
    int x0=(int16_t)psx_mod_read_half(actor+0x16u);
    int x1=(int16_t)psx_mod_read_half(actor+0x1eu);
    int y0=(int16_t)psx_mod_read_half(actor+0x1au);
    int y1=(int16_t)psx_mod_read_half(actor+0x32u);
    uint32_t b=LAYERS+(unsigned)layer*0x54u;
    cpu->gpr[2]=0;
    for(unsigned view=0;view<(count?count:1u);++view) {
        Mmx4CoopView camera={(int16_t)psx_mod_read_half(b+10),(int16_t)psx_mod_read_half(b+14)};
        if(count) {
            const uint8_t *shadow=cameras[view]+(unsigned)layer*0x54u;
            camera.camera_x=(int16_t)((uint16_t)shadow[10]|(uint16_t)shadow[11]<<8);
            camera.camera_y=(int16_t)((uint16_t)shadow[14]|(uint16_t)shadow[15]<<8);
        }
        if(mmx4_coop_view_beam_contains(camera,(int16_t)psx_mod_read_half(actor+10),
            (int16_t)psx_mod_read_half(actor+14),x0,x1,y0,y1,margin))cpu->gpr[2]=1;
    }
    if(cpu->gpr[2])psx_mod_counter_add("mmx4.renderer.searchlight-visible",1);
    return 1;
}
static void mmx4_scan_view(CPUState *cpu, uint32_t address) {
    (void)address;int margin=psx_mod_widescreen_x_margin();
    if(mmx4_coop_split_views())return;
    if(!placement_state)return;
    if (margin<=0 || !psx_mod_read_byte(LAYERS)) { psx_mod_write_word(placement_state+4u,0);return; }
    int x=(int16_t)psx_mod_read_half(LAYERS+10),y=(int16_t)psx_mod_read_half(LAYERS+14);
    uint32_t pointer=mmx4_placement_table_pointer((int8_t)psx_mod_read_byte(MMX4_PLAY+12u),
        (int8_t)psx_mod_read_byte(MMX4_PLAY+13u));
    uint32_t table=pointer?psx_mod_read_word(pointer):0u;
    if(!mmx4_placement_table_valid(table)) {
        psx_mod_counter_add("mmx4.renderer.placement-table-rejected",1);return;
    }
    if(table!=psx_mod_read_word(placement_state)) {
        mmx4_placement_reset(cpu,address);psx_mod_write_word(placement_state,table);
    }
    int left,right;mmx4_widescreen_reveal(LAYERS,&left,&right);
    PSXPlacementRect now=mmx4_placement_window(x,y,left,right),old={
        (int32_t)psx_mod_read_word(placement_state+8),(int32_t)psx_mod_read_word(placement_state+12),
        (int32_t)psx_mod_read_word(placement_state+16),(int32_t)psx_mod_read_word(placement_state+20)};
    int moved_x=x-(int16_t)psx_mod_read_half(LAYERS+22),moved_y=y-(int16_t)psx_mod_read_half(LAYERS+26);
    /* A killed placement stays visited while it is in the extended activation
     * area, except on the edge the camera moves towards, where the original
     * repeats its scan. Once it leaves, original respawn behavior is restored.
     * Bitmap and previous view live in snapshot/rollback memory, including save
     * reloads.
     * Bits4..6 of a record's latch ask for an earlier start: 80028FEC moves the
     * strip ahead of the camera out by the distance in800F4332. */
    struct { PSXPlacementRect window,edges[2];unsigned edge_count,present,retry;int out; } group[8];
    for(unsigned g=0;g<8;++g) {
        int out=g?psx_mod_read_half(0x800F4332u+g*2u):0;
        group[g].out=out;group[g].present=group[g].retry=0;
        group[g].window=mmx4_placement_wider(now,out,0);
        group[g].edge_count=mmx4_placement_edges(group[g].window,moved_x,0,group[g].edges);
        group[g].edge_count+=mmx4_placement_edges(mmx4_placement_wider(now,0,out),0,moved_y,
            group[g].edges+group[g].edge_count);
    }
    unsigned retries=0;
    for(unsigned i=0;i<PLACEMENT_COUNT && table+i*8u+8u<=0x80200000u;++i) {
        uint32_t record=table+i*8u,p=placement_state+32u+i/8u;unsigned mask=1u<<(i&7u);
        if(psx_mod_read_byte(record+3u)==255u)break;
        if(!placement_is_trackable(record))continue;
        int px=(int16_t)psx_mod_read_half(record+4u),py=(int16_t)psx_mod_read_half(record+6u);
        unsigned latch=psx_mod_read_byte(record),g=latch>>4&7u;
        int inside=psx_placement_contains(group[g].window,px,py),visited=(psx_mod_read_byte(p)&mask)!=0;
        group[g].present=1;
        if(inside && (latch&1u))psx_mod_write_byte(p,psx_mod_read_byte(p)|mask);
        else if(!(latch&0x81u) && mmx4_coop_view_contains(group[g].edges,group[g].edge_count,px,py) &&
                !placement_is_boss(psx_mod_read_byte(record+3u),psx_mod_read_byte(record+1u))) {
            /* Removed itself, or found no free slot. */
            if(visited)psx_mod_write_byte(p,psx_mod_read_byte(p)&~mask);
            group[g].retry=1;++retries;
        } else if(!inside && visited)psx_mod_write_byte(p,psx_mod_read_byte(p)&~mask);
    }
    if(retries)psx_mod_counter_add("mmx4.renderer.placement-retries",retries);
    int known=psx_mod_read_word(placement_state+4u)!=0;
    psx_mod_write_word(placement_state+4u,1);
    psx_mod_write_word(placement_state+8u,(uint32_t)now.left);psx_mod_write_word(placement_state+12u,(uint32_t)now.right);
    psx_mod_write_word(placement_state+16u,(uint32_t)now.top);psx_mod_write_word(placement_state+20u,(uint32_t)now.bottom);
    CPUState saved=*cpu;
    for(unsigned g=0;g<8;++g) {
        if(!group[g].present)continue;
        PSXPlacementRect strips[6];
        unsigned count=psx_placement_exposed(mmx4_placement_wider(old,group[g].out,0),
            group[g].window,known,strips);
        for(unsigned i=0;group[g].retry && i<group[g].edge_count;++i)strips[count++]=group[g].edges[i];
        for (unsigned side=0;side<count;++side) {
            *cpu=saved;cpu->gpr[29]-=32u;uint32_t arg=cpu->gpr[29]+16u,was=psx_mod_read_word(arg);
            cpu->gpr[4]=(uint32_t)strips[side].left;cpu->gpr[5]=(uint32_t)strips[side].right;
            cpu->gpr[6]=(uint32_t)strips[side].top;cpu->gpr[7]=(uint32_t)strips[side].bottom;
            psx_mod_write_word(arg,0u);cpu->gpr[31]=0x80028fa8u;
            scan_distance=g;supplemental_scan=1;
            psx_dispatch_call(cpu,0x80028fecu,cpu->gpr[31]);supplemental_scan=0;
            psx_mod_write_word(arg,was);
            if (cpu->muldiv_ts_done>saved.muldiv_ts_done)saved.muldiv_ts_done=cpu->muldiv_ts_done;
            if (cpu->gte_ts_done>saved.gte_ts_done)saved.gte_ts_done=cpu->gte_ts_done;
        }
    }
    *cpu=saved;
}
static int native_coop_menu(void) {
    /* Personal menus and their shared Options/Quit frontend are native
     * screen images. Unified gameplay otherwise leaves full_2d native-wide
     * active, sending their draw to the wide surface while the local pair
     * captures empty native rectangles. Read the lifecycle throughout GPU
     * submission/presentation, including nested native menu presents. World
     * fades and resumed gameplay keep their usual wide classification. */
    return mmx4_coop_ready() && (mmx4_coop_lifecycle_personal_menus() ||
                               mmx4_coop_lifecycle_shared_menu());
}
static void mmx4_widescreen_activate(void) {
    gpu_ws_set_native_scene_predicate(native_coop_menu);
    arena=psx_capcom_background_activate(3u);if(!arena)return;
    placement_state=psx_mod_memory_alloc(PLACEMENT_STATE_BYTES,4);
    stamp_state=psx_mod_memory_alloc(STAMP_STATE_BYTES,4);
    gpu_ws_bg2d_configure(LAYERS,0x801441c8u,0x80172224u,0x8013bd48u,32u,3u,0x54u,1000u);
    gpu_ws_bg2d_set_parent_links(0);
    gpu_ws_set_view_anchor(LAYERS+10u,LAYERS+0x1eu,LAYERS+0x1cu,LAYERS);
    (void)psx_mod_register_function_entry_plugin("mmx4.widescreen",0x80026aa0u,mmx4_bg_begin);
    (void)psx_mod_register_function_entry_plugin("mmx4.widescreen",0x80026894u,mmx4_bg_end);
    static const uint32_t renderers[]={0x80024334u,0x80024920u,0x80024b9cu};
    for(unsigned i=0;i<3;++i)(void)psx_mod_register_function_entry_plugin("mmx4.widescreen",renderers[i],mmx4_object_begin);
    (void)psx_mod_register_function_entry_plugin("mmx4.widescreen",0x80024260u,mmx4_object_end);
    (void)psx_mod_register_function_filter_plugin("mmx4.widescreen",0x8002b1e8u,mmx4_actor_bounds);
    (void)psx_mod_register_function_filter_plugin("mmx4.widescreen",0x8002b318u,mmx4_actor_bounds);
    (void)psx_mod_register_function_filter_plugin("mmx4.widescreen",0x8002b288u,mmx4_fixed_draw);
    (void)psx_mod_register_function_filter_plugin("mmx4.widescreen",0x8002b3c0u,mmx4_fixed_draw);
    (void)psx_mod_register_function_filter_plugin("mmx4.widescreen",0x8002b160u,mmx4_fixed_lifetime);
    (void)psx_mod_register_function_entry_plugin("mmx4.widescreen",0x80028e24u,mmx4_scan_view);
    (void)psx_mod_register_function_entry_plugin("mmx4.widescreen",0x80028db4u,mmx4_placement_reset);
    (void)psx_mod_register_instruction_plugin("mmx4.widescreen",0x80029284u,0xa2620000u,mmx4_placement_spawned);
    (void)psx_mod_register_function_filter_plugin("mmx4.widescreen",0x800293e8u,mmx4_extra_placement);
    (void)psx_mod_register_function_entry_plugin("mmx4.widescreen",0x800da984u,mmx4_tile_patch);
    (void)psx_mod_register_function_entry_plugin("mmx4.widescreen",0x800dabe4u,mmx4_tile_patch);
    (void)psx_mod_register_function_entry_plugin("mmx4.widescreen",0x800b6c9cu,mmx4_searchlight_scan);
    (void)psx_mod_register_function_filter_plugin("mmx4.widescreen",0x800d4024u,mmx4_searchlight_visible);
    if(psx_mod_netplay_is_active()) {
        int aspect=psx_mod_netplay_aspect();
        (void)psx_mod_set_fixed_display_aspect(aspect==2?21u:aspect==1?16u:4u,aspect?9u:3u);
        return;
    }
    char aspect[16];
    if(!psx_mod_option_value(PKG,"widescreen","aspect",aspect,sizeof aspect))strcpy(aspect,"adaptive");
    if(!strcmp(aspect,"16:9"))(void)psx_mod_set_fixed_display_aspect(16u,9u);
    else if(!strcmp(aspect,"21:9"))(void)psx_mod_set_fixed_display_aspect(21u,9u);
    else if(!strcmp(aspect,"32:9"))(void)psx_mod_set_fixed_display_aspect(32u,9u);
    else { (void)psx_mod_set_fixed_display_aspect(16u,9u);(void)psx_mod_set_adaptive_display_aspect(0u,0u); }
}

PSX_MOD_CONSTRUCTOR(mmx4_register_widescreen_plugin) {
    (void)psx_mod_register_activation_plugin(
        "mmx4.widescreen", mmx4_widescreen_activate);
}
