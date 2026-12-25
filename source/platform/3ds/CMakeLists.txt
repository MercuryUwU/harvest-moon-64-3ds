# Harvest Moon 64: Recompiled for the Nintendo 3DS (rt64-3ds).
cmake_minimum_required(VERSION 3.20)
project(HarvestMoon64_3DS LANGUAGES C CXX ASM)

set(HM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
set(RT64_3DS_DIR "${HM_ROOT}/lib/rt64-3ds" CACHE PATH "rt64-3ds checkout")
set(RT64_3DS_NMR_DIR "${HM_ROOT}/lib/N64ModernRuntime")
option(HM_GPR32 "32-bit N64 registers" ON)
if(HM_GPR32)
    add_compile_definitions(RECOMP_GPR32=1)
endif()
# sprites.c keeps 3 MB of buffers in the patches' RAM.
set(RT64_3DS_HEAP_START 0x80B00000)
add_subdirectory("${RT64_3DS_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/rt64-3ds")
if(HM_GPR32)
    rt64_3ds_check_gpr32("${HM_ROOT}/RecompiledFuncs" "${HM_ROOT}/RecompiledPatches")
endif()

file(GLOB FUNC_SOURCES CONFIGURE_DEPENDS "${HM_ROOT}/RecompiledFuncs/*.c")
add_library(RecompiledFuncs STATIC ${FUNC_SOURCES} "${HM_ROOT}/RecompiledFuncs/lookup.cpp")
target_include_directories(RecompiledFuncs PRIVATE
    "${HM_ROOT}/RecompiledFuncs" "${CMAKE_CURRENT_LIST_DIR}"
    "${RT64_3DS_NMR_DIR}/N64Recomp/include" "${RT64_3DS_NMR_DIR}/ultramodern/include" "${RT64_3DS_NMR_DIR}/librecomp/include"
    "${HM_ROOT}/include")
target_compile_options(RecompiledFuncs PRIVATE
    -O2 -fexceptions -funwind-tables -fno-strict-aliasing -w -Wno-implicit-function-declaration -Wno-error=implicit-function-declaration
    -include "${CMAKE_CURRENT_LIST_DIR}/hm64_host_protos.h")

add_library(RecompiledPatches STATIC
    "${HM_ROOT}/RecompiledPatches/patches.c"
    "${HM_ROOT}/RecompiledPatches/patches_bin.c")
target_include_directories(RecompiledPatches PRIVATE
    "${HM_ROOT}/RecompiledPatches" "${CMAKE_CURRENT_LIST_DIR}"
    "${RT64_3DS_NMR_DIR}/N64Recomp/include" "${RT64_3DS_NMR_DIR}/ultramodern/include" "${RT64_3DS_NMR_DIR}/librecomp/include")
target_compile_options(RecompiledPatches PRIVATE
    -O2 -fexceptions -funwind-tables -fno-strict-aliasing -w -Wno-implicit-function-declaration -Wno-error=implicit-function-declaration)

add_executable(HarvestMoon64_3DS
    main_3ds.cpp
    bottom_screen.cpp
    diorama.cpp
    recomp_api_3ds.cpp
    controller_pak.cpp
    "${HM_ROOT}/rsp/n_aspMain.cpp"
    "${HM_ROOT}/src/main/register_overlays.cpp"
    "${HM_ROOT}/src/main/register_patches.cpp")
target_include_directories(HarvestMoon64_3DS PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}" "${HM_ROOT}/include" "${HM_ROOT}"
    "${HM_ROOT}/RecompiledFuncs" "${HM_ROOT}/RecompiledPatches"
    "${RT64_3DS_NMR_DIR}/N64Recomp/include" "${RT64_3DS_NMR_DIR}/thirdparty")
target_compile_options(HarvestMoon64_3DS PRIVATE -O2 -Wno-unused-parameter)
set_source_files_properties("${HM_ROOT}/rsp/n_aspMain.cpp" PROPERTIES COMPILE_OPTIONS "-O3;-fno-strict-aliasing")
target_link_libraries(HarvestMoon64_3DS PRIVATE
    recomp_3ds rt64_3ds RecompiledPatches RecompiledFuncs ultramodern librecomp citro3d ctru m)
target_link_options(HarvestMoon64_3DS PRIVATE "-Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/HarvestMoon64_3DS.map")
rt64_3ds_check_patch_ram(HarvestMoon64_3DS "${HM_ROOT}/patches/patches.map")

set(HM_TITLE "Harvest Moon 64")
set(HM_DESCRIPTION "Harvest Moon 64 for 3DS v1.0 - native port")
add_3dsx(HarvestMoon64_3DS TITLE "${HM_TITLE}" DESCRIPTION "${HM_DESCRIPTION}"
         ICON "${CMAKE_CURRENT_LIST_DIR}/icon.png")
include("${RT64_3DS_DIR}/cmake/Cia.cmake")
add_cia(HarvestMoon64_3DS RSF "${RT64_3DS_DIR}/cia/template.rsf" TITLE "${HM_TITLE}" PRODUCT "HM64-3DS" UNIQUEID 0xF8C69
        ICON "${CMAKE_CURRENT_LIST_DIR}/icon.png" DESCRIPTION "${HM_DESCRIPTION}"
        AUTHOR "v1.0" BANNER_PNG "${CMAKE_CURRENT_LIST_DIR}/banner.png" BANNER_WAV "${CMAKE_CURRENT_LIST_DIR}/banner.wav"
        OLD3DS_MODE 80MB)
