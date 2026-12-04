# Release HowTo

Build in Release mode first, as described in the README. The commands below assume the build
directory is `build`.

## macOS

* `macdeployqt build/bin/MrWriter.app -dmg`
  * copies the Qt frameworks and plugins into the app bundle
  * writes the disk image `build/bin/MrWriter.dmg`
* Distributing to other machines without Gatekeeper warnings needs code signing and notarization,
  which this HowTo does not cover.
* ship it

## Windows

* `windeployqt --release build\bin\Release\MrWriter.exe`
  * copies the Qt DLLs and plugins (platforms, imageformats, printsupport, styles) next to the executable
* `zlib1.dll` is copied next to the executable at build time by the vcpkg toolchain
* users need the Microsoft Visual C++ Redistributable (x64), or ship its installer alongside
* zip the `build\bin\Release` folder
* ship it

## Linux

Distribution packages build against the system Qt 6 and need no bundling.
A package installs:

* `build/bin/MrWriter` to `/usr/bin/MrWriter`
* `appdir/usr/share/applications/MrWriter.desktop` to `/usr/share/applications/`
* `MrWriter128.png` to `/usr/share/icons/hicolor/128x128/apps/MrWriter.png`

The CMake `install()` rule writes into `build/appdir` (an AppImage layout), so packages install these
files by hand. The former AppImage build used linuxdeployqt, which does not support Qt 6; an AppImage
would now need linuxdeploy with its Qt plugin, which is not set up.
