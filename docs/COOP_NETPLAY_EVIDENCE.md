# X4 co-op private netplay evidence

Validated on Windows/NVIDIA OpenGL on 2026-10-08 with the original local X4
disc and `openbios.bin`. The script is
`tools/test_mmx4_coop_netplay.py`; it creates private loopback peers, copied
executables, an empty offline mod catalog, independent configuration/saves,
and owned process handles. It uses host-layer controller inputs, not native
RAM writes, snapshots or simulation-layer overrides. No public rooms are used.

## Observed matrix

| Campaign | Transport | Result | Private report |
| --- | --- | --- | --- |
| X | Delay-sync, input delay 2 | Passed | `.cache/mmx4-coop-netplay/20261008T213148Z-0ad2fe80/report.json` |
| Zero | Delay-sync, input delay 2 | Passed | `.cache/mmx4-coop-netplay/20261008T213240Z-3c58770f/report.json`, `delay-zero` case |
| X | Delay-sync plus 25ms receive delay and ±10ms jitter per peer | Passed | `.cache/mmx4-coop-netplay/20261008T213756Z-e3f20748/report.json`, `jitter-x` case |
| Zero | Delay-sync plus 25ms receive delay and ±10ms jitter per peer | Passed | Same report, `jitter-zero` case |

The delay cases used executable SHA-256
`79a656a886df8c8a8084f7ace8121372d1b1edd4d47342c3a9996607fa287c2e`.
Both final jitter cases used the later executable
`d9951fb143db8a046bfdb3f70f6b8237b72323a4297e7cb17b361d6fe5684de9`,
which includes lifecycle capture before native section clearing. The reports
retain launch arguments, ports, executable/configuration/BIOS hashes, states,
and owned PIDs. Private screenshots and logs are excluded from commits.

All passing cases reached native intro gameplay (`PLAY=6`), enrolled both
characters with the expected campaign ownership, and observed independent
movement on both peers. Square was held during movement and normal session
inputs were compared afterward; this script does not prove enemy damage.
Each seat opened its own native pause menu, froze the second gameplay pass,
and closed that menu. The final jitter reports record native MENU main state
1 (interactive), 2 (closing), then normal gameplay. Core and host gameplay
CRCs agree at every common logged simulation tick, with fresh matched samples
after each movement and menu phase. Final matched checkpoints reached tick
3359 for X and 3132 for Zero. Both surviving peers reported the original
runtime's disconnect reason after the script stopped only its owned guest.
All owned processes have exited.

## Profile and presentation policy

Actual software and Vulkan netplay launches returned failure before guest
boot, explaining that this profile requires OpenGL retained textures. Each
pair deliberately used different offline preferences: host 16:9/software/
1080p and guest 21:9/Vulkan/720p. Explicit CLI OpenGL selects the supported
backend; trusted activation selects fixed 4:3. The final runs verify actual
OpenGL scales 5x and 3x, while software at 1x remains authoritative for VRAM
and CRCs. Both jitter logs confirm the recomp-net link simulator engaged and
held packets; environment configuration alone is not accepted as evidence.

Retained banks affect the GL image. Ordinary guest VRAM is still sampled by
software authority, following the X6 approach. This proves state agreement
across these presentation settings, not equality of retained-bank graphics
and authoritative VRAM. Captured menus need separate visual review.

Framework validation passed 11 selected policy/regression CTests. Real
OpenGL readback checks passed 312 assertions at 1x and 321 at 4x, including
explicit active-profile permission for banks in dual-raster mode and original
VRAM sampling by software with a retained bank selected. Actual build flags
also passed syntax checks for `main.cpp` and `gpu_gl_renderer.c`.

## Failures retained during validation

The first private run caught host-layer virtual devices being ignored by
headless netplay sampling; framework commit `1e33761d` routes them through
normal local capture. The next reached gameplay but refused bank enrollment
under dual-raster rendering. Framework commit `dfd29f76` adds explicit trusted
OpenGL/bank policy, retaining software authority. Failed reports remain in
the private evidence directory.

