cmake_minimum_required(VERSION 3.20)
project(openxw_mister C CXX)
get_filename_component(root "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(xw "${root}/engine")
set(a "${xw}/aeron")
set(runtime "${root}/build/runtime")

# SDL3 provides Aeron's file, surface, timing and synchronization APIs only.
foreach(opt SHARED TEST_LIBRARY TESTS EXAMPLES INSTALL GPU RENDER VIDEO CAMERA JOYSTICK
        HAPTIC SENSOR HIDAPI POWER TRAY DIALOG DBUS IBUS LIBURING ALSA JACK PIPEWIRE
        PULSEAUDIO SNDIO OSS DISKAUDIO)
    set(SDL_${opt} OFF CACHE BOOL "")
endforeach()
set(SDL_STATIC ON CACHE BOOL "")
set(SDL_UNIX_CONSOLE_BUILD ON CACHE BOOL "")
add_subdirectory("${root}/build/SDL" sdl EXCLUDE_FROM_ALL)
set(LANDRU_GAME XW)
set(LANDRU_MODERN ON)
foreach(opt FLUIDSYNTH MT32 NUKED_SC55 GMIDI_TRACE)
    set(IMUSE_ENABLE_${opt} OFF CACHE BOOL "")
endforeach()
add_subdirectory("${xw}/src/imuse" imuse EXCLUDE_FROM_ALL)
add_subdirectory("${xw}/src/landru" landru EXCLUDE_FROM_ALL)

# Reuse the pinned game's explicit source lists without building the desktop GPU app.
file(READ "${xw}/CMakeLists.txt" upstream)
foreach(group XW_RECOVERED_SOURCES XW_RUNTIME_SOURCES)
    string(REGEX MATCH "set\\(${group}[^)]+\\)" list_def "${upstream}")
    cmake_language(EVAL CODE "${list_def}")
    list(TRANSFORM ${group} PREPEND "${xw}/")
endforeach()
file(GLOB yaml "${a}/third_party/libyaml/src/*.c")
add_library(yaml STATIC ${yaml})
target_include_directories(yaml PUBLIC "${a}/third_party/libyaml/include")
target_compile_definitions(yaml PUBLIC YAML_DECLARE_STATIC PRIVATE YAML_VERSION_MAJOR=0
    YAML_VERSION_MINOR=2 YAML_VERSION_PATCH=5 YAML_VERSION_STRING="0.2.5")

set(aeron config_file input log numeric paths random surface sync time vfs vfs_iso9660
    scene/settings asset/lfd asset/pnl asset/decode_types compat/config compat/d3d compat/ddraw
    compat/dinput compat/dsound compat/guids compat/winmm_audio compat/winmm_joystick)
list(TRANSFORM aeron PREPEND "${a}/src/")
list(TRANSFORM aeron APPEND ".c")
add_executable(openxw host.c audio.c ${XW_RECOVERED_SOURCES} ${XW_RUNTIME_SOURCES}
    "${xw}/src/xw_app/installation.c" ${aeron})
target_include_directories(openxw PRIVATE "${xw}/src" "${a}/include" "${a}/src")
target_compile_definitions(openxw PRIVATE XW_MODERN)
target_compile_options(openxw PRIVATE -O2 -fno-strict-aliasing -fwrapv -ffp-contract=off -Werror=implicit-function-declaration)
target_link_libraries(openxw PRIVATE landru imuse yaml SDL3::SDL3-static m pthread atomic)
target_link_options(openxw PRIVATE -Wl,--exclude-libs,ALL -Wl,--gc-sections)

# Keep all SDL3 symbols private. Only this shared object links to the board's SDL2.
add_library(xw_io SHARED io.c)
target_include_directories(xw_io PRIVATE "${a}/include" "${runtime}/sdl2/include")
target_link_libraries(xw_io PRIVATE "${runtime}/lib/libSDL2.so")
set_target_properties(xw_io openxw PROPERTIES SKIP_BUILD_RPATH TRUE)
target_link_options(openxw PRIVATE "-Wl,-rpath-link,${runtime}/lib")
target_link_libraries(openxw PRIVATE xw_io)
target_sources(openxw PRIVATE "${a}/src/aeron.c" "${a}/src/gamepad.c" "${a}/src/render_backend.c")
# Dormant Windows DirectDraw entry points share code with DOS surface management.
set_source_files_properties("${a}/src/render_backend.c" PROPERTIES
    COMPILE_DEFINITIONS "Aeron_SubmitPixelLayer=Aeron_DesktopSubmitPixelLayer")
