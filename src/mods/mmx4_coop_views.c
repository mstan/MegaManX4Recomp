#include "mmx4_coop_views.h"
#include <string.h>

int mmx4_coop_view_prefetch_allowed(unsigned stage,unsigned section,
    unsigned category,unsigned kind,int minimum_x) {
    /* Extra-view scans must not allocate Jet before the physical arena.
     * Native admission only distinguishes nonzero C4; zero also occurs
     * before entry. Leave the record unvisited so later scans can retry. */
    return !(stage==5 && section==1 && category==0 && kind==56 && minimum_x<17024);
}
uint8_t mmx4_coop_ride_draw_priority(uint8_t native,unsigned owner) {
    /* Native 80024260 has eight buckets per layer, not sixteen. Ride Chaser
     * wind/rider/bike/exhaust use 0/2/4/6. Reserve four ordered buckets per
     * rider inside that same layer; adding 4 directly spills bikes/effects
     * into the next layer and leaves the rider behind them. */
    unsigned component=native&15u;
    if(owner<1 || owner>2 || component>6 || (component&1u))return native;
    return (uint8_t)((native&0xF0u)|(component>>1)|((owner-1u)*4u));
}

int mmx4_coop_camera_world_ready(unsigned mode,unsigned phase,unsigned primary_state,int scene_owner) {
    /* Native room setup replaces camera limits before initializing PLAYER.
     * A retained partner still belongs to the outgoing world at that point. */
    /* Phase1 is the outgoing fade: native camera updates still run against
     * the outgoing world. Keep their committed owner until the loader starts. */
    return mode==6 && (phase==0 || (phase==1 && scene_owner>=0)) && primary_state!=0;
}

int mmx4_coop_views_requested(int online,const char *cameras) {
    return online && cameras && !strcmp(cameras,"split");
}
unsigned mmx4_coop_team_held(const int32_t now[2],const int32_t old[2],int camera_x,int left,int right) {
    /* Centred on the pair, 240 pixels leave both heroes 40 pixels inside the
     * original view. A wider view keeps the same border at its own edges,
     * also where the camera stops at the end of a room. Nobody walks on once
     * the partner is out of the picture: a boss room's lock moves the camera
     * away from a hero who is still behind. */
    int ahead=now[0]>now[1]?0:1;
    if((int64_t)now[ahead]-now[!ahead]<=240*65536)return 0;
    int all=left<=0 && right<=0;
    unsigned held=0;
    int64_t first=(camera_x-left)*(int64_t)65536,last=(camera_x+320+right)*(int64_t)65536,border=40*65536;
    if(now[!ahead]<first || now[ahead]>last)all=1;
    if(now[ahead]>old[ahead] && (all || now[ahead]>last-border))held|=1u<<ahead;
    if(now[!ahead]<old[!ahead] && (all || now[!ahead]<first+border))held|=1u<<!ahead;
    return held;
}
int mmx4_coop_view_death_bottom(int camera_y,int room_maximum_y) {
    /* Scripted lifts move their destination limits before the camera and
     * riders arrive. Falling boss entries instead need the deeper room floor. */
    return (camera_y>room_maximum_y?camera_y:room_maximum_y)+256;
}
int mmx4_coop_camera_scope_requested(int split,int ready,int first_alive,int second_alive,int scene_owner) {
    /* An exit's leader can finish its native walk while the passenger is
     * still hidden. Neither then counts as alive for ordinary gameplay, but
     * the committed scene still owns the camera and its body-bound checks. */
    return ready && (second_alive || (split && first_alive) || scene_owner>=0);
}

