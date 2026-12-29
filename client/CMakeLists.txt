cmake_minimum_required(VERSION 3.25)
project(JavaClient LANGUAGES CXX RC ASM_MASM)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")  # keine Laufzeit-DLLs nötig
# /EHa: auch nach Zugriffsfehlern werden Sperren wieder freigegeben
string(REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/utf-8;/EHa;/permissive-;/guard:cf>")
add_compile_definitions(NOMINMAX UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
add_link_options(/guard:cf)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(WEITER ${CMAKE_BINARY_DIR}/weiterleitung.cpp)
add_custom_command(OUTPUT ${WEITER}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/werkzeuge/weiterleitung.py ${WEITER}
  DEPENDS werkzeuge/weiterleitung.py VERBATIM)

add_library(lader SHARED src/lader/lader.cpp ${WEITER})
set_target_properties(lader PROPERTIES OUTPUT_NAME wtsapi32 RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/spiel)

set(ERZ ${CMAKE_BINARY_DIR}/erzeugt/erzeugt)
file(MAKE_DIRECTORY ${ERZ})
set(SHADER)
foreach(e vs:vs_5_0 ps:ps_5_0 vsVoll:vs_5_0 psUnscharf:ps_5_0)
  string(REPLACE ":" ";" e ${e})
  list(GET e 0 n)
  list(GET e 1 profil)
  add_custom_command(OUTPUT ${ERZ}/shader_${n}.h
    COMMAND fxc /nologo /O3 /T ${profil} /E ${n} /Vn g_${n} /Fh ${ERZ}/shader_${n}.h ${CMAKE_SOURCE_DIR}/src/client/overlay.hlsl
    DEPENDS src/client/overlay.hlsl VERBATIM)
  list(APPEND SHADER ${ERZ}/shader_${n}.h)
endforeach()

add_custom_command(OUTPUT ${CMAKE_SOURCE_DIR}/src/client/erzeugt/themen.h
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/../pack/tools/themen.py DEPENDS ${CMAKE_SOURCE_DIR}/../pack/tools/themen.py VERBATIM)
add_library(client SHARED ${CMAKE_SOURCE_DIR}/src/client/erzeugt/themen.h src/client/client.cpp src/client/teile.cpp src/client/eingabe.cpp src/client/overlay.cpp
  src/client/zeichner.cpp src/client/leinwand.cpp src/client/menue.cpp src/client/trims.cpp src/client/weltkarte.cpp src/client/spiel.cpp src/client/weltrahmen.cpp src/client/welt.cpp src/client/shulker.cpp src/client/itemtext.cpp src/client/itembilder.cpp src/client/packs.cpp src/client/neustart.cpp src/client/oreui.cpp src/client/update.cpp src/client/klang.cpp src/client/client.rc ${SHADER})
target_include_directories(client PRIVATE ${CMAKE_BINARY_DIR}/erzeugt)
file(STRINGS ${CMAKE_SOURCE_DIR}/../teilen/version.txt BASALT_VERSION LIMIT_COUNT 1)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/../teilen/version.txt)
target_compile_definitions(client PRIVATE BASALT_VERSION="${BASALT_VERSION}")
target_link_libraries(client PRIVATE winmm gdi32 dxguid winhttp shell32 ole32 windowscodecs cabinet)
set_source_files_properties(src/client/client.rc PROPERTIES OBJECT_DEPENDS ${CMAKE_SOURCE_DIR}/src/client/erzeugt/atlas.bin)
set_target_properties(client PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/spiel/javaclient)

# Öffnet Minecraft nach einem Neustart wieder, liegt neben der client.dll
add_executable(helfer WIN32 src/helfer/helfer.cpp src/helfer/helfer.rc)
target_link_libraries(helfer PRIVATE ole32 oleaut32 uuid)
set_target_properties(helfer PROPERTIES OUTPUT_NAME BasaltRestart RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/spiel/javaclient)

# Installer zum Teilen: ein Fenster im Stil des Mod-Menüs, lädt alles andere von GitHub
add_executable(installer WIN32 src/installer/fenster.cpp src/installer/arbeit.cpp src/installer/skins.cpp src/client/leinwand.cpp src/installer/installer.rc src/installer/installer.manifest)
target_link_libraries(installer PRIVATE winhttp bcrypt version ole32 shell32 uuid advapi32 windowscodecs)
set_source_files_properties(src/installer/installer.rc PROPERTIES OBJECT_DEPENDS ${CMAKE_SOURCE_DIR}/src/client/erzeugt/atlas.bin)
set_target_properties(installer PROPERTIES OUTPUT_NAME "Basalt Client Installer" RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/installer)

# Nur zum Testen: malt jeden Zustand des Installer-Fensters in eine Bilddatei
add_executable(installerbild test/installerbild.cpp src/installer/arbeit.cpp src/installer/skins.cpp src/client/leinwand.cpp src/installer/installer.rc)
target_link_libraries(installerbild PRIVATE winhttp bcrypt version ole32 shell32 uuid advapi32 windowscodecs)
# Nur zum Testen: Einzeltests und ein winziges Programm, das wie das Spiel wtsapi32.dll lädt
add_executable(tests test/tests.cpp src/client/teile.cpp src/client/neustart.cpp src/client/packs.cpp src/client/update.cpp)
target_compile_definitions(tests PRIVATE BASALT_VERSION="${BASALT_VERSION}")
target_link_libraries(tests PRIVATE winhttp shell32 ole32)
add_executable(probespiel test/probespiel.cpp)
target_link_libraries(probespiel PRIVATE ${CMAKE_BINARY_DIR}/wts_import.lib)
add_executable(spielpruefung test/spielpruefung.cpp src/client/spiel.cpp src/client/weltrahmen.cpp src/client/welt.cpp src/client/shulker.cpp src/client/itemtext.cpp)
add_executable(probebild test/probebild.cpp test/spielattrappe.asm)
target_link_libraries(probebild PRIVATE ${CMAKE_BINARY_DIR}/wts_import.lib d3d12 dxgi dxguid)
set_target_properties(probebild PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/spiel)
add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/wts_import.lib
  COMMAND ${CMAKE_AR} /nologo /machine:x64 /def:${CMAKE_SOURCE_DIR}/test/wtsapi32.def /out:${CMAKE_BINARY_DIR}/wts_import.lib
  DEPENDS test/wtsapi32.def VERBATIM)
add_custom_target(wts_import DEPENDS ${CMAKE_BINARY_DIR}/wts_import.lib)
add_dependencies(probespiel wts_import)
add_dependencies(probebild wts_import)
add_library(gameinput_attrappe SHARED test/gameinput_attrappe.cpp)
set_target_properties(gameinput_attrappe PROPERTIES OUTPUT_NAME GameInputRedist RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/spiel)
target_link_libraries(gameinput_attrappe PRIVATE dxguid)
set_target_properties(probespiel PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/spiel)
