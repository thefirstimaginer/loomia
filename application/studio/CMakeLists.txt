cmake_minimum_required(VERSION 3.16)
project(loomia-studio LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# O estúdio reusa o engine do cliente (world.h/.cpp, math.h, renderer.h/.cpp).
set(CLIENT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../client")

add_executable(loomia-studio
  src/main.cpp
  src/editor.cpp
  src/editor_ui.cpp
  src/editor_actions.cpp
  src/editor_gizmo.cpp
  src/editor_scripts.cpp
  src/editor_play.cpp
  src/font.cpp
  src/loom_format.cpp
  src/templates.cpp
  "${CLIENT_ROOT}/engine/world.cpp"
  "${CLIENT_ROOT}/engine/json.cpp"
  "${CLIENT_ROOT}/engine/renderer.cpp"
  "${CLIENT_ROOT}/third_party/src/glad.c"
)

target_include_directories(loomia-studio PRIVATE
  src
  "${CLIENT_ROOT}/engine"
  "${CLIENT_ROOT}/third_party/include"
  "/media/adryan/imaginedevel/Projetos/loomia/deps/SFML/include"
)

find_package(OpenGL REQUIRED)
find_package(Freetype REQUIRED)

find_package(SFML 3.0 COMPONENTS Window Graphics REQUIRED NO_MODULE)

# Link manual dos libraries SFML se os targets CMake não foram criados
if(NOT TARGET SFML::Window)
  target_link_libraries(loomia-studio PRIVATE
    sfml-window sfml-graphics sfml-system)
endif()

target_link_libraries(loomia-studio PRIVATE OpenGL::GL Freetype::Freetype)

if(UNIX AND NOT APPLE)
  target_compile_options(loomia-studio PRIVATE -Wall -Wextra)
endif()