static int32_t clamp(int32_t value,int32_t minimum,int32_t maximum) {
    if(maximum<minimum)maximum=minimum;
    return value<minimum?minimum:value>maximum?maximum:value;
}
static int32_t follow(int32_t previous,int32_t position,
                      int32_t lower,int32_t upper) {
    if(position-previous<lower)return position-lower;
    if(position-previous>upper)return position-upper;
    return previous;
}
Mmx4CoopView mmx4_coop_view_follow(Mmx4CoopView previous,
    Mmx4CoopViewActor actor,Mmx4CoopViewBounds bounds) {
    if(!actor.active)return previous;
    Mmx4CoopView view={
        clamp(follow(previous.camera_x,actor.world_x,bounds.left,bounds.right),
            bounds.minimum_x,bounds.maximum_x),
        clamp(follow(previous.camera_y,actor.world_y,bounds.top,bounds.bottom),
            bounds.minimum_y,bounds.maximum_y)};
    return view;
}
uint32_t mmx4_placement_table_pointer(int stage,int section) {
    if(stage<0 || stage>=15 || section<0 || section>1)return 0;
    return 0x800F43C8u+(unsigned)stage*8u+(unsigned)section*4u;
}
int mmx4_placement_table_valid(uint32_t table) {
    /* Records have an eight-byte stride relative to their table, but the
     * table itself is only four-byte aligned (stages 4, 8, 9, 10 and 11). */
    return !(table&3u) && table>=0x80010000u && table<0x80200000u;
}
int mmx4_placement_prefetched(unsigned category,unsigned type) {
    if(category<3u)return 1; /* Enemies and items; bosses have their own rule. */
    /* Everything else shares its tables with controllers: checkpoints, scroll
     * and layer changes, scenery cycles and enemy generators run from the
     * moment they are created, so they keep the original scan. These handlers
     * only draw themselves and wait for a touch or a shot. */
    switch(category<<8|type) {
    case 0x317: case 0x31d: /* Tile patches, animated while in view. */
    case 0x31e:             /* Ride Armor. */
    case 0x400: case 0x401: case 0x404: case 0x406: case 0x40a:
    case 0x416: case 0x418: case 0x419: /* Destructible scenery and doorways. */
    case 0x402:             /* Life and weapon energy, tanks. */
    case 0x408: case 0x40d: /* Doors and hatches. */
    case 0x40b:             /* Teleporters. */
    case 0x41a:             /* Dr. Light's capsules open at 64 pixels. */
        return 1;
    default:return 0;
    }
}
static int signed_bound(int x) { return x<-32768?-32768:x>32767?32767:x; }
PSXPlacementRect mmx4_placement_wider(PSXPlacementRect window,int x,int y) {
    return (PSXPlacementRect){signed_bound(window.left-x),signed_bound(window.right+x),
        signed_bound(window.top-y),signed_bound(window.bottom+y)};
}
PSXPlacementRect mmx4_placement_window(int camera_x,int camera_y,int left,int right) {
    return (PSXPlacementRect){signed_bound(camera_x-48-(left>0?left:0)),
        signed_bound(camera_x+368+(right>0?right:0)),
        signed_bound(camera_y-48),signed_bound(camera_y+288)};
}
unsigned mmx4_placement_edges(PSXPlacementRect window,int move_x,int move_y,PSXPlacementRect out[2]) {
    /* 80028E24 repeats these 32 pixels on every frame of movement. Many enemies
     * remove themselves 32 pixels outside the view, so one created further out
     * dies at once; only the repeated strip brings it back in time. */
    unsigned count=0;
    if(move_x) {
        out[count]=window;
        if(move_x>0)out[count++].left=window.right-32;
        else out[count++].right=window.left+32;
    }
    if(move_y) {
        out[count]=window;
        if(move_y>0)out[count++].top=window.bottom-32;
        else out[count++].bottom=window.top+32;
    }
    return count;
}
unsigned mmx4_coop_view_regions(const Mmx4CoopView views[2],
    const Mmx4CoopViewActor actors[2],int scene_owner,
    PSXPlacementRect regions[2]) {
    unsigned count=0;
    for(unsigned seat=0;seat<2;++seat) {
        if(!actors[seat].active || (scene_owner>=0 && scene_owner!=(int)seat))continue;
        regions[count++]=mmx4_placement_window(views[seat].camera_x,views[seat].camera_y,
            views[seat].left,views[seat].right);
    }
    return count;
}
int mmx4_coop_view_contains(const PSXPlacementRect *regions,unsigned count,
    int32_t position_x,int32_t position_y) {
    for(unsigned region=0;region<count;++region)
        if(psx_placement_contains(regions[region],position_x,position_y))return 1;
    return 0;
}
int mmx4_coop_view_beam_contains(Mmx4CoopView view,int position_x,int position_y,
    int start_x,int end_x,int start_y,int end_y,int margin) {
    int delta_x=end_x-start_x,delta_y=end_y-start_y;
    if(delta_x<0)delta_x=-delta_x;
    if(delta_y<0)delta_y=-delta_y;
    int relative_x=position_x-view.camera_x,relative_y=position_y-view.camera_y;
    int origin=(uint16_t)(relative_x+delta_x+margin)<(uint16_t)(320+2*delta_x+2*margin) &&
        (uint16_t)(relative_y+delta_y)<(uint16_t)(240+2*delta_y);
    int centre=(uint16_t)(relative_x+start_x+delta_x/2+delta_x+margin)<
            (uint16_t)(320+2*delta_x+2*margin) &&
        (uint16_t)(relative_y+start_y+delta_y/2+delta_y)<(uint16_t)(240+2*delta_y);
    return origin || centre;
}
unsigned mmx4_coop_view_nearest(const Mmx4CoopViewActor actors[2],
    int16_t position_x,int16_t position_y,unsigned preferred) {
    unsigned first=preferred<2?preferred:0,nearest=first;
    uint64_t best=UINT64_MAX;
    for(unsigned order=0;order<2;++order) {
        unsigned seat=first^order;
        if(!actors[seat].active)continue;
        int64_t delta_x=(int64_t)actors[seat].world_x-position_x;
        int64_t delta_y=(int64_t)actors[seat].world_y-position_y;
        uint64_t distance=(uint64_t)(delta_x*delta_x+delta_y*delta_y);
        if(distance<best) {best=distance;nearest=seat;}
    }
    return nearest;
}
void mmx4_coop_view_visit_update(Mmx4CoopViewVisits *visits,unsigned index,
    int inside,int live) {
    if(index>=MMX4_COOP_PLACEMENTS)return;
    unsigned byte=index/8u,mask=1u<<(index&7u);
    if(!inside)visits->seen[byte]&=(uint8_t)~mask;
    else if(live)visits->seen[byte]|=(uint8_t)mask;
}
int mmx4_coop_view_spawn_allowed(const Mmx4CoopViewVisits *visits,
    unsigned index,int inside,int live) {
    return index<MMX4_COOP_PLACEMENTS && inside && !live &&
        !(visits->seen[index/8u]&(1u<<(index&7u)));
}
