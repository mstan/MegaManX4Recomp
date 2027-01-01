#ifndef MMX4_COOP_VIEWS_H
#define MMX4_COOP_VIEWS_H
#include <stdint.h>
#include "mod_visible_placements.h"

#define MMX4_COOP_PLACEMENTS 4096u

typedef struct {
    int32_t camera_x,camera_y;
    int left,right; /* Pixels the wide picture shows beyond the original view. */
} Mmx4CoopView;
typedef struct {
    int16_t world_x,world_y;
    unsigned active;
} Mmx4CoopViewActor;
typedef struct {
    int32_t minimum_x,maximum_x,minimum_y,maximum_y;
    int32_t left,right,top,bottom;
} Mmx4CoopViewBounds;
typedef struct {
    uint8_t seen[MMX4_COOP_PLACEMENTS/8u];
} Mmx4CoopViewVisits;

/* Address of the guest pointer to a section's placement table, 0 if none. */
uint32_t mmx4_placement_table_pointer(int stage,int section);
int mmx4_placement_table_valid(uint32_t table);
/* Whether a placement may be created as soon as the wide view needs it. */
int mmx4_placement_prefetched(unsigned category,unsigned type);
/* The original 48-pixel activation border around a picture that shows `left`
 * and `right` more pixels than the original view. */
PSXPlacementRect mmx4_placement_window(int camera_x,int camera_y,int left,int right);
PSXPlacementRect mmx4_placement_wider(PSXPlacementRect window,int x,int y);
/* The outer strips of that window on the sides the camera moves towards. */
unsigned mmx4_placement_edges(PSXPlacementRect window,int move_x,int move_y,PSXPlacementRect out[2]);
int mmx4_coop_views_requested(int online,const char *cameras);
uint8_t mmx4_coop_ride_draw_priority(uint8_t native,unsigned owner);
int mmx4_coop_camera_world_ready(unsigned mode,unsigned phase,unsigned primary_state,int scene_owner);
/* Seats (bit 0 = P1) whose movement away from the partner would leave the one
 * shared view. Positions are 16.16, left/right the pixels shown beyond the
 * original 320 on each side. */
unsigned mmx4_coop_team_held(const int32_t now[2],const int32_t old[2],int camera_x,int left,int right);
int mmx4_coop_view_death_bottom(int camera_y,int room_maximum_y);
int mmx4_coop_camera_scope_requested(int split,int ready,int first_alive,int second_alive,int scene_owner);
Mmx4CoopView mmx4_coop_view_follow(Mmx4CoopView previous,
    Mmx4CoopViewActor actor,Mmx4CoopViewBounds bounds);
unsigned mmx4_coop_view_regions(const Mmx4CoopView views[2],
    const Mmx4CoopViewActor actors[2],int scene_owner,
    PSXPlacementRect regions[2]);
int mmx4_coop_view_contains(const PSXPlacementRect *regions,unsigned count,
    int32_t position_x,int32_t position_y);
int mmx4_coop_view_beam_contains(Mmx4CoopView view,int position_x,int position_y,
    int start_x,int end_x,int start_y,int end_y,int margin);
unsigned mmx4_coop_view_nearest(const Mmx4CoopViewActor actors[2],
    int16_t position_x,int16_t position_y,unsigned preferred);
void mmx4_coop_view_visit_update(Mmx4CoopViewVisits *visits,unsigned index,
    int inside,int live);
int mmx4_coop_view_spawn_allowed(const Mmx4CoopViewVisits *visits,
    unsigned index,int inside,int live);
int mmx4_coop_view_prefetch_allowed(unsigned stage,unsigned section,
    unsigned category,unsigned kind,int minimum_x);
#endif
