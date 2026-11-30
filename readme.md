## Introduction

This repository contains helper classes for my projects, which mostly target Windows.

## Documentation

- [Repository structure](Documentation/Structure.md) — projects, modules, build flow, and consumer integration.
- [Coding conventions](Documentation/Conventions.md) — naming, formatting, and organization rules used throughout the codebase.

Module guides:

- [Json](Documentation/Json.md) — JSON DOM, `json_serializer<T>`, and declarative property-based binding via `json_object_base`.
- [Storage](Documentation/Storage.md) — `stream` abstraction, file/memory/array streams, file IO helpers, folder discovery, and the UWP `SettingManager`.
- [Threading](Documentation/Threading.md) — synchronization events, `blocking_collection`, cancellable `async_operation`, dispatchers, `background_thread`, locks, and module init helpers.
- [Infrastructure](Documentation/Infrastructure/Readme.md) — events, dependency injection, logging, traits/concepts, named enums, smart pointers, bit/memory utilities, UUIDs, text helpers, lifetime tokens, and Win32/WinRT bridges. Sub-topics live in the same folder.
- [Graphics](Documentation/Graphics/Readme.md) — Direct3D 11 / Direct2D wrappers: devices, buffers, textures, shaders, pipeline states, swap chains, meshes, and 2D math. Subfolder topic guides live in the same folder.

## Licensing

The source code of this library is provided under the MIT license.

## Integrating the component

Prebuilt versions of the project can be retrieved from Nuget under the name `Axodox.Common` and added to Visual Studio C++ projects (both desktop and UWP projects are supported) with the x64 platform.

Basic integration:
- Add the `Axodox.Common` packages to your project
- Ensure that your compiler is set to **C++20**, we also recommend enabling all warnings and conformance mode
- Add the following include statement to your code file or precompiled header: `#include "Include/Axodox.*.h"`

### Static libraries

If you would rather link the library statically, use the `Axodox.Common.Static-vc143` package instead of `Axodox.Common` (do not reference both). It is built with Visual Studio 2022 (v143 toolset) and works with both Visual Studio 2022 and 2026 (v143 and v145 toolsets).

A static library can only be linked with the toolset which built it or a newer one, the package stops the build with an error otherwise. The libraries are built with the dynamic C++ runtime (`/MD`, `/MDd`), so your project must use it as well. The package defines `AXODOX_COMMON_STATIC` and `PLATFORM_WINDOWS` for your project, no further setup is needed. If your project has headers on the same paths as the library (e.g. `Infrastructure/Traits.h`), set the `AxodoxCommon-AddIncludeDirectories` property to `false` and add `$(AxodoxCommon-Includes)` to the include directories of the files using the library only.

To debug into the library code, also add the `Axodox.Common.Static-vc143.Symbols` package: it contains the PDBs, which are linked into your own PDB at build time.

# Building the project

Building the library is required to make and test changes. You will need to have the following installed to build the library:

- [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/)
  - Select the following workloads:
    - Desktop development with C++    
    - Game development with C++
    - Universal Windows Platform development
    - C++ (v143) Universal Windows Platform tools

You can either run `build_nuget.ps1` or open `Axodox.Common.sln` and build from Visual Studio.

Once you have built the library, you override your existing nuget package install by setting the `AxodoxCommon-Location` environment variable to point to your local build. 

> For example `C:\dev\axodox-common\Axodox.Common.Universal` for an UWP app and `C:\dev\axodox-common\Axodox.Common.Desktop` for a desktop app.

This allows to add all projects into the same solution and make changes on the library and your app seamlessly without copying files repeatedly.