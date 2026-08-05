# AGENTS.md

## Workspace

- Project root: `D:\QtProjects\DimensionX`.
- Shell: PowerShell on Windows.
- Prefer concise Chinese responses when the user speaks Chinese.

## Project Structure

- This is a Qt/qmake workspace. The root `DimensionX.pro` uses `TEMPLATE = subdirs`.
- Root subprojects:
  - `DimensionX/`: main Qt Widgets application. Entry point is `DimensionX/main.cpp`; UI and app logic live in `mainwindow.*`, `machine.*`, `dimxmachine.*`, `widgets/`, DXF forms, camera forms, motion panels, history/settings forms, SQLite helpers, Modbus TCP server, and MES parser code.
  - `DimensionPLC/`: Qt Widgets library built with `TEMPLATE = lib` and `DEFINES += DIMENSIONPLC_LIBRARY`. Contains PLC-facing forms, thread code, events, and kit helpers.
  - `SerialPortEx/`: subdirs project that contains `SerialPortEx/SerialPortEx.pro`; used as a serial-port library dependency by the main app.
  - `WidgetCAD/`: Qt Widgets/OpenGL CAD library built with `TEMPLATE = lib` and `DEFINES += WIDGETCAD_LIBRARY`. Contains CAD file parsing, device scene, canvas view, graphics items, and DXF-facing interfaces.
- Other notable root paths:
  - `third_party/`: local libraries and vendor dependencies linked by qmake.
  - `docs/`: project documentation.
  - `build/`: local build outputs.
  - `build_release.bat`: Release build script for the full qmake workspace.

## Build And Runtime Notes

- The main project uses Qt Widgets, Qt SQL, and Qt OpenGL Widgets.
- `DimensionX/DimensionX.pro` is configured for C++17 and precompiled header `pch.h`.
- `WidgetCAD/WidgetCAD.pro` is configured for C++20 and precompiled header `pch.h`.
- `DimensionPLC/DimensionPLC.pro` is configured for C++17.
- The Release build script expects:
  - Qt qmake at `C:\Qt\6.7.3\msvc2022_64\bin\qmake.exe`.
  - Visual Studio with MSVC x64 tools discoverable through `vswhere.exe`.
  - Build directory `build\Desktop_Qt_6_7_3_MSVC2022_64bit-Release`.
- `build_release.bat` runs qmake against root `DimensionX.pro`, then runs `nmake /f Makefile release`.
- External dependencies referenced from qmake include OpenCV, HALCON 24, `libdxfrw`, ZeroMQ, `DimensionCamera`, `VinoRT`, and `MSerialsPLC`.
- Local library link dependencies include `WidgetCAD`, `SerialPortEx`, and `DimensionPLC`.

## Collaboration Notes

- If the user asks to "启动", inspect the project entry points first, then start the most appropriate local app or dev server.
- **Launch the app from within its directory**, not from the project root. The executable path is:
  ```powershell
  cd build\Desktop_Qt_6_7_3_MSVC2022_64bit-Release\DimensionX\release; Start-Process .\DimensionX.exe
  ```
- For this repository, prefer the existing qmake/Qt workflow. Start from root `DimensionX.pro` or `build_release.bat` unless the user asks for a different configuration.
- If the user changes direction, follow the latest request and stop pursuing the previous one.
- Before editing files, briefly explain what will be changed.
- Avoid overwriting existing user work. Check for existing files when possible, and use additive or narrowly scoped edits.

## File And Command Practices

- Use PowerShell-friendly commands on Windows.
- Use `apply_patch` for manual file edits.
- Do not run destructive commands such as `git reset --hard` or broad deletes unless explicitly requested.
- If a command fails because of sandboxing or permissions and it is required for the task, request escalation with a short justification.

## Verification

- After code or configuration changes, run the smallest relevant check available.
- For frontend or local app changes, launch or inspect the running app when practical and report the URL or process status.
