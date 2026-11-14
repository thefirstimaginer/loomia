cmake_minimum_required(VERSION 3.16)
project(loomia-composer LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Release por padrão
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(LOOMIA_DEBUG_BUILD "Build de depuração com logs extras" OFF)

set(LOOMIA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")

# ---------------------------------------------------------------------------
# Dependências
# SFML 3: mesmo pacote do loomia-client
# miniaudio: single-header para saída de áudio
# TinySoundFont: single-header para síntese de SoundFont
# ---------------------------------------------------------------------------

set(LOOMIA_SFML_DIR "${LOOMIA_ROOT}/deps/SFML" CACHE PATH "Pacote SFML (include/lib)")
if(EXISTS "${LOOMIA_SFML_DIR}/lib/cmake/SFML/SFMLConfig.cmake")
  set(SFML_DIR "${LOOMIA_SFML_DIR}/lib/cmake/SFML")
  find_package(SFML 3.0 COMPONENTS Graphics Window System Audio REQUIRED)
else()
  find_package(SFML 3.0 COMPONENTS Graphics Window System Audio REQUIRED)
endif()

find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# Engine compartilhado (renderer, math, etc) - reutiliza do client se possível
# ---------------------------------------------------------------------------
# Para o composer, criamos nosso próprio engine minimalista focado em 2D/UI

file(GLOB ENGINE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/engine/*.cpp")

add_library(loomia-composer-engine STATIC ${ENGINE_SOURCES})
target_include_directories(loomia-composer-engine PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/engine"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/include"
)
target_link_libraries(loomia-composer-engine PUBLIC
  SFML::Graphics
  SFML::Window
  SFML::System
  Threads::Threads
)

# ---------------------------------------------------------------------------
# Executável: loomia-composer
# ---------------------------------------------------------------------------

file(GLOB COMPOSER_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(loomia-composer ${COMPOSER_SOURCES})
target_compile_definitions(loomia-composer PRIVATE
  $<$<BOOL:${LOOMIA_DEBUG_BUILD}>:LOOMIA_DEBUG_BUILD=1>
  MINIAUDIO_IMPLEMENTATION
  TSF_IMPLEMENTATION
  JSON_HAS_CPP_17=1
)
target_include_directories(loomia-composer PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/engine"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/include"
)

target_link_libraries(loomia-composer PRIVATE
  loomia-composer-engine
  SFML::Graphics
  SFML::Window
  SFML::System
  SFML::Audio
  Threads::Threads
)

if(LOOMIA_DEBUG_BUILD)
  set_target_properties(loomia-composer PROPERTIES OUTPUT_NAME loomia-composer-debug)
endif()

# RPATH para o SFML vendorizado (roda sem instalar nada)
set_target_properties(loomia-composer PROPERTIES
  BUILD_RPATH "${LOOMIA_SFML_DIR}/lib"
  INSTALL_RPATH "\$ORIGIN/../lib"
)

message(STATUS "Loomia Composer: SFML 3 · miniaudio · TinySoundFont")