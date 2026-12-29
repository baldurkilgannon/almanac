cmake_minimum_required(VERSION 3.21)
project(almanac VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# 6.6 for QPalette::Accent.
find_package(Qt6 6.6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in any folder of src/ needs no line here.
file(GLOB_RECURSE almanac_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM almanac_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(almanac_core STATIC ${almanac_sources})
target_include_directories(almanac_core PUBLIC src)
target_link_libraries(almanac_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2)
if(WIN32)
  find_package(Qt6 REQUIRED COMPONENTS Widgets)
  target_link_libraries(almanac_core PUBLIC Qt6::Widgets advapi32)
else()
  find_package(Qt6 REQUIRED COMPONENTS DBus)
  target_link_libraries(almanac_core PUBLIC Qt6::DBus)
endif()
if(MSVC)
  target_compile_definitions(almanac_core PUBLIC _USE_MATH_DEFINES)
  target_compile_options(almanac_core PUBLIC "$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/bigobj>")
else()
  target_compile_options(almanac_core PUBLIC -Wall -Wextra)
endif()

add_executable(almanac src/main.cpp src/resources.qrc)
if(WIN32)
  set_target_properties(almanac PROPERTIES WIN32_EXECUTABLE TRUE)
  configure_file(windows/almanac.rc.in almanac.rc @ONLY)
  target_sources(almanac PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/almanac.rc)
endif()
target_link_libraries(almanac PRIVATE almanac_core)
target_compile_definitions(almanac PRIVATE ALMANAC_VERSION="${PROJECT_VERSION}")

option(ALMANAC_TESTS "Build the tests" ON)
if(ALMANAC_TESTS)
  # The tests load the real Main.qml, so they carry the resources too.
  find_package(Qt6 REQUIRED COMPONENTS Test)
  enable_testing()
  add_executable(almanac_tests tests/almanac_tests.cpp src/resources.qrc)
  target_link_libraries(almanac_tests PRIVATE almanac_core Qt6::Test)
  add_test(NAME almanac_tests COMMAND almanac_tests)
  set_tests_properties(almanac_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endif()

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
if(WIN32)
  set(CMAKE_INSTALL_BINDIR ".")
endif()
install(TARGETS almanac RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY data/ DESTINATION ${CMAKE_INSTALL_DATADIR}/almanac)
if(NOT WIN32)
  install(FILES share/almanac.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES share/almanac.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()
file(GLOB font_licenses CONFIGURE_DEPENDS src/fonts/*-LICENSE.txt)
install(FILES LICENSE NOTICE ${font_licenses} DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/almanac)
if(WIN32)
  # The package brings Qt along.
  install(FILES windows/Qt-NOTICE.txt windows/Qt-LGPL-3.0.txt DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/almanac)
endif()
