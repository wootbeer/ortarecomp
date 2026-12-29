cmake_minimum_required(VERSION 3.20)
project(OrtaRecomp VERSION 0.1.27 LANGUAGES C CXX)

# Orta Recomp: a static recompilation of Panzer Dragoon Orta (Xbox).
#
# The executable always builds. When generated code is present in PDO_GEN_DIR
# (tools/recomp.py writes it there from your own default.xbe), it is compiled
# in together with the xboxrecomp kernel layer. Without it you get the
# launcher alone, which is enough to test the game-file setup.

# src/gfx/shaders_spv.h is made by tools/compile_shaders.py and committed;
# nothing remakes it at build time. It records a hash of the shader sources:
# a warning when they changed since (an old copy of ff.frag or vsh.vert
# embedded there fails at run time, every setup and program then drawn by the
# interpreter). Run tools/compile_shaders.py after changing a shader.
file(GLOB PDO_SHADER_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/shaders/*.vert"
                             "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/shaders/*.frag")
list(SORT PDO_SHADER_SOURCES)
set(PDO_SHADER_LISTING "")
foreach(shader ${PDO_SHADER_SOURCES})
    file(READ "${shader}" PDO_SHADER_TEXT)
    string(REPLACE "\r" "" PDO_SHADER_TEXT "${PDO_SHADER_TEXT}")
    string(SHA256 PDO_SHADER_HASH "${PDO_SHADER_TEXT}")
    get_filename_component(PDO_SHADER_NAME "${shader}" NAME)
    string(APPEND PDO_SHADER_LISTING "${PDO_SHADER_NAME}:${PDO_SHADER_HASH}\n")
endforeach()
string(SHA256 PDO_SHADERS_WANT "${PDO_SHADER_LISTING}")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/shaders_spv.h" PDO_SHADERS_HAVE
     LIMIT_COUNT 1 REGEX "sources sha256: [0-9a-f]+")
string(REGEX MATCH "sha256: ([0-9a-f]+)" PDO_SHADERS_HAVE "${PDO_SHADERS_HAVE}")
set(PDO_SHADERS_HAVE "${CMAKE_MATCH_1}")
if(NOT PDO_SHADERS_HAVE STREQUAL PDO_SHADERS_WANT)
    message(WARNING "src/gfx/shaders_spv.h is older than src/gfx/shaders/: run "
        "tools/compile_shaders.py (needs glslangValidator) and rebuild.")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PDO_SHADER_SOURCES}
             "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/shaders_spv.h")

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(PDO_RELEASE "A release build: no console window on Windows (tools/package.py)" OFF)
# On Android too: switching programs starts the app again in a new process
# (src/guest/relaunch.c, RelaunchActivity), as the PC builds restart theirs.
set(PDO_WITH_PD1_DEFAULT ON)
option(PDO_WITH_PD1 "Link in pd1.xbe's recompiled code when gen-pd1/ exists" ${PDO_WITH_PD1_DEFAULT})
# Diagnosis of code that behaves differently under MSVC: drop its huge-
# function optimisation (see pdo_generated_options), or give pd1's generated
# code extra flags of its own (e.g. /Od), leaving the rest as it is.
option(PDO_MSVC_HUGE "MSVC: /d2OptimizeHugeFunctions on the generated code" ON)
set(PDO_PD1_GEN_FLAGS "" CACHE STRING "Extra compiler flags for pd1's generated code only (diagnosis)")

# The C runtime linked in, so the exe needs no Visual C++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(PDO_GEN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/gen" CACHE PATH
    "Directory holding the generated C from tools/recomp.py")
set(PD1_GEN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/gen-pd1" CACHE PATH
    "Directory holding the generated C from tools/recomp.py --program pd1 (optional)")

# ── SDL3 (window, dialogs, file I/O, later rendering/audio/input) ────────

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
# Our changes to SDL (patches/SDL/), kept here only: the Vulkan objects
# behind SDL's GPU device, for frame generation (lsfg_present.cpp).
# Applied once; re-running configure finds them already in place, and a new
# patch makes the build configure again (CONFIGURE_DEPENDS).
find_package(Git QUIET)
file(GLOB PDO_SDL_PATCHES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/patches/SDL/*.patch")
list(SORT PDO_SDL_PATCHES)
foreach(patch ${PDO_SDL_PATCHES})
    execute_process(
        COMMAND ${GIT_EXECUTABLE} apply --reverse --check "${patch}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/external/SDL"
        RESULT_VARIABLE already OUTPUT_QUIET ERROR_QUIET)
    if(NOT already EQUAL 0)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} apply "${patch}"
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/external/SDL"
            RESULT_VARIABLE failed)
        if(failed)
            message(FATAL_ERROR "Could not apply ${patch} to external/SDL. "
                "Reset it with: git -C external/SDL checkout -- .")
        endif()
        message(STATUS "Orta Recomp: applied ${patch}")
    endif()
endforeach()
add_subdirectory(external/SDL EXCLUDE_FROM_ALL)

# CHD disc images (src/xiso.c): libchdr, static, without its tests.
set(CHDR_WANT_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_subdirectory(external/libchdr EXCLUDE_FROM_ALL)

# ── Launcher ─────────────────────────────────────────────────────────────

# On Android the game is libmain.so, which SDL's SDLActivity loads and whose
# SDL_main it calls (SDL_main.h renames main); SDL itself is linked in.
if(ANDROID)
    add_library(OrtaRecomp SHARED)
    set_target_properties(OrtaRecomp PROPERTIES OUTPUT_NAME main)
    # The on-screen touch controls (descore's touch module, drawn by
    # android/'s TouchControlsView; no GL here).
    target_sources(OrtaRecomp PRIVATE
        src/android/touch_controls.c
        src/android/descore/touch/descore_touch.c)
    set_source_files_properties(src/android/descore/touch/descore_touch.c
        PROPERTIES COMPILE_DEFINITIONS DESCORE_TOUCH_NO_GL)
    # A custom Vulkan driver (Adreno: Turnip) chosen in the options, loaded
    # with libadrenotools (external/libadrenotools, BSD-2-Clause) in place of
    # the system's: src/android/gpu_driver/ (shared with other projects) and
    # android_gpu.c; SDL takes it through patches/SDL/0003. Its hook
    # libraries, libhook_impl.so and libmain_hook.so, go in the APK too
    # (android/app/build.gradle.kts).
    add_subdirectory(external/libadrenotools ${CMAKE_BINARY_DIR}/adrenotools EXCLUDE_FROM_ALL)
    target_sources(OrtaRecomp PRIVATE
        src/android/android_gpu.c
        src/android/gpu_driver/gpu_driver.c)
    target_link_libraries(OrtaRecomp PRIVATE adrenotools)
else()
    add_executable(OrtaRecomp)
endif()
target_sources(OrtaRecomp PRIVATE
    src/main.c
    src/config.c
    src/input_map.c
    src/assets.c
    src/setup_ui.c
    src/xiso.c
    src/xbe.c
    src/sha256.c
)
target_include_directories(OrtaRecomp PRIVATE src)
target_link_libraries(OrtaRecomp PRIVATE SDL3::SDL3-static chdr-static)
target_compile_definitions(OrtaRecomp PRIVATE PDO_VERSION="${PROJECT_VERSION}")
if(WIN32)
    enable_language(RC)
    target_sources(OrtaRecomp PRIVATE icons/app.rc)
    # A console during development, so logs and --check output show;
    # releases have none (--log still writes the log).
    if(PDO_RELEASE)
        set_target_properties(OrtaRecomp PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()
endif()
if(PDO_RELEASE)
    target_compile_definitions(OrtaRecomp PRIVATE PDO_RELEASE=1)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # The C++ runtime (frame generation) linked in, so the binary needs
        # only the C library, as before (SteamOS and older distributions).
        target_link_options(OrtaRecomp PRIVATE -static-libstdc++ -static-libgcc)
    endif()
    if(MSVC)
        # Function pointers to the bodies, not incremental-link thunks: the
        # crash report names game functions from them.
        target_link_options(OrtaRecomp PRIVATE /INCREMENTAL:NO)
    endif()
endif()

if(MSVC)
    target_compile_options(OrtaRecomp PRIVATE /W4 /wd4100)
    target_compile_definitions(OrtaRecomp PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(OrtaRecomp PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

# ── Recompiled game code (optional until you have generated it) ──────────

if(EXISTS "${PDO_GEN_DIR}/recomp_dispatch.c")
    message(STATUS "Orta Recomp: generated code found in ${PDO_GEN_DIR}")

    # Only the parts of xboxrecomp we use. Its graphics, audio and input
    # libraries are replaced by our own SDL3 ones (later milestones), so they
    # are not built at all.
    set(XBOXRECOMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/xboxrecomp")

    # Fixes we carry until they are merged upstream (patches/xboxrecomp/).
    # Applied once; re-running configure finds them already in place.
    find_package(Git QUIET)
    file(GLOB PDO_XBOXRECOMP_PATCHES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/patches/xboxrecomp/*.patch")
    list(SORT PDO_XBOXRECOMP_PATCHES)
    foreach(patch ${PDO_XBOXRECOMP_PATCHES})
        execute_process(
            COMMAND ${GIT_EXECUTABLE} apply --reverse --check "${patch}"
            WORKING_DIRECTORY "${XBOXRECOMP_DIR}"
            RESULT_VARIABLE already OUTPUT_QUIET ERROR_QUIET)
        if(NOT already EQUAL 0)
            execute_process(
                COMMAND ${GIT_EXECUTABLE} apply "${patch}"
                WORKING_DIRECTORY "${XBOXRECOMP_DIR}"
                RESULT_VARIABLE failed)
            if(failed)
                message(FATAL_ERROR "Could not apply ${patch} to external/xboxrecomp. "
                    "Reset it with: git -C external/xboxrecomp checkout -- .")
            endif()
            message(STATUS "Orta Recomp: applied ${patch}")
        endif()
    endforeach()
    add_subdirectory(${XBOXRECOMP_DIR}/src/platform ${CMAKE_BINARY_DIR}/xboxrecomp/platform)
    add_subdirectory(${XBOXRECOMP_DIR}/src/kernel ${CMAKE_BINARY_DIR}/xboxrecomp/kernel)

    # Each program on the disc is compiled with its names header forced in
    # first (src/guest/orta_names.h; tools/recomp.py writes pd1's): its
    # dispatch becomes
    # <program>_recomp_lookup..., and pd1's functions pd1_sub_XXXXXXXX, so
    # both link into one executable. src/guest/program.c routes the
    # unprefixed names the kernel layer calls to the program running.
    function(pdo_force_include target header)
        if(MSVC)
            target_compile_options(${target} PRIVATE "/FI${header}")
        else()
            # SHELL: keeps "-include file" together: CMake drops a repeated
            # -include otherwise, and the second header's file name is then
            # taken for a source.
            target_compile_options(${target} PRIVATE "SHELL:-include \"${header}\"")
        endif()
    endfunction()
    file(GLOB PDO_GEN_SOURCES CONFIGURE_DEPENDS "${PDO_GEN_DIR}/*.c")
    # An object library rather than a static one: the kernel layer calls back
    # into the generated dispatch table and our hooks, a circular dependency
    # that single-pass linkers cannot resolve between static archives.
    # The XDK and middleware in place of the Xbox's (Direct3D, DirectSound,
    # CRI, input): both programs contain the same code, so src/hle/ serves
    # both, compiled once for each (pd1's below).
    file(GLOB PDO_HLE_SOURCES CONFIGURE_DEPENDS src/hle/*.c)
    # Orta's: its generated code, src/hle/ and its own game code (src/guest/).
    add_library(pdo_recomp OBJECT ${PDO_GEN_SOURCES} ${PDO_HLE_SOURCES}
        src/guest/guest_manual.c
        src/guest/video_hooks.c
        src/guest/widescreen.c
        src/guest/difficulty.c
        src/guest/unlocks.c
        src/guest/intro_skip.c
        src/guest/movie_text.c
        src/guest/launch_guard.c
        src/guest/mouse_aim.c)
    pdo_force_include(pdo_recomp "${CMAKE_CURRENT_SOURCE_DIR}/src/guest/orta_names.h")
    # The host's own code, the same whichever program runs.
    add_library(pdo_host OBJECT
        src/guest/crash_report.c
        src/guest/vsh.c
        src/audio/mixer.c
        src/audio/aix.c
        src/audio/reverb.c
        src/audio/xreverb.c
        src/gfx/renderer.c
        src/gfx/overlay.c
        src/gfx/vsh_spec.c
        src/gfx/shader_store.c
        src/gfx/xtex.c)
    target_include_directories(pdo_host PUBLIC "${PDO_GEN_DIR}" src)
    target_link_libraries(pdo_host PUBLIC xbox_kernel SDL3::SDL3-static)
    target_link_libraries(pdo_recomp PUBLIC pdo_host)
    if(WIN32)
        target_link_libraries(pdo_host PUBLIC dbghelp)
    endif()
    # glslang (external/glslang, pinned): the game's vertex programs made into
    # shaders of their own at run time (src/gfx/vsh_spec.c). The compiler
    # only: no optimizer, HLSL, tools or tests. Without it they are
    # interpreted on the GPU, as before.
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/glslang/CMakeLists.txt")
        set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
        set(ENABLE_HLSL OFF CACHE BOOL "" FORCE)
        set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "" FORCE)
        set(ENABLE_GLSLANG_JS OFF CACHE BOOL "" FORCE)
        set(GLSLANG_TESTS OFF CACHE BOOL "" FORCE)
        set(GLSLANG_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
        set(BUILD_EXTERNAL OFF CACHE BOOL "" FORCE)
        set(ENABLE_PCH OFF CACHE BOOL "" FORCE)
        set(BUILD_SHARED_LIBS OFF)
        add_subdirectory(external/glslang ${CMAKE_BINARY_DIR}/glslang EXCLUDE_FROM_ALL)
        target_link_libraries(pdo_host PUBLIC glslang::glslang glslang::glslang-default-resource-limits)
        target_compile_definitions(pdo_host PRIVATE PDO_HAVE_GLSLANG=1)
        message(STATUS "Orta Recomp: vertex programs made into their own shaders (glslang)")
    else()
        message(STATUS "Orta Recomp: no external/glslang (git submodule update --init); "
                       "vertex programs are interpreted on the GPU")
    endif()
    # The vertex program interpreter rounds every operation, as the NV2A
    # does: no fused multiply-add (fp:precise is MSVC's default already).
    if(NOT MSVC)
        set_source_files_properties(src/guest/vsh.c PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
    endif()
    # The same options for both programs' generated code.
    function(pdo_generated_options target)
    if(MSVC)
        # /d2OptimizeHugeFunctions: MSVC leaves a function above its size
        # limit unoptimised (warning C4883, hidden by /w), and the generated
        # code has such functions -- the movie decoder among them ran so
        # slowly that movies fell to 20 fps and stopped (GCC and Clang have
        # no such limit). The build takes longer for it.
        target_compile_options(${target} PRIVATE /bigobj /w)
        if(PDO_MSVC_HUGE)
            target_compile_options(${target} PRIVATE /d2OptimizeHugeFunctions)
        endif()
    else()
        # The generated code reads guest memory through casted pointers and
        # relies on 32-bit wraparound, so neither assumption may be optimised on.
        target_compile_options(${target} PRIVATE
            -fno-strict-aliasing -fwrapv -w)
    endif()
    endfunction()
    pdo_generated_options(pdo_recomp)
    pdo_generated_options(pdo_host)

    # The original Panzer Dragoon (Pandora's Box, pd1.xbe), when generated:
    # tools/recomp.py --program pd1. Its own sources are src/pd1/; without
    # it, the Box sends its PANZER DRAGOON back to the main menu.
    if(PDO_WITH_PD1 AND EXISTS "${PD1_GEN_DIR}/recomp_dispatch.c")
        message(STATUS "Orta Recomp: Panzer Dragoon (pd1.xbe) found in ${PD1_GEN_DIR}")
        file(GLOB PD1_GEN_SOURCES CONFIGURE_DEPENDS "${PD1_GEN_DIR}/*.c")
        file(GLOB PD1_SOURCES CONFIGURE_DEPENDS src/pd1/*.c)
        add_library(pd1_recomp OBJECT ${PD1_GEN_SOURCES} ${PD1_SOURCES})
        target_include_directories(pd1_recomp PRIVATE "${PD1_GEN_DIR}" src)
        target_link_libraries(pd1_recomp PUBLIC xbox_kernel SDL3::SDL3-static)
        pdo_force_include(pd1_recomp "${PD1_GEN_DIR}/pd1_names.h")
        # src/hle/'s functions under pd1's names, for src/pd1/ (program_map.py).
        pdo_force_include(pd1_recomp "${CMAKE_CURRENT_SOURCE_DIR}/src/pd1/hle_names.h")
        pdo_generated_options(pd1_recomp)
        if(PDO_PD1_GEN_FLAGS)
            separate_arguments(pd1_extra NATIVE_COMMAND "${PDO_PD1_GEN_FLAGS}")
            target_compile_options(pd1_recomp PRIVATE ${pd1_extra})
            message(STATUS "Orta Recomp: pd1's generated code also built with ${PDO_PD1_GEN_FLAGS}")
        endif()
        # src/hle/ again, as pd1's: Orta's hooks there under pd1's
        # addresses and names (src/pd1/orta_hooks.h, tools/program_map.py).
        add_library(pd1_hle OBJECT ${PDO_HLE_SOURCES})
        target_include_directories(pd1_hle PRIVATE "${PD1_GEN_DIR}" src)
        target_link_libraries(pd1_hle PUBLIC xbox_kernel SDL3::SDL3-static)
        pdo_force_include(pd1_hle "${CMAKE_CURRENT_SOURCE_DIR}/src/pd1/orta_hooks.h")
        pdo_generated_options(pd1_hle)
        target_link_libraries(OrtaRecomp PRIVATE pd1_recomp pd1_hle)
        target_compile_definitions(OrtaRecomp PRIVATE PDO_HAVE_PD1=1)
    endif()

    # Lossless Scaling frame generation (lib/lsfg, from BattleTanx: Global
    # Assault Recompiled; the player's own Lossless.dll at run time). Its
    # shader translator needs SPIR-V's headers: the external/SPIRV-Headers
    # submodule (pinned, new enough), else PDO_SPIRV_HEADERS, the Vulkan
    # SDK's or the system's. Without any, the game builds without it.
    set(PDO_SPIRV_HEADERS "" CACHE PATH "Folder holding spirv/unified1/spirv.hpp (SPIRV-Headers' include)")
    set(PDO_SPIRV_FOUND "")
    # Not on Android: on the RP6 (Adreno 740) it took the GPU 40-68 ms a
    # frame at 1080p, more with a smaller flow scale (android/PLAN.md).
    foreach(dir "${PDO_SPIRV_HEADERS}" "${CMAKE_CURRENT_SOURCE_DIR}/external/SPIRV-Headers/include"
                "$ENV{VULKAN_SDK}/include" "$ENV{VULKAN_SDK}/Include" "/usr/include")
        if(NOT ANDROID AND NOT PDO_SPIRV_FOUND AND dir AND EXISTS "${dir}/spirv/unified1/spirv.hpp")
            set(PDO_SPIRV_FOUND "${dir}")
        endif()
    endforeach()
    if(PDO_SPIRV_FOUND)
        message(STATUS "Orta Recomp: Lossless Scaling frame generation built (SPIR-V headers in ${PDO_SPIRV_FOUND})")
        # Vulkan's headers as SDL carries them, and a stand-in for volk.
        add_library(pdo_vk STATIC src/gfx/vk/vk_load.c)
        target_include_directories(pdo_vk PUBLIC src/gfx/vk "${CMAKE_CURRENT_SOURCE_DIR}/external/SDL/src/video/khronos")
        target_compile_definitions(pdo_vk PUBLIC VK_NO_PROTOTYPES)
        target_link_libraries(pdo_vk PUBLIC SDL3::SDL3-static)
        set(LSFG_VULKAN_TARGET pdo_vk)
        set(LSFG_SPIRV_INCLUDE_DIR "${PDO_SPIRV_FOUND}")
        add_subdirectory(lib/lsfg ${CMAKE_BINARY_DIR}/lsfg)
        target_sources(pdo_host PRIVATE src/gfx/lsfg_present.cpp)
        target_compile_definitions(pdo_host PUBLIC PDO_HAVE_LSFG=1)
        target_link_libraries(pdo_host PUBLIC lsfg)
    elseif(ANDROID)
        message(STATUS "Orta Recomp: no Lossless Scaling frame generation on Android")
    else()
        message(STATUS "Orta Recomp: no SPIR-V headers (run git submodule update --init, or set PDO_SPIRV_HEADERS); "
                       "building without Lossless Scaling frame generation")
    endif()

    target_sources(OrtaRecomp PRIVATE src/guest/guest.c src/guest/program.c src/guest/relaunch.c)
    target_compile_definitions(OrtaRecomp PRIVATE PDO_HAVE_RECOMP=1)
    # Object libraries give their objects only to what links them directly.
    target_link_libraries(OrtaRecomp PRIVATE pdo_recomp pdo_host)
else()
    message(STATUS "Orta Recomp: no generated code in ${PDO_GEN_DIR}; "
                   "building the launcher only (run tools/recomp.py first)")
    # The launcher and F1 menu, without the game behind them: main.c runs the
    # picker through overlay.c, which leaves out what it reaches in the game.
    target_sources(OrtaRecomp PRIVATE src/gfx/overlay.c)
    target_compile_definitions(OrtaRecomp PRIVATE PDO_LAUNCHER_ONLY=1)
endif()
