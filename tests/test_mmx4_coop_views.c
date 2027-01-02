#include "mmx4_coop_views.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(value) do { if(!(value)) { \
    fprintf(stderr,"line %d: %s\n",__LINE__,#value);exit(1); } } while(0)

int main(void) {
    /* All of P1 must precede all of P2 in the same native eight-bucket
     * layer, including bike4/exhaust6 and wind0. Keep each rider's order. */
    for(unsigned layer=0;layer<4;++layer)for(unsigned a=0;a<=6;a+=2) {
        uint8_t native=(uint8_t)(layer*16+a);
        uint8_t first=mmx4_coop_ride_draw_priority(native,1);
        uint8_t second=mmx4_coop_ride_draw_priority(native,2);
        CHECK((first>>4)==layer && (second>>4)==layer);
        CHECK((first&15)<8 && (second&15)<8);
        for(unsigned b=0;b<=6;b+=2) {
            CHECK(first<mmx4_coop_ride_draw_priority((uint8_t)(layer*16+b),2));
            if(a<b)for(unsigned owner=1;owner<=2;++owner)
                CHECK(mmx4_coop_ride_draw_priority(native,owner)<
                      mmx4_coop_ride_draw_priority((uint8_t)(layer*16+b),owner));
        }
        CHECK(mmx4_coop_ride_draw_priority(native,0)==native);
        CHECK(mmx4_coop_ride_draw_priority(native,3)==native);
    }
    CHECK(mmx4_coop_ride_draw_priority(7,2)==7);
    CHECK(mmx4_coop_ride_draw_priority(0x1A,2)==0x1A);
    /* Native Mushroom lift: limit moves to720 while camera is2047 and the
     * riders are2200/2199. Destination alone wrongly kills both riders. */
    CHECK(2200-8<mmx4_coop_view_death_bottom(2047,720));
    CHECK(2199-8<mmx4_coop_view_death_bottom(2047,720));
    /* Once the lift reaches its destination, falling below it is fatal. */
    CHECK(984-8>=mmx4_coop_view_death_bottom(720,720));
    /* Preserve the earlier Volcano drop: camera still trails above arena. */
    CHECK(650-8<mmx4_coop_view_death_bottom(256,544));
    CHECK(808-8>=mmx4_coop_view_death_bottom(256,544));
    /* Both heroes may use the whole shared view (#151): 16:9 shows 53 more
     * pixels on each side, all on one side where the camera stops. */
    {
        enum { PX=65536 };
        int32_t old[2]={1000*PX,1240*PX},now[2]={1000*PX,1243*PX};
        CHECK(mmx4_coop_team_held(now,old,960,0,0)==2u); /* 4:3, as before. */
        CHECK(mmx4_coop_team_held(now,old,960,53,53)==0);
        now[1]=1294*PX;old[1]=1292*PX;now[0]=947*PX-PX;old[0]=948*PX;
        CHECK(mmx4_coop_team_held(now,old,960,53,53)==3u);
        now[1]=1293*PX;now[0]=947*PX;
        CHECK(mmx4_coop_team_held(now,old,960,53,53)==0);
        CHECK(mmx4_coop_team_held(now,old,960,0,0)==3u);
        /* Turning back is free, and so is the wide side of a room's end. */
        now[1]=1300*PX;old[1]=1303*PX;
        CHECK(!(mmx4_coop_team_held(now,old,960,53,53)&2u));
        now[0]=968*PX;old[0]=968*PX;now[1]=1340*PX;old[1]=1337*PX;
        CHECK(mmx4_coop_team_held(now,old,960,0,106)==0);
        CHECK(mmx4_coop_team_held(now,old,960,53,53)==2u);
        /* Nobody leaves a partner the picture no longer shows (Magma
         * Dragoon's lock), even where there is room left ahead. */
        now[0]=old[0]=906*PX;now[1]=1190*PX;old[1]=1187*PX;
        CHECK(mmx4_coop_team_held(now,old,960,53,53)==2u);
        now[0]=old[0]=907*PX;CHECK(mmx4_coop_team_held(now,old,960,53,53)==0);
        /* At the start of a room he may stand at its very edge. */
        now[0]=old[0]=968*PX;now[1]=1340*PX;old[1]=1337*PX;
        CHECK(mmx4_coop_team_held(now,old,960,0,106)==0);
        /* Within the original distance nobody is held, wherever the view is. */
        now[0]=300*PX;old[0]=303*PX;now[1]=500*PX;old[1]=497*PX;
        CHECK(mmx4_coop_team_held(now,old,960,53,53)==0);
        int32_t swapped[2]={1243*PX,1000*PX},before[2]={1240*PX,1000*PX};
        CHECK(mmx4_coop_team_held(swapped,before,960,0,0)==1u);
    }
    CHECK(!mmx4_coop_views_requested(0,"split"));
    CHECK(!mmx4_coop_views_requested(1,"unified"));
    CHECK(!mmx4_coop_views_requested(1,NULL));
    CHECK(!mmx4_coop_views_requested(1,"invalid"));
    CHECK(mmx4_coop_views_requested(1,"split"));
    CHECK(mmx4_coop_camera_world_ready(6,0,1,-1));
    CHECK(mmx4_coop_camera_world_ready(6,0,2,-1)); /* Partner can survive a P1 death. */
    CHECK(mmx4_coop_camera_world_ready(6,0,3,-1));
    CHECK(!mmx4_coop_camera_world_ready(5,0,1,-1)); /* Checkpoint loader, old bodies. */
    CHECK(!mmx4_coop_camera_world_ready(4,0,1,-1)); /* Full-stage loader. */
    CHECK(!mmx4_coop_camera_world_ready(6,0,0,-1)); /* Mode committed before PLAYER init. */
    CHECK(!mmx4_coop_camera_world_ready(6,1,3,-1)); /* Ordinary death termination. */
    CHECK(!mmx4_coop_camera_world_ready(6,2,1,-1)); /* Native pause. */
    for(int owner=0;owner<=1;++owner) {
        CHECK(mmx4_coop_camera_world_ready(6,1,3,owner)); /* Shared exit fade. */
        CHECK(!mmx4_coop_camera_world_ready(4,0,3,owner));
        CHECK(!mmx4_coop_camera_world_ready(5,0,3,owner));
        CHECK(!mmx4_coop_camera_world_ready(6,2,3,owner));
        CHECK(!mmx4_coop_camera_world_ready(6,1,0,owner));
    }
    CHECK(!mmx4_coop_camera_scope_requested(0,1,1,0,-1));
    CHECK(mmx4_coop_camera_scope_requested(1,1,1,0,-1));
    CHECK(mmx4_coop_camera_scope_requested(0,1,0,1,-1));
    CHECK(mmx4_coop_camera_scope_requested(1,1,0,1,-1));
    CHECK(!mmx4_coop_camera_scope_requested(1,1,0,0,-1));
    CHECK(!mmx4_coop_camera_scope_requested(1,0,1,1,-1));
    /* Jungle's finished P2 exit must not fall back to clamping a hidden P1
     * against the exit's distant, higher room. Retain either scene owner. */
    for(int split=0;split<=1;++split)for(int owner=0;owner<=1;++owner) {
        CHECK(mmx4_coop_camera_scope_requested(split,1,0,0,owner));
        CHECK(!mmx4_coop_camera_scope_requested(split,0,0,0,owner));
    }
    Mmx4CoopViewBounds bounds={0,8192,0,4096,128,192,96,160};
    Mmx4CoopView previous={0,0};
    Mmx4CoopViewActor actors[2]={{56,138,1},{1000,2000,1}};
    Mmx4CoopView views[2]={mmx4_coop_view_follow(previous,actors[0],bounds),
        mmx4_coop_view_follow(previous,actors[1],bounds)};
    CHECK(views[0].camera_x==0 && views[0].camera_y==0);
    CHECK(views[1].camera_x==808 && views[1].camera_y==1840);
    Mmx4CoopView still=mmx4_coop_view_follow(views[1],actors[1],bounds);
    CHECK(still.camera_x==views[1].camera_x && still.camera_y==views[1].camera_y);
    actors[0].world_x=3000;
    still=mmx4_coop_view_follow(views[1],actors[1],bounds);
    CHECK(still.camera_x==views[1].camera_x && still.camera_y==views[1].camera_y);
    actors[1].world_x=-50;actors[1].world_y=5000;
    still=mmx4_coop_view_follow(views[1],actors[1],bounds);
    CHECK(still.camera_x==0 && still.camera_y==4096);
    actors[1].active=0;
    still=mmx4_coop_view_follow(views[1],actors[1],bounds);
    CHECK(still.camera_x==views[1].camera_x && still.camera_y==views[1].camera_y);

    PSXPlacementRect regions[2];
    actors[1].active=1;
    unsigned count=mmx4_coop_view_regions(views,actors,-1,regions);
    CHECK(count==2);
    CHECK(mmx4_coop_view_contains(regions,count,80,140));
    CHECK(mmx4_coop_view_contains(regions,count,1000,2000));
    CHECK(!mmx4_coop_view_beam_contains(views[0],1000,2000,0,64,0,64,0));
    CHECK(mmx4_coop_view_beam_contains(views[1],1000,2000,0,64,0,64,0));
    CHECK(!mmx4_coop_view_beam_contains(views[0],100,2000,0,64,0,64,0));
    CHECK(!mmx4_coop_view_beam_contains(views[1],100,2000,0,64,0,64,0));
    CHECK(!mmx4_coop_view_beam_contains(views[0],600,1000,0,64,0,64,0));
    CHECK(!mmx4_coop_view_beam_contains(views[1],600,1000,0,64,0,64,0));
    CHECK(mmx4_coop_view_beam_contains(views[0],400,140,-240,-220,0,16,0));
    CHECK(!mmx4_coop_view_contains(regions,count,500,1000));
    CHECK(!mmx4_coop_view_contains(regions,count,80,2000));
    CHECK(!mmx4_coop_view_contains(regions,count,1000,140));
    CHECK(!mmx4_coop_view_contains(regions,count,-48,140));
    CHECK(!mmx4_coop_view_contains(regions,count,368,140));
    CHECK(mmx4_coop_view_regions(views,actors,1,regions)==1);
    CHECK(!mmx4_coop_view_contains(regions,1,80,140));
    CHECK(mmx4_coop_view_contains(regions,1,1000,2000));
    actors[1].active=0;
    CHECK(mmx4_coop_view_regions(views,actors,-1,regions)==1);
    actors[0].active=0;
    CHECK(!mmx4_coop_view_regions(views,actors,-1,regions));

    actors[0]=(Mmx4CoopViewActor){0,0,1};
    actors[1]=(Mmx4CoopViewActor){1000,0,1};
    CHECK(mmx4_coop_view_nearest(actors,900,0,0)==1);
    CHECK(mmx4_coop_view_nearest(actors,100,0,1)==0);
    CHECK(mmx4_coop_view_nearest(actors,500,0,0)==0);
    CHECK(mmx4_coop_view_nearest(actors,500,0,1)==1);
    actors[0].active=0;
    CHECK(mmx4_coop_view_nearest(actors,0,0,0)==1);

    Mmx4CoopViewVisits visits={0};
    CHECK(mmx4_coop_view_spawn_allowed(&visits,7,1,0));
    mmx4_coop_view_visit_update(&visits,7,1,0);
    CHECK(mmx4_coop_view_spawn_allowed(&visits,7,1,0));
    mmx4_coop_view_visit_update(&visits,7,1,1);
    CHECK(!mmx4_coop_view_spawn_allowed(&visits,7,1,1));
    CHECK(!mmx4_coop_view_spawn_allowed(&visits,7,1,0));
    mmx4_coop_view_visit_update(&visits,7,1,0);
    CHECK(!mmx4_coop_view_spawn_allowed(&visits,7,1,0));
    mmx4_coop_view_visit_update(&visits,7,0,0);
    CHECK(mmx4_coop_view_spawn_allowed(&visits,7,1,0));
    CHECK(!mmx4_coop_view_spawn_allowed(&visits,7,0,0));
    CHECK(!mmx4_coop_view_spawn_allowed(&visits,MMX4_COOP_PLACEMENTS,1,0));
    /* Every table address of the disc, stages 0..12. Eight are not a multiple
     * of eight; rejecting those left their stages without a wider scan. */
    static const uint32_t tables[]={0x800f4a70,0x800f4ca8,0x800f5020,0x800f5200,0x800f55f8,
        0x800f5860,0x800f6138,0x800f6308,0x800f66b4,0x800f6854,0x800f6ad8,0x800f6e78,0x800f7218,
        0x800f7480,0x800f76b8,0x800f7960,0x800f7ac4,0x800f7d3c,0x800f8184,0x800f81ec,0x800f848c,
        0x800f855c,0x800f87e0,0x800f88f0};
    for(unsigned i=0;i<sizeof tables/sizeof *tables;++i)CHECK(mmx4_placement_table_valid(tables[i]));
    CHECK(!mmx4_placement_table_valid(0));          /* Sections 9-1 and 10-1. */
    CHECK(!mmx4_placement_table_valid(0x800f7d3eu));
    CHECK(!mmx4_placement_table_valid(0x80200000u));
    CHECK(mmx4_placement_table_pointer(8,1)==0x800f440cu);
    CHECK(!mmx4_placement_table_pointer(-1,0) && !mmx4_placement_table_pointer(15,0) &&
          !mmx4_placement_table_pointer(0,2) && !mmx4_placement_table_pointer(0,-1));
    /* Slash Beast's train starts at camera 48 and its first Mettaur waits at
     * 419,331: outside the original window, inside every wider one. */
    PSXPlacementRect window=mmx4_placement_window(48,248,0,0);
    CHECK(window.left==0 && window.right==416 && window.top==200 && window.bottom==536);
    CHECK(!psx_placement_contains(window,419,331));
    CHECK(psx_placement_contains(mmx4_placement_window(48,248,48,58),419,331));
    /* At a room's end the picture shows more on one side than on the other. */
    window=mmx4_placement_window(48,248,48,58);
    CHECK(window.left==-48 && window.right==474 && window.top==200 && window.bottom==536);
    window=mmx4_placement_window(32600,-32760,533,533);
    CHECK(window.right==32767 && window.top==-32768);
    /* The outer 32 pixels repeat while the camera moves towards them. */
    PSXPlacementRect edge[2],around=mmx4_placement_window(1000,248,106,106);
    CHECK(mmx4_placement_wider(around,64,0).right==around.right+64 && mmx4_placement_wider(around,64,0).top==around.top);
    CHECK(mmx4_placement_wider(window,64,8).right==32767 && mmx4_placement_wider(window,0,8).bottom==window.bottom+8);
    CHECK(mmx4_placement_edges(around,0,0,edge)==0);
    CHECK(mmx4_placement_edges(around,3,0,edge)==1 && edge[0].left==1000+336+106 && edge[0].right==1000+368+106 &&
          edge[0].top==200 && edge[0].bottom==536);
    CHECK(mmx4_placement_edges(around,-3,0,edge)==1 && edge[0].left==1000-48-106 && edge[0].right==1000-16-106);
    CHECK(mmx4_placement_edges(around,1,-1,edge)==2 && edge[1].top==200 && edge[1].bottom==232 &&
          edge[1].left==around.left && edge[1].right==around.right);
    CHECK(mmx4_placement_edges(around,0,1,edge)==1 && edge[0].top==504 && edge[0].bottom==536);
    CHECK(mmx4_placement_prefetched(0,15) && mmx4_placement_prefetched(2,0));
    CHECK(mmx4_placement_prefetched(3,23) && mmx4_placement_prefetched(3,30));
    CHECK(mmx4_placement_prefetched(4,2) && mmx4_placement_prefetched(4,8));
    CHECK(!mmx4_placement_prefetched(3,0) && !mmx4_placement_prefetched(3,6));   /* Controllers. */
    CHECK(!mmx4_placement_prefetched(3,33) && !mmx4_placement_prefetched(4,19)); /* Generators. */
    CHECK(!mmx4_placement_prefetched(5,24) && !mmx4_placement_prefetched(7,3));
    puts("mmx4_coop_views_test: PASS");
    return 0;
}
