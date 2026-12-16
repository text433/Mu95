cmake_minimum_required(VERSION 3.16)
project(mu95android C CXX)

# SDL2 and gl4es sources are fetched next to this file by the build (see .github/workflows/android.yml):
#   jni/SDL   - libsdl-org/SDL, release-2.30.10
#   jni/gl4es - ptitSeb/gl4es
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory(SDL)

# gl4es: OpenGL 1.x (what the game uses) on top of GLES 2. Context created by SDL (EGL), no X11.
set(NOX11 ON CACHE BOOL "" FORCE)
set(USE_ANDROID_LOG ON CACHE BOOL "" FORCE)
set(DEFAULT_ES 2 CACHE STRING "" FORCE)
# gl4es writes its library into its own lib/ folder: put it back where Gradle collects the .so files.
set(MU_GRADLE_LIB_DIR ${CMAKE_LIBRARY_OUTPUT_DIRECTORY})
add_subdirectory(gl4es)
# ... and as libGL.so (gl4es names it libGL.so.1, which an APK cannot carry).
set_target_properties(GL PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${MU_GRADLE_LIB_DIR} SUFFIX ".so")
target_link_libraries(GL log)

set(SDL2_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/SDL/include)
set(GL4ES_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/gl4es/include)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../.. mu)
