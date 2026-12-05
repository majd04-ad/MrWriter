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

set(MR_WRITER_VERSION "${ver_major}.${ver_minor}.${ver_patch}")

project(MrWriter VERSION ${MR_WRITER_VERSION})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

message("                     -= MrWriter ${MR_WRITER_VERSION} =-")
message("0xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx0")
message(",                       ....';;;,'..                       ,")
message(",                 .:dOXWXOk0NMMMMMMWx..;'.                 ,")
message(",             .cOWMMMWXOkOXMMMMMMWx..ckkkkx'               ,")
message(",           c0MMMMWX0kk0NMMMMMMWd..lkkkkkc..cko,           ,")
message(",        .dWMMMWX0kk0XWMMMMMMWo..okkkkx: .lkkkkkx:         ,")
message(",       oWMMMWKkk0XWMMMMMMMNo .okkkkx; .okkkkkkkkkx;       ,")
message(",     'XMMMMXkk0NMMMMMMMMNl .okkkkx; .okkkkkkkkkkkkko      ,")
message(",    :WMMMW0kONMMMMMMMMNc  .',:dx, 'dkkkkkkkkkkkkkx; .'    ,")
message(",   lMMMMWOk0WMMMMMMMMo :xKXKOo. .dkkkkkkkkkkkkkx; 'okk,   ,")
message(",  ;MMMMMXkkWMMMMMMMMO oMMMMMMMMo :kkkkkkkkkkkx, 'dkkkkx   ,")
message(",  NMMMMMNkkWMMMMMMMN.'MMMMMMMMMM' kkkkkkkkkd, 'dkkkkd, :  ,")
message(", lMMMMMMWOk0MMMMMMM; XMMMMMMMMMW..llloxkkd' ,dkkkkd' cXMl ,")
message(", 0MMMMMMMNkkNMMMMMx xMMMMMMMMMK. ,cll:... ;xkkkkd' lNMMM0 ,")
message(", WMMMMMMMMOkKMMMMX ;MMMMMMMMMMXkWMMMMMMK, okkko. lNMMMMMW ,")
message(", WMMMMMMMWkkXMMMW' 0WMMMMMMMMMMMMMMMMMMMM..ko..oNMMMMMMMW ,")
message(", KMMMMMMMXkkWMMMo '...;kWMMMMMMMMMMMMMMMM, ..dWMMMMMMMMMK ,")
message(", oMMMMMMWOkKMMMK 'kkkxl..xMMMMMMMMMMMMMMd .xWMMMMMMMMMMMo ,")
message(", .WMMMMMNkkNMMW. xkkkkkkl :MMMMMMMXko;..'kWMMMMMMMMMMMMW. ,")
message(",  cMMMMMWkkXMMl okkkkkkkk: xKkl;..,cx0NMMMMMMMMMMMMMMMMc  ,")
message(",   dMMMMM0kOWO ;kkkkkxo:,. .;lkKWMMMMMMMMMMMMMMMMMMMMMd   ,")
message(",    oMMMMW0kk..dl:'...:oOXWMMMMMMMMMMMMMMMMMMMMMMMMMMo    ,")
message(",     ;NMMMW0, .':dONMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMN;     ,")
message(",      .kMMMMWNMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMk.      ,")
message(",        'OMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMO'        ,")
message(",          .dNMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMNd.          ,")
message(",             'dXMMMMMMMMMMMMMMMMMMMMMMMMMMXd'             ,")
message(",                .;oOXWMMMMMMMMMMMMMMWXOo;.                ,")
message(",                      .';:cllllc:;'.                      ,")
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

# Compiler settings shared by every MrWriter target.
function(mrwriter_target_defaults target)
  if (NOT MSVC)
    target_compile_options(${target} PRIVATE -fPIC -Wall -Wextra -Wpedantic)
  endif()
  if (CMAKE_BUILD_TYPE MATCHES Release)
    target_compile_definitions(${target} PRIVATE QT_NO_DEBUG_OUTPUT)
  endif()
endfunction()

# Document model: pages, strokes, text, images, selection and the .moj/.xoj/PDF file formats.
# A static library so that the application and the unit tests share the same code.
add_library(MrWriterCore STATIC
    src/document.cpp
    src/document.h
    src/element.cpp
    src/element.h
    src/gzip.cpp
    src/gzip.h
    src/image.cpp
    src/image.h
    src/logging.cpp
    src/logging.h
    src/mrdoc.cpp
    src/mrdoc.h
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
    src/version.h
    )
target_include_directories(MrWriterCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(MrWriterCore PUBLIC Qt6::Core Qt6::Gui PRIVATE ZLIB::ZLIB)
mrwriter_target_defaults(MrWriterCore)

# Application: widgets, input handling, undo commands and dialogs. Everything but
# main() and the resources is a static library, so that tests can use the widgets.
add_library(MrWriterApp STATIC
    src/appsettings.cpp
    src/appsettings.h
    src/colorbutton.cpp
    src/colorbutton.h
    src/commands.cpp
    src/commands.h
    src/keypresseater.cpp
    src/keypresseater.h
    src/mainwindow.cpp
    src/mainwindow.h
    src/pagesettingsdialog.cpp
    src/pagesettingsdialog.h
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
target_link_libraries(MrWriterApp PUBLIC MrWriterCore Qt6::Widgets Qt6::Core Qt6::Gui)
mrwriter_target_defaults(MrWriterApp)

set(SOURCES
    artwork/myresource.qrc
    src/main.cpp
    )

if (APPLE)
  set(osx_icon "${CMAKE_SOURCE_DIR}/artwork/macos/MrWriter.icns")
  set_source_files_properties(${osx_icon} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
  add_executable(MrWriter MACOSX_BUNDLE ${osx_icon} ${SOURCES})
  set_target_properties(MrWriter PROPERTIES
      BUNDLE True
      MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/artwork/macos/Info.plist
  )
else()
  add_executable(MrWriter ${SOURCES})
endif()

if (WIN32)
  set_target_properties(MrWriter PROPERTIES WIN32_EXECUTABLE true)
endif()

target_link_libraries(MrWriter PRIVATE MrWriterApp)
mrwriter_target_defaults(MrWriter)

# Installation: the application, and on Linux its desktop entry and icon.
include(GNUInstallDirs)
install(TARGETS MrWriter
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if (UNIX AND NOT APPLE)
  install(FILES artwork/MrWriter.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES artwork/icons/MrWriter128.png
      DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps
      RENAME MrWriter.png)
endif()

# Unit tests (Qt Test), run with ctest.
option(BUILD_TESTING "Build the unit tests" ON)
if (BUILD_TESTING)
  enable_testing()
  add_subdirectory(tests)
endif()
