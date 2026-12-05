cmake_minimum_required(VERSION 3.16)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS deployment version (Qt 6.8 LTS supports macOS 12 and later)")

file(READ src/version.h ver)

string(REGEX MATCH "MAJOR_VERSION ([0-9]*)" _ ${ver})
set(ver_major ${CMAKE_MATCH_1})

string(REGEX MATCH "MINOR_VERSION ([0-9]*)" _ ${ver})
set(ver_minor ${CMAKE_MATCH_1})

string(REGEX MATCH "PATCH_VERSION ([0-9]*)" _ ${ver})
set(ver_patch ${CMAKE_MATCH_1})

string(REGEX MATCH "VERSION_SUFFIX \"([^\"]*)\"" _ ${ver})
set(ver_suffix ${CMAKE_MATCH_1})
set(QINK_VERSION "${ver_major}.${ver_minor}.${ver_patch}")

project(QInk VERSION ${QINK_VERSION})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

message("                     -=   QInk ${QINK_VERSION}${ver_suffix}   =-")
message("0xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx0")
message(",                                                          ,")
message(",         ........................................         ,")
message(",      ...                                         ..      ,")
message(",    ..                                              ..    ,")
message(",   .                    .:cccc                        .   ,")
message(",   .                cONMMMMMMMNOoc:                   ..  ,")
message(",  .              c0MMMMMN0OoooO0NMMMNo.                .  ,")
message(",  .            :NMMMMNc           .oNMMO.              .  ,")
message(",  .           oMMMMMc                .NMMc             .  ,")
message(",  .          oMMMMMo                   OMMc            .  ,")
message(",  .         :MM0 oc                     NMM            .  ,")
message(",  .         0MM.                        cMMc           .  ,")
message(",  .         MMN                ;l       :MMo           .  ,")
message(",  .         MMN              lkkkkx.    :MMo           .  ,")
message(",  .         NMM             lkkkkkkkk.  OMM.           .  ,")
message(",  .         cMMO             .dkkkkkkkk;NM0            .  ,")
message(",  .          OMMo               dkkkkkkkkl             .  ,")
message(",  .           oMM0.               lkkk;;kkkl           .  ,")
message(",  .            .0MMNo.            :Olkkkl;kkkd         .  ,")
message(",  .              .oNMMMNOOooooO0NMMMO.;kkkxkkkk        .  ,")
message(",  .                  :cOO0NNN00Ooc.     .xkkkd;xk      .  ,")
message(",   .                                      .;.kkkkl    ..  ,")
message(",   .                                          .;;l;   .   ,")
message(",    ..                                              ..    ,")
message(",      ..                                          ..      ,")
message(",         ........................................         ,")
message(",                                                          ,")
message("o,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,o")

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)


find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui)
find_package(ZLIB REQUIRED)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

message("build type: ${CMAKE_BUILD_TYPE}")
if (CMAKE_BUILD_TYPE MATCHES Release)
  message("Release build")
endif()

# Compiler settings shared by every QInk target.
function(qink_target_defaults target)
  if (NOT MSVC)
    target_compile_options(${target} PRIVATE -fPIC -Wall -Wextra -Wpedantic)
  endif()
  if (CMAKE_BUILD_TYPE MATCHES Release)
    target_compile_definitions(${target} PRIVATE QT_NO_DEBUG_OUTPUT)
  endif()
endfunction()

# Document model: pages, strokes, text, images, selection, the editing model with its undo commands,
# and the .qink/.xoj/.xopp/PDF file formats.
# A static library so that the application and the unit tests share the same code.
add_library(QInkCore STATIC
    src/commands.cpp
    src/commands.h
    src/document.cpp
    src/document.h
    src/editor.cpp
    src/editor.h
    src/element.cpp
    src/element.h
    src/gzip.cpp
    src/gzip.h
    src/image.cpp
    src/image.h
    src/logging.cpp
    src/logging.h
    src/qinkdoc.cpp
    src/qinkdoc.h
    src/page.cpp
    src/page.h
    src/selection.cpp
    src/selection.h
    src/stroke.cpp
    src/stroke.h
    src/text.cpp
    src/text.h
    src/tools.cpp
    src/tools.h
    src/xopp.cpp
    src/xopp.h
    src/version.h
    )
target_include_directories(QInkCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(QInkCore PUBLIC Qt6::Core Qt6::Gui PRIVATE ZLIB::ZLIB)
qink_target_defaults(QInkCore)

# Application: widgets, input handling and dialogs. Everything but
# main() and the resources is a static library, so that tests can use the widgets.
add_library(QInkApp STATIC
    src/appsettings.cpp
    src/appsettings.h
    src/colorbutton.cpp
    src/colorbutton.h
    src/keypresseater.cpp
    src/keypresseater.h
    src/mainwindow.cpp
    src/mainwindow.h
    src/pagesettingsdialog.cpp
    src/pagesettingsdialog.h
    src/penproximity.cpp
    src/penproximity.h
    src/quickmenu.cpp
    src/quickmenu.h
    src/quickmenu.ui
    src/settingsdialog.cpp
    src/settingsdialog.h
    src/settingsdialog.ui
    src/tabletapplication.cpp
    src/tabletapplication.h
    src/widget.cpp
    src/widget.h
    )
target_link_libraries(QInkApp PUBLIC QInkCore Qt6::Widgets Qt6::Core Qt6::Gui)
qink_target_defaults(QInkApp)

set(SOURCES
    artwork/myresource.qrc
    src/main.cpp
    )
if (WIN32)
  list(APPEND SOURCES artwork/windows/QInk.rc)
endif()

# The application: qink on Linux, as commands are named there; QInk.app and QInk.exe elsewhere.
if (APPLE)
  set(osx_icon "${CMAKE_SOURCE_DIR}/artwork/macos/QInk.icns")
  set_source_files_properties(${osx_icon} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
  add_executable(qink MACOSX_BUNDLE ${osx_icon} ${SOURCES})
  set_target_properties(qink PROPERTIES
      BUNDLE True
      MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/artwork/macos/Info.plist
  )
else()
  add_executable(qink ${SOURCES})
endif()

if (APPLE OR WIN32)
  set_target_properties(qink PROPERTIES OUTPUT_NAME QInk)
endif()
if (WIN32)
  set_target_properties(qink PROPERTIES WIN32_EXECUTABLE true)
endif()

target_link_libraries(qink PRIVATE QInkApp)
qink_target_defaults(qink)

# Installation: the application, and on Linux its desktop entry, icon and file type, all named by
# its app ID. On Windows QInk.exe goes into the top of the installation folder, as Windows
# applications are laid out, with the compiler's runtime libraries next to it.
include(GNUInstallDirs)
if (WIN32)
  set(qink_bindir .)
  set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ${qink_bindir})
  include(InstallRequiredSystemLibraries)
else()
  set(qink_bindir ${CMAKE_INSTALL_BINDIR})
endif()
install(TARGETS qink
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${qink_bindir})
if (UNIX AND NOT APPLE)
  set(app_id io.github.majd04_ad.QInk)
  install(FILES artwork/${app_id}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES artwork/${app_id}.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/mime/packages)
  install(FILES artwork/sources/qink-dark.svg
      DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
      RENAME ${app_id}.svg)
  install(FILES artwork/icons/QInk128.png
      DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps
      RENAME ${app_id}.png)
endif()

# Unit tests (Qt Test), run with ctest.
option(BUILD_TESTING "Build the unit tests" ON)
if (BUILD_TESTING)
  enable_testing()
  add_subdirectory(tests)
endif()
