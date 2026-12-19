cmake_minimum_required(VERSION 3.18)
project(Uplink LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(OpenGL REQUIRED)
find_package(SDL2 CONFIG REQUIRED)
find_path(MIXER_INCLUDE_DIR SDL_mixer.h PATH_SUFFIXES SDL2 REQUIRED)
find_library(MIXER_LIBRARY NAMES SDL2_mixer REQUIRED)
find_path(MIKMOD_INCLUDE_DIR mikmod.h REQUIRED)
find_library(MIKMOD_LIBRARY NAMES mikmod REQUIRED)
find_package(TIFF REQUIRED)
find_package(Freetype REQUIRED)
find_package(Threads REQUIRED)
find_path(FTGL_INCLUDE_DIR FTGL/ftgl.h REQUIRED)
find_library(FTGL_LIBRARY NAMES ftgl REQUIRED)

set(tcp contrib/tcp4u.331)
add_library(tcp4u STATIC ${tcp}/src/tcp4u.c ${tcp}/src/tcp4_err.c
    ${tcp}/src/tcp4_log.c ${tcp}/src/tcp4u_ex.c ${tcp}/src/skt4u.c
    ${tcp}/src/util.c)
target_include_directories(tcp4u PUBLIC ${tcp}/Include)
set(irc contrib/irclib)
add_library(irclib STATIC ${irc}/irc.cpp ${irc}/socket.cpp ${irc}/CrossThreadsMessagingDevice.cpp)
target_include_directories(irclib PUBLIC ${irc} PRIVATE lib/mmgr)
target_link_libraries(irclib PUBLIC Threads::Threads)
if(WIN32)
    target_compile_definitions(tcp4u PRIVATE _WINDOWS)
    target_link_libraries(tcp4u PUBLIC ws2_32)
    target_link_libraries(irclib PUBLIC ws2_32)
else()
    target_compile_definitions(tcp4u PRIVATE UNIX ${CMAKE_SYSTEM_NAME})
    target_sources(irclib PRIVATE ${irc}/linux/windows.cpp ${irc}/linux/missing.cpp ${irc}/linux/winsock.cpp)
    target_include_directories(irclib PUBLIC ${irc}/linux)
endif()

file(GLOB_RECURSE game_sources CONFIGURE_DEPENDS uplink/src/*.cpp)
list(FILTER game_sources EXCLUDE REGEX "/(ExceptionHandler|GetWinVer|MiniVersion|stdafx|version|binreloc|resizex|template_interface)\\.cpp$")
add_executable(uplink ${game_sources}
    lib/bungle/bungle.cpp lib/eclipse/animation.cpp lib/eclipse/button.cpp lib/eclipse/eclipse.cpp
    lib/gucci/gucci.cpp lib/gucci/gucci_sdl.cpp lib/gucci/image.cpp
    lib/redshirt/hash.cpp lib/redshirt/redshirt.cpp contrib/unrar/sha1.cpp
    lib/soundgarden/sgplaylist.cpp lib/soundgarden/soundgarden.cpp lib/soundgarden/soundgarden_sdlmixer.cpp
    lib/vanbakel/interface.cpp lib/vanbakel/task.cpp lib/vanbakel/taskwrapper.cpp lib/vanbakel/vanbakel.cpp)
target_include_directories(uplink PRIVATE uplink/src lib/bungle lib/eclipse lib/gucci lib/mmgr
    lib/redshirt lib/soundgarden lib/tosser lib/vanbakel contrib ${FTGL_INCLUDE_DIR} ${MIXER_INCLUDE_DIR} ${MIKMOD_INCLUDE_DIR})
target_compile_definitions(uplink PRIVATE FULLGAME USE_SDL USE_FTGL SDL_MAIN_HANDLED)
target_link_libraries(uplink PRIVATE tcp4u irclib SDL2::SDL2 ${MIXER_LIBRARY} ${MIKMOD_LIBRARY}
    TIFF::TIFF ${FTGL_LIBRARY} Freetype::Freetype OpenGL::GL OpenGL::GLU)
if(APPLE)
    target_include_directories(uplink PRIVATE cmake/apple)
    target_compile_definitions(uplink PRIVATE GL_SILENCE_DEPRECATION)
elseif(WIN32)
    target_compile_definitions(uplink PRIVATE NOMINMAX)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(uplink PRIVATE -Wno-write-strings -Wno-deprecated)
endif()

set(archives data fonts graphics loading music patch patch2 patch3 sounds world)
list(TRANSFORM archives PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/uplink/bin/")
list(TRANSFORM archives APPEND ".dat")
# Keep archives next to the executable even with multi-configuration generators.
foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
    string(TOUPPER "${config}" config)
    set_target_properties(uplink PROPERTIES RUNTIME_OUTPUT_DIRECTORY_${config} "${CMAKE_CURRENT_BINARY_DIR}")
endforeach()
add_custom_target(game_data COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${archives} "${CMAKE_CURRENT_SOURCE_DIR}/assets/NotoSansDisplay-CondensedMedium.ttf"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/Noto-LICENSE.txt" "${CMAKE_CURRENT_BINARY_DIR}" VERBATIM)
add_dependencies(uplink game_data)

include(CTest)
if(BUILD_TESTING)
    add_executable(localization_test tests/localization.cpp uplink/src/app/localization.cpp)
    target_include_directories(localization_test PRIVATE uplink/src)
    add_test(NAME localization COMMAND localization_test)
    add_executable(display_test tests/display.cpp)
    target_include_directories(display_test PRIVATE uplink/src)
    add_test(NAME map_geometry COMMAND display_test)
    add_test(NAME game_version COMMAND uplink -v)
    set_tests_properties(game_version PROPERTIES PASS_REGULAR_EXPRESSION "[0-9]+[.][0-9]+")
    option(UPLINK_GUI_TEST "Run a Linux desktop smoke test inside Xvfb" OFF)
    if(UPLINK_GUI_TEST AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_library(test_drawable MODULE tests/drawable.c)
        target_link_libraries(test_drawable PRIVATE SDL2::SDL2)
        add_test(NAME window COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tests/window.sh"
            $<TARGET_FILE:uplink> $<TARGET_FILE:test_drawable>)
        set_tests_properties(window PROPERTIES TIMEOUT 45)
    endif()
endif()
