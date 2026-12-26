# Title tests. Standalone, or part of a -DBUILD_TESTING=ON title build:
#   cmake -S tests -B build/tests -G Ninja && cmake --build build/tests
#   ctest --test-dir build/tests --output-on-failure
# Every tests/test_* file must be registered here. Configuration fails for one
# that is not, so moving the title's build cannot silently drop its tests.
cmake_minimum_required(VERSION 3.20)
project(MegaManX4Tests C CXX)
get_filename_component(MMX4_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT PSXRECOMP_ROOT)
    set(PSXRECOMP_ROOT "${MMX4_ROOT}/psxrecomp" CACHE PATH "Shared PSX engine")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
enable_testing()
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
find_package(Threads REQUIRED)
include("${PSXRECOMP_ROOT}/cmake/SharedCoreIntegration.cmake")
if(NOT TARGET recomp-image-core::core)
    psx_shared_core(recomp-image-core)
endif()

set(MMX4_MODS "${MMX4_ROOT}/src/mods")
set(MMX4_ENGINE "${PSXRECOMP_ROOT}/runtime/src")
set(MMX4_PACKAGES "${MMX4_ROOT}/mods/preloaded/packages")
set(MMX4_DISC_EXE "${MMX4_ROOT}/mmx4/SLUS_005.61")
set(MMX4_REGISTERED "")

# mmx4_test(<name> <test source> [MODS <title sources>] [ENGINE <engine sources>]
#           [LIBS <libraries>] [ARGS <arguments>])
function(mmx4_test name source)
    cmake_parse_arguments(T "" "" "MODS;ENGINE;LIBS;ARGS" ${ARGN})
    list(TRANSFORM T_MODS PREPEND "${MMX4_MODS}/")
    list(TRANSFORM T_ENGINE PREPEND "${PSXRECOMP_ROOT}/runtime/")
    add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${source}" ${T_MODS} ${T_ENGINE})
    target_include_directories(${name} PRIVATE "${MMX4_MODS}"
        "${PSXRECOMP_ROOT}/runtime/include" "${PSXRECOMP_ROOT}/recompiler/include"
        "${PSXRECOMP_ROOT}/recompiler/lib/toml11")
    target_link_libraries(${name} PRIVATE recomp-mod-core::core ${T_LIBS})
    add_test(NAME ${name} COMMAND ${name} ${T_ARGS})
    set(MMX4_REGISTERED ${MMX4_REGISTERED} ${source} PARENT_SCOPE)
