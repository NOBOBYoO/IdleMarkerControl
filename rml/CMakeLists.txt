cmake_minimum_required(VERSION 3.28)
project(IdleMarkerControlRml VERSION 2.0.0 LANGUAGES C CXX)

include(FetchContent)
set(BUILD_SHARED_LIBS OFF)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION OFF)
set(CMAKE_CXX_STANDARD 20)
foreach(pkg PNG ZLIB BZIP2 HARFBUZZ BROTLI)
  set(FT_DISABLE_${pkg} ON CACHE BOOL "" FORCE)
endforeach()
FetchContent_Declare(freetype URL https://codeload.github.com/freetype/freetype/zip/refs/tags/VER-2-14-1
  URL_HASH SHA256=9ca6e4df3e5e2ccc4839ba55501e9168dbad7b32ef3b970cb681fd89479c75a3 EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(freetype)
add_library(Freetype::Freetype ALIAS freetype)
set(CMAKE_DISABLE_FIND_PACKAGE_Freetype ON)
FetchContent_Declare(rmlui URL https://codeload.github.com/mikke89/RmlUi/zip/refs/tags/6.3
  URL_HASH SHA256=bfb340660e4bce38d4211cffc836cfbe1be676aa36ef9cc48e7df3855ee74fe3 EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(rmlui)

add_library(imc_rml_dx STATIC
  "${rmlui_SOURCE_DIR}/Backends/RmlUi_Renderer_DX11.cpp"
  "${rmlui_SOURCE_DIR}/Backends/RmlUi_Platform_Win32.cpp")
target_include_directories(imc_rml_dx PUBLIC "${rmlui_SOURCE_DIR}/Backends")
target_link_libraries(imc_rml_dx PUBLIC RmlUi::Core d3d11 dxgi d3dcompiler imm32)

add_library(imc_host STATIC Host.cpp Hud.cpp Panel.cpp)
target_include_directories(imc_host INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(imc_host PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(imc_host PRIVATE /utf-8 /W4 /external:anglebrackets /external:W0)
target_link_libraries(imc_host PUBLIC imc_rml_dx windowscodecs ole32)

set(notices "${CMAKE_BINARY_DIR}/licenses")
configure_file("${rmlui_SOURCE_DIR}/LICENSE.txt" "${notices}/rmlui.txt" COPYONLY)
configure_file("${rmlui_SOURCE_DIR}/Include/RmlUi/Core/Containers/LICENSE.txt" "${notices}/containers.txt" COPYONLY)
configure_file("${freetype_SOURCE_DIR}/docs/FTL.TXT" "${notices}/freetype.txt" COPYONLY)
file(WRITE "${notices}/NOTICE.txt"
  "Idle Marker Control is based in part on the work of the FreeType Team.\n"
  "Portions of this software are copyright (c) 2025 The FreeType Project (https://freetype.org). All rights reserved.\n")
