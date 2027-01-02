X4 wide enemy follow-up
======================
Original intro placements include ordinary enemy type 0x31; the old supplemental
filter rejected every type >=0x20. All authored types in ordinary allocation
categories 0..2 now use their original factories; scripted categories stay native.
Only newly exposed strips are scanned. Successful placement visits remain latched
through the extended activation area, preventing kills from reallocating there.
The bitmap and previous view are allocated in snapshotted mod memory; original
placement reset 0x80028DB4 clears them on stage/death reset. Original successful
latch instruction 0x80029284 (0xA2620000) supplies the guarded visit observation.
Original actor lifetimes/drawing use the existing widened native bounds.
Shared rectangle exposure helper lives in psxrecomp, not a copied game utility.
Latest merged shared cycle-scale mechanism uses guest_cycle_scale=2 during main
state6 gameplay only; CPU work is half charged while VBlank/CD/SPU keep time.
1080p Adaptive and resident ARC loader remain enabled; interpolation stays hidden.
Owner accepted the wide-view enemy/performance follow-up.

Owner accepted enemy/performance follow-up. One remaining prop repair: original
category4/type4 handler800C081C installs the destructible doorway hitbox and HP.
Only that verified prop type joins the extended placement/visit scan; scripted
encounters remain on the native scanner. OpenBIOS is the current review default.

Owner subsequently accepted X4 gameplay, with searchlights as the final repair.
The category3/type7 intro controller800B6C9C now supplements its original
scanner800B6EB4 over each layer's full adaptive rectangle. This small separate
twelve-record table uses its native latches, allocation failure handling and
category6 beam actors. Beam visibility800D4024 widens only its original X tests;
Y, animation and geometry stay native. Stationary aspect changes are handled
without guest bookkeeping or a new save-state layout. Both hooks are inert at
4:3. Focused OpenBIOS intro validation proved two beams visible beyond the old
4:3 bounds and correct 4:3/wide switching. Owner authorizes agent validation
for this final repair and merging the complete accepted campaign to master.

Stages without a wide scan, and enemies lost at its edge
--------------------------------------------------------
Placement tables are four-byte aligned; only their records are eight bytes long.
The wide scan required an eight-byte aligned table, so it never ran in sections
4-0, 4-1, 8-0, 8-1, 9-0, 10-0, 11-0 and 11-1. A refused table now counts as
`mmx4.renderer.placement-table-rejected`.

The window starts 48 pixels outside the view, but many enemies remove themselves
at 32 (8002B1E8 with 0x20). The original 80028E24 repeats its outer 32-pixel
strip on every frame the camera moves towards it, so such an enemy is created
again until it is close enough to stay. The wide scan looked at each strip once
and the visit latch refused the repeat: at walking speed those enemies never
appeared. The outer strips now release the latch and repeat, as in the original
(`mmx4_placement_edges`, also used by the split co-op views).

`mmx4_placement_prefetched` lists the kinds created early: enemies, items, and
objects that only draw themselves and wait for a touch or a shot (crates, doors,
capsules, teleporters, pickups, the Ride Armor). Controllers, generators and the
bosses in `placement_is_boss` keep the original scan.

Enemies that act outside the picture
------------------------------------
`psx_mod_widescreen_x_margin` is the most one side can ever show: both extra
widths, because the picture moves to one side at a room's end. Creation, the
lifetime test 8002B1E8 and the draw test 8002B318 used it on both sides all the
time. Laser turrets and walkers only act once the draw test passes, at 32 pixels
outside the original view. In the middle of a room they passed it up to 85 pixels
outside the picture at 16:9 and 152 at 21:9. It showed most in the eight sections
that got the wide scan in 1.0.39, above all Final Weapon 1: turrets there fired
from 69 and 152 pixels outside, and now from at most 34.

`mmx4_widescreen_reveal` now gives what each side really shows, from the camera
and the room's limits, and all three use it. Creation still starts 48 pixels
outside the visible edge, so nothing appears inside the picture. Both tests are
symmetric, so the actor is moved by half the difference while they look.
Sprites on a background layer keep the full margin: their layer scrolls by its
own limits. Split cameras run both tests and the scan once per player.

Bits 4 to 6 of a placement's latch ask for an earlier start: 80028FEC moves the
strip ahead of the camera out by the distance at 800F4332. The wide scan passed
no direction and ignored them. It now looks for each distance separately.
