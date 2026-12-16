cmake_minimum_required(VERSION 3.16)
project(mu097d C CXX)

# MU 0.97d client (GDAcode/MU-0.97d-Full, src/) on SDL2.
# Desktop: Linux 32-bit (-m32), desktop OpenGL. Android: armeabi-v7a, gl4es (OpenGL 1.x -> GLES2).
# The game code expects the 32-bit Win32 ABI (struct sizes are checked with C_ASSERT), so only 32-bit
# targets are supported.

set(CMAKE_CXX_STANDARD 17)

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(FILTER GAME_SOURCES EXCLUDE REGEX ".*/(Sound/DSPlaySound|Sound/DSwaveIO|Utilities/Log/ErrorReport|Custom/TrayMode)\\.cpp$")

file(GLOB PLATFORM_SOURCES CONFIGURE_DEPENDS platform/src/*.cpp)

set(JPEG_DIR third_party/jpeg-6b)
set(JPEG_SOURCES)
foreach(f jcapimin jcapistd jccoefct jccolor jcdctmgr jchuff jcinit jcmainct jcmarker jcmaster jcomapi jcparam
          jcphuff jcprepct jcsample jctrans jdapimin jdapistd jdatadst jdatasrc jdcoefct jdcolor jddctmgr jdhuff
          jdinput jdmainct jdmarker jdmaster jdmerge jdphuff jdpostct jdsample jdtrans jerror jfdctflt jfdctfst
          jfdctint jidctflt jidctfst jidctint jidctred jquant1 jquant2 jutils jmemmgr jmemansi)
  list(APPEND JPEG_SOURCES ${JPEG_DIR}/${f}.c)
endforeach()
add_library(jpeg STATIC ${JPEG_SOURCES})
target_include_directories(jpeg PUBLIC ${JPEG_DIR})

if(ANDROID)
  add_library(main SHARED ${GAME_SOURCES} ${PLATFORM_SOURCES})
  set(MU_TARGET main)
elseif(EMSCRIPTEN)
  add_executable(mu97d ${GAME_SOURCES} ${PLATFORM_SOURCES})
  set(MU_TARGET mu97d)
else()
  add_executable(mu097d ${GAME_SOURCES} ${PLATFORM_SOURCES})
  set(MU_TARGET mu097d)
endif()

target_include_directories(${MU_TARGET} PRIVATE platform/include src third_party/stb third_party/dr_libs)
target_compile_definitions(${MU_TARGET} PRIVATE MU_SDL _CRT_SECURE_NO_WARNINGS)
# MSVC dialect of the port: ms extensions, signed char (ARM defaults to unsigned), no strict aliasing.
set(MU_FLAGS -fms-extensions -fsigned-char
             -fno-strict-aliasing -Wno-everything)
target_compile_options(${MU_TARGET} PRIVATE ${MU_FLAGS})
target_compile_options(jpeg PRIVATE -w -fsigned-char)
target_link_libraries(${MU_TARGET} PRIVATE jpeg)

if(EMSCRIPTEN)
  # Browser: SDL2 port of Emscripten, legacy GL emulation (glBegin/glEnd on WebGL), ASYNCIFY so the
  # game's own endless loop can give each frame back to the browser. Output: mu97d.html/.js/.wasm.
  target_compile_options(${MU_TARGET} PRIVATE -sUSE_SDL=2)
  target_link_options(${MU_TARGET} PRIVATE -sUSE_SDL=2 -sLEGACY_GL_EMULATION=1 -sGL_UNSAFE_OPTS=0
    -sASYNCIFY=1 -sASYNCIFY_STACK_SIZE=262144 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=268435456
    -sSTACK_SIZE=4194304 -sEXIT_RUNTIME=0 -sENVIRONMENT=web -lGL
    --shell-file ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
  set_target_properties(${MU_TARGET} PROPERTIES SUFFIX ".html"
    LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_custom_command(TARGET ${MU_TARGET} POST_BUILD
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/web/highp.py $<TARGET_FILE_DIR:${MU_TARGET}>/${MU_TARGET}.js)
elseif(ANDROID)
  # SDL2 and gl4es come from the Android project (android/), built as their own shared libraries.
  target_include_directories(${MU_TARGET} PRIVATE ${SDL2_INCLUDE_DIR} ${GL4ES_INCLUDE_DIR})
  target_link_libraries(${MU_TARGET} PRIVATE SDL2 GL log android)
else()
  # 32-bit desktop build: headers from the host SDL2 / GL, libraries from the i386 runtime packages.
  find_path(SDL2_HDR SDL.h PATH_SUFFIXES SDL2 REQUIRED)
  # The host SDL_config.h is per-architecture (multiarch): give the 32-bit build a copy of it.
  file(COPY /usr/include/x86_64-linux-gnu/SDL2/_real_SDL_config.h DESTINATION ${CMAKE_BINARY_DIR}/sdlcfg/SDL2)
  target_include_directories(${MU_TARGET} PRIVATE ${SDL2_HDR} ${CMAKE_BINARY_DIR}/sdlcfg)
  target_compile_options(${MU_TARGET} PRIVATE -m32)
  target_compile_options(jpeg PRIVATE -m32)
  target_link_options(${MU_TARGET} PRIVATE -m32)
  set(I386 /usr/lib/i386-linux-gnu)
  target_link_libraries(${MU_TARGET} PRIVATE ${I386}/libSDL2-2.0.so.0 ${I386}/libGL.so.1 m)
endif()
