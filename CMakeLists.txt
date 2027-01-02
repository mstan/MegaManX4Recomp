cmake_minimum_required(VERSION 3.20)
project(MegaManX4Recomp C CXX)
set(PSXRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/psxrecomp" CACHE PATH "Shared PSX engine")
# Engine work X4 does once instead of repeating: device time served where the
# game looks at it, guest memory reached directly, known calls made directly.
# All three need game and BIOS code from the pinned generators. They change the
# execution identity, so online co-op needs its qualification run again.
# -D<name>=OFF puts one back, e.g. to find which of them caused a fault.
set(PSX_OBSERVATION_TIME ON CACHE BOOL "Service machine time at declared observations")
set(PSX_DIRECT_GUEST_MEMORY ON CACHE BOOL "Inline ENHANCED scratchpad reads and unobserved CPU stores")
set(PSX_NATIVE_STATIC_CALLS ON CACHE BOOL "Resolve qualified static transfers before generic dispatch")
include("${PSXRECOMP_ROOT}/cmake/PsxTitle.cmake")
psxrecomp_add_title()
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
