cmake_minimum_required(VERSION 3.16)
project(roadster_volador LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# raylib: solo ventana, render, cámara y teclado. La física es nuestra.
include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)   # GLFW dentro de raylib pide CMake antiguo
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  raylib
  URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)
# Cabeceras de raylib como "de sistema": sus avisos no se mezclan con los nuestros.
get_target_property(RAYLIB_INCLUDES raylib INTERFACE_INCLUDE_DIRECTORIES)
set_target_properties(raylib PROPERTIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${RAYLIB_INCLUDES}")

add_executable(roadster_volador
  src/main.cpp
  src/world.cpp
  src/physics/rigidbody.cpp
  src/physics/wheels.cpp
  src/physics/contacts.cpp
  src/physics/propulsion.cpp
  src/physics/succion.cpp
  src/physics/pid.cpp
  src/physics/estabilizador.cpp
  src/render/chorros.cpp
  src/render/camaras.cpp
)
target_include_directories(roadster_volador PRIVATE src)
target_link_libraries(roadster_volador PRIVATE raylib)

if(MSVC)
  target_compile_options(roadster_volador PRIVATE /W4 /utf-8)
else()
  target_compile_options(roadster_volador PRIVATE -Wall -Wextra)
endif()

# Con MinGW enlazamos estático para que el .exe no dependa de DLLs del compilador.
if(MINGW)
  target_link_options(roadster_volador PRIVATE -static)
endif()

# Copia assets/ junto al ejecutable después de compilar.
add_custom_command(TARGET roadster_volador POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_SOURCE_DIR}/assets
          $<TARGET_FILE_DIR:roadster_volador>/assets
)