endfunction()
function(mmx4_python_test name source)
    add_test(NAME ${name} COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/${source}" ${ARGN})
    set(MMX4_REGISTERED ${MMX4_REGISTERED} ${source} PARENT_SCOPE)
endfunction()

mmx4_test(mmx4_coop_background_test test_mmx4_coop_background.c MODS mmx4_coop_views.c)
mmx4_test(mmx4_coop_memory_test test_mmx4_coop_memory.c MODS mmx4_coop_memory.c)
mmx4_test(mmx4_coop_texture_cache_test test_mmx4_coop_texture_cache.c MODS mmx4_coop_texture_cache.c)
mmx4_test(mmx4_cheats_test test_mmx4_cheats.c MODS mmx4_cheats.c)
mmx4_test(mmx4_nightmare_zero_test test_mmx4_nightmare_zero.c MODS mmx4_nightmare_zero.c)
mmx4_test(mmx4_coop_debug_protocol_test test_mmx4_coop_debug_protocol.c MODS mmx4_coop_debug_protocol.c)
mmx4_test(mmx4_coop_assets_test test_mmx4_coop_assets.c MODS mmx4_coop_assets.c)
mmx4_test(mmx4_coop_audio_test test_mmx4_coop_audio.c MODS mmx4_coop_audio.c mmx4_coop_assets.c)
mmx4_test(mmx4_coop_combat_test test_mmx4_coop_combat.c MODS mmx4_coop_combat.c mmx4_coop_views.c)
mmx4_test(mmx4_coop_lifecycle_test test_mmx4_coop_lifecycle.c)
mmx4_test(mmx4_coop_views_test test_mmx4_coop_views.c MODS mmx4_coop_views.c)
mmx4_test(mmx4_coop_split_test test_mmx4_coop_split.c
    MODS mmx4_coop_split.c mmx4_coop_views.c mmx4_coop_memory.c)
mmx4_test(mmx4_coop_web_test test_mmx4_coop_web.c MODS mmx4_coop_web.c)
mmx4_test(mmx4_coop_bosses_test test_mmx4_coop_bosses.c MODS mmx4_coop_bosses.c mmx4_coop_assets.c)
mmx4_test(mmx4_coop_balance_test test_mmx4_coop_balance.c MODS mmx4_coop_balance.c)
mmx4_test(mmx4_coop_assessment_test test_mmx4_coop_assessment.c
    MODS mmx4_coop_assessment.c mmx4_coop_memory.c)
# The real catalog against its own pinned build, and against any other build.
foreach(MMX4_CASE IN ITEMS profile profile_other_build)
    mmx4_test(mmx4_coop_host_${MMX4_CASE}_test test_coop_host_profile.c
        MODS mmx4_coop_host_profile.c ENGINE src/psx_sha256.c)
    target_include_directories(mmx4_coop_host_${MMX4_CASE}_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(mmx4_coop_host_${MMX4_CASE}_test PRIVATE PSX_NO_DEBUG_TOOLS=1
        "MMX4_BUNDLED_BIOS=\"${PSXRECOMP_ROOT}/bios/openbios.bin\""
        "PSX_EXECUTION_PROFILE_CONFIG=\"mmx4_host_profile_fixture.h\"")
endforeach()
target_compile_definitions(mmx4_coop_host_profile_other_build_test PRIVATE
    EXPECT_REFUSAL=1 EXPECT_EXECUTION_MISMATCH=1)
mmx4_test(mmx4_diagnostics_test test_mmx4_diagnostics.cpp LIBS Threads::Threads
    ARGS "${CMAKE_CURRENT_BINARY_DIR}/diagnostics-qa")
mmx4_test(mmx4_diagnostic_writer_test test_mmx4_diagnostic_writer.cpp LIBS Threads::Threads
    ARGS "${CMAKE_CURRENT_BINARY_DIR}/diagnostic-writer-qa")
mmx4_test(mmx4_community_assets_test test_community_assets.cpp ENGINE src/psx_sha256.c
    ARGS "${MMX4_PACKAGES}/mmx4.community-patches/1.0.0/assets.x4delta")
mmx4_test(mmx4_localization_assets_test test_localization_assets.cpp
    MODS mmx4_localization.cpp mmx4_community_patches.cpp mmx4_asset_tables.cpp
    ENGINE src/native_text.cpp third_party/json11/json11.cpp src/mod_media.cpp
        src/iso_reader.cpp src/cue_sheet.cpp src/psx_sha256.c
    LIBS recomp-image-core::core)
# Both languages with every community patch subset. The message banks are rebuilt
# from the catalogs; with the player's disc the whole archives are checked too.
set(MMX4_TRANSLATION_ARGS --translation-community
    "${MMX4_PACKAGES}/mmx4.community-patches/1.0.0/assets.x4delta"
    "${MMX4_PACKAGES}/mmx4.localization/1.0.0/catalog/es.json"
    "${MMX4_PACKAGES}/mmx4.localization/1.0.0/catalog/pt-br.json")
add_test(NAME mmx4_translation_community_test
    COMMAND mmx4_localization_assets_test ${MMX4_TRANSLATION_ARGS})
find_file(MMX4_DISC_CUE "Mega Man X4.cue" DOC "Player's original USA disc for asset tests"
    PATHS "${MMX4_ROOT}/mmx4" NO_DEFAULT_PATH)
if(MMX4_DISC_CUE)
    add_test(NAME mmx4_translation_community_disc_test
        COMMAND mmx4_localization_assets_test ${MMX4_TRANSLATION_ARGS} "${MMX4_DISC_CUE}")
endif()
mmx4_test(mmx4_preloaded_mods_test test_preloaded_mods.cpp
    MODS mmx4_stage_escape_plugin.c mmx4_boss_rush_skip_plugin.c
    ENGINE src/mod_packages.cpp src/mod_media.cpp src/iso_reader.cpp src/disc_path.cpp
        src/cue_sheet.cpp src/crc32.c src/psx_sha256.c
    LIBS recomp-image-core::core
    ARGS "${MMX4_ROOT}/mods/preloaded")
mmx4_test(mmx4_disc_identity_test test_disc_identity.cpp
    ENGINE src/mod_packages.cpp src/mod_media.cpp src/iso_reader.cpp src/disc_path.cpp
        src/cue_sheet.cpp src/crc32.c src/psx_sha256.c
    LIBS recomp-image-core::core
    ARGS "${MMX4_ROOT}/mods/preloaded")
include("${PSXRECOMP_ROOT}/cmake/psx_sha256_file.cmake")
psxrecomp_sha256_file(mmx4_preloaded_mods_test)

mmx4_test(mmx4_startup_log_test test_mmx4_startup_log.cpp MODS mmx4_startup_log.cpp
    LIBS Threads::Threads ARGS "${CMAKE_CURRENT_BINARY_DIR}/startup-log-qa")
target_compile_definitions(mmx4_startup_log_test PRIVATE MMX4_STARTUP_LOG_TEST=1)
set(MMX4_STARTUP_CASES closed unavailable pointer-unavailable)
if(WIN32)
    list(APPEND MMX4_STARTUP_CASES detached null invalid tee detached-pointer-unavailable)
endif()
foreach(MMX4_CASE IN LISTS MMX4_STARTUP_CASES)
    add_test(NAME mmx4_startup_log_${MMX4_CASE}_test COMMAND mmx4_startup_log_test
        "${CMAKE_CURRENT_BINARY_DIR}/startup-log-${MMX4_CASE}-qa" ${MMX4_CASE})
endforeach()

# These read the player's own extracted executable when it is present.
if(EXISTS "${MMX4_DISC_EXE}")
    add_test(NAME mmx4_cheats_native_contract_test COMMAND mmx4_cheats_test "${MMX4_DISC_EXE}")
    add_test(NAME mmx4_story_native_contract_test COMMAND mmx4_coop_bosses_test "${MMX4_DISC_EXE}")
endif()

mmx4_python_test(mmx4_fmv_import_test test_fmv_import.py)
mmx4_python_test(mmx4_translation_mod_test test_translation_mod.py)
mmx4_python_test(mmx4_diagnostic_replay_prepare_test test_replay_mmx4_diagnostics.py)
mmx4_python_test(mmx4_release_config_test test_release_config.py)
mmx4_python_test(mmx4_playtest_save_test test_prepare_mmx4_playtest_save.py)
mmx4_python_test(mmx4_coop_hook_registration_test test_mmx4_coop_hook_registration.py)
mmx4_python_test(mmx4_coop_netplay_harness_test test_mmx4_coop_netplay_harness.py)
mmx4_python_test(mmx4_coop_netplay_runtime_test test_mmx4_netplay_runtime.py)
mmx4_python_test(mmx4_mod_hook_sites_test test_mod_hook_sites.py)

set(MMX4_GENERATED "${MMX4_ROOT}/build/generated/game" CACHE PATH "Regenerated X4 game code")
if(EXISTS "${MMX4_GENERATED}")
    add_test(NAME mmx4_vwait_contract COMMAND "${Python3_EXECUTABLE}"
        "${PSXRECOMP_ROOT}/runtime/tests/native_wait_caller.py"
        --framework "${PSXRECOMP_ROOT}" --cc "${CMAKE_C_COMPILER}"
        --generated "${MMX4_GENERATED}"
        --contract "${CMAKE_CURRENT_SOURCE_DIR}/vwait_contract.json")
    set_tests_properties(mmx4_vwait_contract PROPERTIES SKIP_RETURN_CODE 77 RUN_SERIAL TRUE)
endif()

# Actual texture-bank sampling, blend order and readbacks need the title
# build's SDL3 and OpenGL, so they exist only inside a full title build.
set(MMX4_TITLE_BUILD_ONLY test_mmx4_sprite_atlas_gl.c test_mmx4_gl_tiers.py)
if(PSX_SDL3 AND PSX_SDL_LIBRARIES)
    find_package(OpenGL QUIET)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT MMX4_GL_TEST_IPO OUTPUT MMX4_IPO_LOG LANGUAGES C)
endif()
if(TARGET OpenGL::GL AND (MMX4_GL_TEST_IPO OR NOT WIN32))
    foreach(MMX4_GL_TIER IN ITEMS lle hle)
        set(MMX4_GL_TARGET mmx4_sprite_atlas_gl_test)
        if(MMX4_GL_TIER STREQUAL "hle")
            set(MMX4_GL_TARGET mmx4_sprite_atlas_gl_hle_test)
        endif()
        mmx4_test(${MMX4_GL_TARGET} test_mmx4_sprite_atlas_gl.c
            ENGINE src/gpu_sw_renderer.c src/render_pass_plan.c src/psx_openxr.c
                src/render_thread.c src/present_thread.c src/gpu_render.c src/host_overlay.c
            LIBS ${PSX_SDL_LIBRARIES} OpenGL::GL)
        target_include_directories(${MMX4_GL_TARGET} PRIVATE
            "${MMX4_ENGINE}" "${PSXRECOMP_ROOT}/runtime/tests")
        target_compile_definitions(${MMX4_GL_TARGET} PRIVATE
            PSX_SDL3=1 PSX_NO_DEBUG_TOOLS=1 GL_SILENCE_DEPRECATION=1
            "PSX_GL_BATCH_HLE=$<STREQUAL:${MMX4_GL_TIER},hle>")
        set_property(TARGET ${MMX4_GL_TARGET} PROPERTY
            INTERPROCEDURAL_OPTIMIZATION ${MMX4_GL_TEST_IPO})
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${MMX4_GL_TARGET} PRIVATE -ffunction-sections -fdata-sections)
            if(NOT APPLE)
                target_link_options(${MMX4_GL_TARGET} PRIVATE -Wl,--gc-sections)
            endif()
        endif()
        if(NOT WIN32)
            target_link_libraries(${MMX4_GL_TARGET} PRIVATE m)
        endif()
        set_tests_properties(${MMX4_GL_TARGET} PROPERTIES SKIP_RETURN_CODE 77 RUN_SERIAL TRUE)
    endforeach()
    mmx4_python_test(mmx4_gl_tiers_test test_mmx4_gl_tiers.py
        "$<TARGET_FILE:mmx4_sprite_atlas_gl_test>" "$<TARGET_FILE:mmx4_sprite_atlas_gl_hle_test>")
    set_tests_properties(mmx4_gl_tiers_test PROPERTIES SKIP_RETURN_CODE 77 RUN_SERIAL TRUE)
endif()

file(GLOB MMX4_TEST_FILES CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_*")
list(REMOVE_ITEM MMX4_TEST_FILES ${MMX4_REGISTERED} ${MMX4_TITLE_BUILD_ONLY})
if(MMX4_TEST_FILES)
    message(FATAL_ERROR "Unregistered title tests: ${MMX4_TEST_FILES}")
endif()
