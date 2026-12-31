cmake_minimum_required(VERSION 3.20)
project(Disgaea3Recomp VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(PS3RECOMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../ps3recomp" CACHE PATH "SDK ps3recomp com sdk-disgaea3.diff aplicado")
get_filename_component(PS3RECOMP_DIR "${PS3RECOMP_DIR}" ABSOLUTE)
set(GEN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../gen" CACHE PATH "Codigo gerado a partir do EBOOT.elf do usuario")
file(GLOB RECOMP_SOURCES "${GEN_DIR}/recomp/*.cpp")
file(GLOB SPU_LIFTED "${GEN_DIR}/spu/*/spu_recomp.c")
if(NOT RECOMP_SOURCES OR NOT SPU_LIFTED)
    message(FATAL_ERROR "Codigo gerado ausente em ${GEN_DIR}")
endif()
find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_subdirectory("${PS3RECOMP_DIR}" "${CMAKE_BINARY_DIR}/ps3recomp_sdk" EXCLUDE_FROM_ALL)
include(graphics/integrate.cmake)
set(HLE_NID_TABLE "${CMAKE_CURRENT_BINARY_DIR}/ppu_hle_nids.cpp")
file(GLOB_RECURSE HLE_MODULE_SOURCES "${PS3RECOMP_DIR}/libs/*.c")
add_custom_command(OUTPUT "${HLE_NID_TABLE}"
    COMMAND "${Python3_EXECUTABLE}" "${PS3RECOMP_DIR}/tools/gen_hle_nids.py" --out "${HLE_NID_TABLE}" --all
    DEPENDS "${PS3RECOMP_DIR}/tools/gen_hle_nids.py" ${HLE_MODULE_SOURCES})
set(SPU_SOURCES ${SPU_LIFTED} "${PS3RECOMP_DIR}/runtime/spu/spu_dispatch_mt.c" "${GEN_DIR}/spu/spu_workloads.c")
add_executable(${PROJECT_NAME} main.cpp src/d3_hooks.cpp src/d3_traducao.cpp src/d3_mouse.cpp src/d3_opcoes_nativas.cpp src/d3_atualizacao.cpp src/d3_cheats.cpp src/d3_trofeus.cpp src/d3_controle.cpp src/d3_camera.cpp src/d3_som.c src/d2_shader_trace.cpp src/d2_draw_trace.cpp
    "${PS3RECOMP_DIR}/runtime/ppu/ppu_loader.cpp" "${PS3RECOMP_DIR}/runtime/ppu/ppu_hle.cpp"
    "${PS3RECOMP_DIR}/runtime/ppu/ppu_fs.cpp" "${PS3RECOMP_DIR}/runtime/ppu/ppu_sysprx.cpp"
    "${HLE_NID_TABLE}" ${RECOMP_SOURCES} ${SPU_SOURCES})
target_compile_definitions(${PROJECT_NAME} PRIVATE D2_GAME_VERSION=300)
target_include_directories(${PROJECT_NAME} PRIVATE "${GEN_DIR}/recomp" "${PS3RECOMP_DIR}/include"
    "${PS3RECOMP_DIR}/runtime/ppu" "${PS3RECOMP_DIR}/runtime/spu" "${PS3RECOMP_DIR}/runtime/memory"
    "${PS3RECOMP_DIR}/runtime/syscalls" "${PS3RECOMP_DIR}/runtime/platform" "${PS3RECOMP_DIR}/libs/video"
    "${PS3RECOMP_DIR}/libs/system" "${PS3RECOMP_DIR}/libs/codec" "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(${PROJECT_NAME} PRIVATE ps3recomp_runtime)
set_target_properties(${PROJECT_NAME} PROPERTIES LINKER_LANGUAGE CXX)
target_compile_options(${PROJECT_NAME} PRIVATE -fno-strict-aliasing)
set_source_files_properties(${RECOMP_SOURCES} PROPERTIES COMPILE_OPTIONS "-w;-ffp-contract=off;-O2")
# Funcoes gigantes: com os acessos a memoria embutidos o compilador leva mais de 40 minutos nestes dois arquivos.
if(EXISTS "${GEN_DIR}/recomp/pesados.txt")                # gerar_codigo.py lista os arquivos com funcoes gigantes
    file(STRINGS "${GEN_DIR}/recomp/pesados.txt" PESADOS)
else()
    set(PESADOS ppu_recomp_001 ppu_recomp_008)
endif()
foreach(arquivo ${PESADOS})
    set_source_files_properties("${GEN_DIR}/recomp/${arquivo}.cpp" PROPERTIES COMPILE_OPTIONS "-w;-ffp-contract=off;-O1;-Dalways_inline=unused")
endforeach()
set_source_files_properties(${SPU_SOURCES} PROPERTIES INCLUDE_DIRECTORIES "${PS3RECOMP_DIR}/runtime/spu"
    COMPILE_DEFINITIONS SPU_USE_DISPATCH_MT COMPILE_OPTIONS "-w;-O2;-msse4.1")
if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE dbghelp user32 gdi32 gdiplus winmm ole32 shell32)
    enable_language(RC)
    target_sources(${PROJECT_NAME} PRIVATE launcher/disgaea3.rc)
    set_source_files_properties(launcher/disgaea3.rc PROPERTIES OBJECT_DEPENDS   # as novidades e a imagem da home vao dentro do launcher
        "${CMAKE_CURRENT_SOURCE_DIR}/launcher/NOVIDADES.md;${CMAKE_CURRENT_SOURCE_DIR}/launcher/home.jpg;${CMAKE_CURRENT_SOURCE_DIR}/launcher/disgaea3.ico;${CMAKE_CURRENT_SOURCE_DIR}/launcher/jogo.manifest")
    add_executable(Disgaea3 WIN32 launcher/launcher.cpp launcher/disgaea3.rc)
    target_compile_definitions(Disgaea3 PRIVATE D3_LAUNCHER)
    target_link_options(Disgaea3 PRIVATE -municode -static)
    target_link_libraries(Disgaea3 PRIVATE gdiplus ole32 shell32 uuid user32 gdi32 winhttp shlwapi)
endif()
