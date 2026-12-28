#ifndef MMX4_COOP_HOST_PROFILE_H
#define MMX4_COOP_HOST_PROFILE_H
#include "mod_netplay.h"

/* The compilers of the two release builds that two real players ran. */
#if defined(__GNUC__) && !defined(__clang__) && defined(__x86_64__) && \
    ((defined(_WIN32) && defined(_WIN64) && defined(__MINGW64__) && \
      __GNUC__ == 15 && __GNUC_MINOR__ == 2 && __GNUC_PATCHLEVEL__ == 0) || \
     (defined(__linux__) && __GNUC__ == 13 && __GNUC_MINOR__ == 3 && __GNUC_PATCHLEVEL__ == 0))
#define MMX4_HOST_COMPILER 1
#else
#define MMX4_HOST_COMPILER 0
#endif

#if defined(__linux__)
#define MMX4_HOST_PROFILE "mmx4.linux64.enhanced.release"
#define MMX4_HOST_ABI "linux-gnu-gcc13.3.0"
#define MMX4_HOST_REVISION 2u
#define MMX4_HOST_POLICY_VERSION "/v2"
#define MMX4_HOST_EXECUTION "ddef255d7a92a841ba977b8954ccde14e74ce8fb61a68b51f49f29b7813c8b11"
#else
#define MMX4_HOST_PROFILE "mmx4.win64.enhanced.release"
#define MMX4_HOST_ABI "win64-mingw-gcc15.2.0"
#define MMX4_HOST_REVISION 3u
#define MMX4_HOST_POLICY_VERSION "/v3"
#define MMX4_HOST_EXECUTION "d997b5b13eee93ed9adf95135819e7f8f5fb4285860278ae5990b2242afdecd2"
#endif
/* The exact simulation those players ran: docs/COOP_NETPLAY_EVIDENCE.md. The
 * values change with the engine pin and with compiled title code; qualify the
 * new build before replacing them. Release packaging refuses a stale one. */
#define MMX4_HOST_BIOS_WORDSUM 0xc4daf192u /* the bundled OpenBIOS */
#define MMX4_HOST_POLICY MMX4_HOST_PROFILE MMX4_HOST_POLICY_VERSION ";kernel=openbios-compiled;abi=" MMX4_HOST_ABI ";execution=" MMX4_HOST_EXECUTION ";cpu=x64-portable-known;fp=2;bios=OPENBIOS:c4daf192;overlays=interpreted-sealed;manifest=sha256-v1;artifact=exact;seats=2;rollback=off;renderer=retained-opengl;aspect=4:3;debug=off;route=normal"

int mmx4_coop_host_profiles(const PSXModNetplayHostStartup *, PSXHostProfileCatalog *);
#endif
