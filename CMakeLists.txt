cmake_minimum_required(VERSION 3.21)
project(DevreAtolyesi VERSION 1.4.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wall> $<$<COMPILE_LANGUAGE:CXX>:-Wextra>)
# Yayın derlemesinde geliştiricinin klasör yolları kalmaz.
add_link_options($<$<CONFIG:Release>:-s>)
add_compile_definitions($<$<CONFIG:Release>:QT_NO_DEBUG>)

set(DEVRE_QT_DIR "" CACHE PATH "Qt 6 (MinGW x64) kök klasörü: include, lib, bin ve plugins içerir")
set(DEVRE_NGSPICE_DLL "" CACHE FILEPATH "ngspice paylaşımlı kütüphanesi (ngspice.dll, x64)")
set(DEVRE_NGSPICE_SURUM "46" CACHE STRING "Hakkında penceresinde gösterilen ngspice sürümü")
include(cmake/QtKutuphaneleri.cmake)

add_executable(cozucu src/solver/main.cpp)
add_custom_command(TARGET cozucu POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${DEVRE_NGSPICE_DLL} $<TARGET_FILE_DIR:cozucu>)

add_library(cekirdek STATIC
    src/domain/Units.cpp src/domain/Document.cpp src/domain/WireOps.cpp src/domain/Connectivity.cpp src/domain/Router.cpp
    src/library/Library.cpp src/library/Modeller.cpp src/library/Katalog.cpp src/library/VeriSayfalari.cpp src/spice/NetlistBuilder.cpp src/spice/RuleCheck.cpp
    src/persist/ProjectFile.cpp src/sim/Solver.cpp src/sim/Measurement.cpp)
# windres boşluklu include yollarını işleyemez, bu yüzden yalnızca C++ derlemesine verilir.
target_include_directories(cekirdek PUBLIC $<$<COMPILE_LANGUAGE:CXX>:${CMAKE_SOURCE_DIR}/src>)
target_compile_definitions(cekirdek PUBLIC APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(cekirdek PUBLIC QtDevre::Core)

add_library(arayuz STATIC
    src/editor/Session.cpp src/editor/Hesap.cpp src/editor/SymbolPainter.cpp src/editor/SceneItems.cpp src/editor/SchematicView.cpp
    src/ui/Theme.cpp src/ui/Icons.cpp src/ui/Metin.cpp src/ui/ValueEdit.cpp src/ui/LibraryPanel.cpp src/ui/PropertyPanel.cpp
    src/ui/InstrumentPanel.cpp src/ui/PlotWidget.cpp src/ui/BottomPanel.cpp
    src/app/Ornekler.cpp src/app/Tercihler.cpp src/app/Kurtarma.cpp src/app/Splash.cpp src/app/Pencereler.cpp src/app/Rapor.cpp src/app/MainWindow.cpp)
target_compile_definitions(arayuz PUBLIC NGSPICE_SURUM="${DEVRE_NGSPICE_SURUM}")
target_link_libraries(arayuz PUBLIC cekirdek QtDevre::Widgets QtDevre::Svg)

add_executable(simge_uret tools/simge_uret.cpp)
target_link_libraries(simge_uret PRIVATE arayuz)

add_executable(ornek_uret tools/ornek_uret.cpp tools/hazir_devreler.cpp)
target_link_libraries(ornek_uret PRIVATE cekirdek)

string(REPLACE "." "," SURUM_VIRGUL "${PROJECT_VERSION}.0")
configure_file(packaging/uygulama.rc.in uygulama.rc @ONLY)
add_executable(DevreAtolyesi WIN32 src/app/main.cpp ${CMAKE_BINARY_DIR}/uygulama.rc)
target_link_libraries(DevreAtolyesi PRIVATE arayuz)
add_dependencies(DevreAtolyesi cozucu)
add_custom_target(ornekler ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/examples ${CMAKE_BINARY_DIR}/bin/examples)
add_dependencies(DevreAtolyesi ornekler)

add_executable(tanitim_gorseli EXCLUDE_FROM_ALL tools/tanitim_gorseli.cpp)
target_link_libraries(tanitim_gorseli PRIVATE arayuz QtDevre::Test)
add_dependencies(tanitim_gorseli DevreAtolyesi)

add_executable(cekirdek_testi tests/cekirdek_testi.cpp)
target_link_libraries(cekirdek_testi PRIVATE cekirdek)
target_compile_definitions(cekirdek_testi PRIVATE ORNEK_KLASORU="${CMAKE_SOURCE_DIR}/examples")
add_dependencies(cekirdek_testi cozucu)

add_executable(model_testi tests/model_testi.cpp)
target_link_libraries(model_testi PRIVATE cekirdek)
add_dependencies(model_testi cozucu)

add_executable(arayuz_testi tests/arayuz_testi.cpp)
target_link_libraries(arayuz_testi PRIVATE arayuz QtDevre::Test)
add_dependencies(arayuz_testi DevreAtolyesi)

add_executable(ornek_testi tests/ornek_testi.cpp)
target_link_libraries(ornek_testi PRIVATE arayuz)
add_dependencies(ornek_testi DevreAtolyesi)

add_executable(hesap_testi tests/hesap_testi.cpp)
target_link_libraries(hesap_testi PRIVATE arayuz QtDevre::Test)
add_dependencies(hesap_testi DevreAtolyesi)

enable_testing()
add_test(NAME ornek COMMAND ornek_testi)
add_test(NAME cekirdek COMMAND cekirdek_testi)
add_test(NAME model COMMAND model_testi)
add_test(NAME arayuz COMMAND arayuz_testi)
add_test(NAME hesap COMMAND hesap_testi)