An earlier Zero jitter run remained in the native menu after a six-simulation-
tick close pulse. Both peers stayed synchronized. The driver now waits for
MENU main 1 and holds Start until native main 2 or gameplay is observed;
both campaigns passed with recorded native transitions. It does not force
menu state or waive failure checks. The original failure is retained in the
`20261008T213240Z-3c58770f` report's `jitter-zero` case.

## Limits and further qualification

The two-peer script qualifies intro inputs, menus, profile policy, state
agreement and disconnect. Stage loading, combat, tanks, death/respawn, bikes,
and story progression have separate native or fixture evidence. It is not a
two-peer stage-clear matrix or an exhaustive network soak test.

The title host digest includes canonical hidden seat snapshots and the
pending projection/lifecycle state. Native nested calls can yield at VBlank.
Their host-stack CPU/PAD restoration continuations are not fully serialized
into the digest, so this is not proof of every possible future machine state.
The profile uses delay-sync and refuses rollback, savestates and rewind.
Compatibility revision changes, or execution-contract source hashes, must
identify incompatible compiled co-op logic; profile policy hashing alone
does not hash the implementation of a callback.

## Resumed candidate, 2026-10-08

The door/Select lifecycle changes use compatibility revision
`mmx4-coop-delay-v2` plus a 160-bit source-contract fingerprint of the co-op
callbacks, headers and hook configuration. This prevents incompatible
callback implementations from advertising the same trusted profile identity.

One focused two-peer jitter run passed for each campaign on the exact same
candidate executable. Both independently controlled actors, both native menu
owners, core/mod CRC agreement and peer disconnect passed with 25 ms simulated
latency and 10 ms jitter. Final matching samples were tick 3328 for X and tick
3104 for Zero. The private report is
`.cache/mmx4-coop-netplay/resumed-candidate-20261008/report.json`.
Executable SHA256:
`a9758f53f6d365b6ac6b8850f7e2071992c252e4990e3b7ee23fe66591b458f4`.
All seven game CTests passed. The owner requested focused validation of the
co-op integration; broader transport qualification belongs to the established
netplay engine. These checks do not claim an online stage-clear matrix.

## X5 state-copy optimization, 2026-10-11

X5's c021463 optimization also applies to X4's player and independent camera
contexts. Copy aligned guest words through the existing runtime accessors,
with byte prefixes/tails and explicit little-endian host buffers. This reduces
one native camera copy from252 to63 accesses in each direction. Host stores
still use the normal invalidation and render-pass journal paths. Native player
updates, devices, guest timing and snapshot layouts are unchanged. The new
source/header participates in the co-op compatibility fingerprint.

`tools/measure_mmx4_coop_performance.py` measures private, hidden, paced LAN
peers at1080p with normal BIOS HLE and restoration hashes disabled by default.
Native input separates the views, activates distant enemies and rejoins them;
the existing sandbox fault and core/mod agreement checks remain active.
`--invulnerable` is an explicit synchronized development fixture, requiring
`MMX4_COOP_NETPLAY_DEBUG`; it is not a release setting or a gameplay change.

QA-perf-byte-90's healthy distant window measured53.5-53.6Hz versus59.5-60Hz
in QA-perf-word-91. The latter's later return-window death invalidates that
complete run, so those figures qualify only the healthy sampled windows.
The stable invulnerable controls, QA-perf-byte-invuln-92 and
QA-perf-word-invuln-93, both complete around60Hz with matching core/mod samples
through4693/4678. CPU reductions vary by seat/window; do not infer a universal
frame-rate gain from the copy-count reduction.

QA-perf-word-verify-94 separately enables full restoration hashes. It passes
separation/rejoin and matching state through3797, with no RAM/VRAM, nesting or
device faults. Those diagnostic redraws cost15-18ms and run around36-39Hz;
they are not production performance. All22 Windows checks and the Linux
memory/camera checks pass. Inspected independent images retain each seat's
own body, HUD, scenery and enemies. Wider stage/network performance remains
for playtesting; these are loopback and controlled intro qualifications.

## Release build qualification, 2026-12-26

Versions 1.0.38-alpha.1 and 1.0.38 refused to start online. The host profile
catalog still named the 1.0.37 build: another engine identity, and the bundled
OpenBIOS before it was re-pinned (checksum `c4daeb88`, now `c4daf192`).

Revision 2 of `mmx4.win64.enhanced.release` and `mmx4.linux64.enhanced.release`
names execution identity
`ddef255d7a92a841ba977b8954ccde14e74ce8fb61a68b51f49f29b7813c8b11`
(psxrecomp `f7feb009`). Each platform's finished release package was run as two
hidden players on one computer, delay-sync, input delay 2, ordinary player
route, keyboard input only, different inputs for each player:

| Package | Compiler | Ticks | Digest sets compared | Mismatches |
| --- | --- | --- | --- | --- |
| Windows ZIP | MinGW GCC 15.2.0 | 17568 | 550 | 0 |
| Linux AppImage (WSL Ubuntu) | GCC 13.3.0 | 10528 | 330 | 0 |

A set holds the core digest and its eleven parts; both players log one every 32
ticks. The engine also exchanges the core digest of every tick and reported no
difference in either run. Both runs played X and Zero through the first section
of the intro stage and into the second, with deaths and restarts; the Windows
run also passed through a game over. Neither cleared the stage. Two computers,
the online lobby and a match between Windows and Linux were not run.

The catalog names one exact build. After a new engine pin or a change to
compiled title code, repeat these runs before changing it.

## Windows Light Armor playtest, 2026-12-28

Windows profile revision 3 pins the MinGW GCC 15.2.0 build to execution
identity `d997b5b13eee93ed9adf95135819e7f8f5fb4285860278ae5990b2242afdecd2`
with psxrecomp `229ab6d9` and the bundled OpenBIOS. The tested 1.0.39
playtest ZIP has SHA-256
`b18edecc7729cdfbbcbd0ca4724703924a7a07b0ab8206e22cb69ab5f9545134`.

Two isolated copies ran on one Windows PC over direct LAN using localhost,
delay sync and two ticks of input delay. Separate scripted pad inputs drove
X and Zero through intro-stage combat. All 226 digest sets matched from
tick 0 through tick 7200 inclusive. Both players exited normally. This check
covers the default co-op configuration. It does not establish compatibility
across machines or platforms. Linux remains at revision 2.

## Windows classic armor playtests, 2026-12-30

Windows profile revision 4 uses MinGW GCC 15.2.0, psxrecomp `c446068e`,
the bundled OpenBIOS and execution identity
`7165ec31350c34a1c3fc3598b3714e927185107a81324c922473af4ddca91f8b`.

| Co-op loadout | Game commit | Windows 1.0.39 playtest ZIP SHA-256 |
| --- | --- | --- |
| Giga Armor | `7341b83` | `c66095e0e370029f05bf9e455349e73eac91a912ce8de8f6aaac93e814798c94` |
| Max Armor with Gold Hyper Chip | `5e9564e` | `0d3d9dd4100eb5ae17691b9815a3c003d89ebd0ebf64895e0940917d0d951405` |

Each session ran two isolated copies of the same package on one Windows
PC with direct LAN over localhost, delay sync and two ticks of input delay.
Separate pad scripts drove X and Zero in the intro stage. All 226 recorded
digest sets matched between peers from tick 0 through 7200 in each session.
Both peers exited normally in both sessions. The second build also limits
upward dashes at the top of fixed-height rooms. These results cover
same-build Windows play only. Linux remains at revision 2.
