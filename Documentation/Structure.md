# Repository Structure

`axodox-common` (NuGet id `Axodox.Common`) is a C++20 helper library targeting Windows. It packages reusable building blocks for desktop and Universal Windows Platform (UWP / "Windows Store") C++ projects, and is consumed by other projects either as a NuGet package or as a referenced Visual Studio project.

The build product is a pair of platform-specific DLLs (one for desktop, one for UWP) that share a single set of source files via a Visual Studio shared-items project. The same projects can also be built as static libraries, which ship as the `Axodox.Common.Static-vc143` package (built with VS 2022, linkable from VS 2022 and VS 2026).

## Top-level layout

```
axodox-common/
├── Axodox.Common.sln           Visual Studio solution
├── Axodox.Common.nuspec        NuGet package manifest
├── Axodox.Common.targets       MSBuild .targets shipped inside the NuGet package
├── Axodox.Common.Static.nuspec Static library package manifest template (per toolset)
├── Axodox.Common.Static.targets MSBuild .targets template of the static library packages
├── Axodox.Common.Static.Symbols.nuspec  Static library symbols (PDB) package manifest template
├── Axodox.Common.Static.Symbols.targets MSBuild .targets template of the symbols packages
├── build_nuget.ps1             Build + pack script (used locally and by CI)
├── run_tests.ps1               Build + run unit tests (used locally and by CI)
├── readme.md / README.md       User-facing documentation
├── LICENSE                     MIT license
├── .gitignore                  Standard Visual Studio gitignore
│
├── Axodox.Common.Shared/       Shared source files (headers + cpp)
├── Axodox.Common.Desktop/      Desktop DLL project (Win32 host)
├── Axodox.Common.Universal/    UWP DLL project (Windows Store host)
│
├── Tools/                      Build helpers (nuget.exe, vswhere.exe)
├── Output/                     NuGet pack output (gitignored)
├── packages/                   NuGet package cache (gitignored)
├── .github/workflows/          GitHub Actions configuration
└── Documentation/              This folder
```

## The three Visual Studio projects

The solution is built from three projects. The shared-items project is the only place real source lives; the two DLL projects only host the build.

| Project | Type | Purpose |
| --- | --- | --- |
| [Axodox.Common.Shared](../Axodox.Common.Shared/) | `.vcxitems` (shared items) | Holds every header and `.cpp`. Imported by the two DLL projects. |
| [Axodox.Common.Desktop](../Axodox.Common.Desktop/) | `.vcxproj` (DynamicLibrary) | Builds the Win32 desktop DLL `Axodox.Common.dll`. |
| [Axodox.Common.Universal](../Axodox.Common.Universal/) | `.vcxproj` (DynamicLibrary) | Builds the UWP / Windows Store DLL `Axodox.Common.dll`. |

Both DLL projects switch to a static library build when the `AxodoxCommonLinkage` MSBuild property is `Static` (`-p:AxodoxCommonLinkage=Static`). The static build defines `AXODOX_COMMON_STATIC`, disables whole program optimization (LTCG objects only link with the exact compiler that built them), writes debug info into a compiler PDB next to the `.lib` (`/Zi`, `Axodox.Common.pdb`), and writes to `static/<PlatformToolset>/bin|obj/<Platform>/<Configuration>/`, so it never mixes with the DLL outputs.

Each DLL project is intentionally minimal:

- A single translation unit, [common_includes.cpp](../Axodox.Common.Desktop/common_includes.cpp), is built locally as a precompiled header source (`PrecompiledHeader=Create`).
- All other code is pulled in via the `<ImportGroup Label="Shared">` import of [Axodox.Common.Shared.vcxitems](../Axodox.Common.Shared/Axodox.Common.Shared.vcxitems).
- Both define `AXODOX_COMMON_EXPORT` and `PLATFORM_WINDOWS`. The Universal project additionally defines UWP-specific switches (`WINAPI_FAMILY=WINAPI_FAMILY_APP`, `_WINRT_DLL`, `PLATFORM_UWP`).
- C++ language standard is **stdcpp20**, conformance mode is on, and the precompiled header is `common_includes.h`.

Supported configurations are `Debug` / `Release` × `Win32` / `x64` / `arm64`.

## Inside `Axodox.Common.Shared/`

The shared project is grouped by feature area. Each subfolder is one C++ namespace under `Axodox::`.

```
Axodox.Common.Shared/
├── common_includes.h           Precompiled header — STL / DirectX / WinRT pulls + AXODOX_COMMON_API macro
│
├── Include/                    Public umbrella headers consumers include
│   ├── Axodox.Collections.h
│   ├── Axodox.Graphics.h
│   ├── Axodox.Infrastructure.h
│   ├── Axodox.Json.h
│   ├── Axodox.Security.h
│   ├── Axodox.Storage.h
│   ├── Axodox.Threading.h
│   └── Axodox.UI.h
│
├── Collections/                Axodox::Collections — generic containers and allocators
├── Graphics/                   Axodox::Graphics — Direct3D 11 / Direct2D wrappers (Windows-only)
│   ├── Buffers/                  Constant / Index / Structured / Vertex / generic GraphicsBuffer
│   ├── Devices/                  GraphicsDevice, DeviceContext, DrawingController, base GraphicsResource, GraphicsTypes
│   ├── Math/                     Point, Rect, Size value types
│   ├── Meshes/                   Mesh, IndexedMesh, SimpleMesh, Primitives, VertexDefinitions
│   ├── Shaders/                  ComputeShader / DomainShader / GeometryShader / HullShader / PixelShader / VertexShader
│   ├── States/                   BlendState, DepthStencilState, RasterizerState, SamplerState
│   ├── Swap Chains/              CompositionSwapChain, CoreSwapChain, HwndSwapChain, XamlSwapChain (note: folder name has a space)
│   ├── Textures/                 Texture2D family (RenderTarget2D, DepthStencil2D, StagingTexture2D, etc.) + TextureData
│   └── Helpers.{h,cpp}
├── Infrastructure/             Axodox::Infrastructure — foundational utilities (logging, events, DI, traits, UUID, etc.)
├── Json/                       Axodox::Json — JSON DOM (json_value / json_object / json_array / …) + json_serializer
├── Security/                   Axodox::Security — Win32 access control: current-user-only security attributes, ownership checks (desktop only)
├── Storage/                    Axodox::Storage — streams, file IO, COM helpers, settings, UWP storage glue
├── Threading/                  Axodox::Threading — events, async ops, blocking collection, dispatchers, parallel, thread pool
└── UI/                         Axodox::UI — minimal Win32 Window wrapper (desktop only)
```

### Module → public umbrella mapping

Consumers are expected to include the umbrella header for the module they need (the README spells this out: `#include "Include/Axodox.*.h"`). Each umbrella file just `#include`s the per-feature headers and is `#ifdef`-guarded for platform-specific subsets.

| Namespace | Umbrella header | Conditional content |
| --- | --- | --- |
| `Axodox::Collections` | [Include/Axodox.Collections.h](../Axodox.Common.Shared/Include/Axodox.Collections.h) | `ObservableExtensions.h` is Windows-only |
| `Axodox::Graphics` | [Include/Axodox.Graphics.h](../Axodox.Common.Shared/Include/Axodox.Graphics.h) | Math types are always available; the rest requires `USE_DIRECTX` and `PLATFORM_WINDOWS` |
| `Axodox::Infrastructure` | [Include/Axodox.Infrastructure.h](../Axodox.Common.Shared/Include/Axodox.Infrastructure.h) | `Win32`, `Half`, `Environment`, `WinRtDependencies` are Windows-only |
| `Axodox::Json` | [Include/Axodox.Json.h](../Axodox.Common.Shared/Include/Axodox.Json.h) | None |
| `Axodox::Security` | [Include/Axodox.Security.h](../Axodox.Common.Shared/Include/Axodox.Security.h) | Entire content is Windows desktop-only |
| `Axodox::Storage` | [Include/Axodox.Storage.h](../Axodox.Common.Shared/Include/Axodox.Storage.h) | `UwpStorage`, `SettingManager`, `ComHelpers` are Windows-only |
| `Axodox::Threading` | [Include/Axodox.Threading.h](../Axodox.Common.Shared/Include/Axodox.Threading.h) | `UwpThreading`, `BackgroundThread`, `ThreadPool` are Windows-only |
| `Axodox::UI` | [Include/Axodox.UI.h](../Axodox.Common.Shared/Include/Axodox.UI.h) | Entire content is Windows-only |

### Module summaries

**Infrastructure** — Bedrock utilities that the rest of the library depends on. The tightly-coupled set: `Logger`, `Events`/`EventAggregator` (token-based publish/subscribe), `DependencyContainer` (singleton/transient DI with child containers), `value_ptr` (deep-copying smart pointer used heavily by the Json DOM), `LifetimeToken` / `LifetimeExecutor`, `NamedEnum` (macro-driven reflectable enums), `Traits` / `Concepts`, `Half` (16-bit float), `Uuid`, `Stopwatch`, `BitwiseOperations`, `BufferAllocator`, `TypeRegistry` / `TypeKeySource` (runtime polymorphic type discovery used by JSON), and Win32 / WinRT bridging headers.

**Threading** — Concurrency primitives. `manual_reset_event` and `event_timeout` (in `Threading/Events.h`), `blocking_collection<T>` (the producer/consumer queue used by Logger), `async_operation` / `async_operation_source` (cancellable progress-bearing operations), `manual_dispatcher`, `parallel`, `recursion_lock`, `locked_ptr`, plus the Windows-specific `background_thread`, `thread_pool`, and UWP threading shims.

**Collections** — `aligned_allocator`, `Hasher`, `ObjectPool`, `value_bag` (heterogeneous owning container, see [ValueBag.h](../Axodox.Common.Shared/Collections/ValueBag.h)), and Windows-only `ObservableExtensions` over WinRT collections.

**Storage** — Stream abstraction (`stream` base, `array_stream`, `memory_stream`, `file_stream`), free-function file IO (`read_file`, `try_read_file`, `write_file`, …), `app_folder()` / `lib_folder()` discovery, and Windows-only `SettingManager`, `UwpStorage`, COM helpers.

**Json** — Hand-rolled JSON DOM with `json_value` as a polymorphic base and concrete `json_object`, `json_array`, `json_string`, `json_number`, `json_boolean`, `json_null` derivatives, all owned through `Infrastructure::value_ptr`. `JsonSerializer.h` provides `json_serializer<T>` specializations and a `json_property<T>` mechanism that lets a `json_object_base`-derived class declare members which auto-register their offsets for round-tripping (including support for polymorphic types via `derived_types` and `$type`-discriminated objects).

**Graphics** — Direct3D 11 / Direct2D wrapper layer. `GraphicsDevice` and `GraphicsDeviceContext` are the entry points; resources (`GraphicsResource`, `GraphicsBuffer`, `Texture2D` family) and pipeline state objects (`BlendState`, `DepthStencilState`, `RasterizerState`, `SamplerState`) are built on top. Includes a complete shader stage hierarchy and four swap-chain variants (HWND, XAML, CoreWindow, Composition). Math primitives (`Point`, `Rect`, `Size`) live in this module too and are available even without DirectX.

**UI** — A single thin `Window` class that wraps a desktop `HWND` with `Resized` / `Painting` events. Compiled out of UWP builds.

## Build, packaging, and consumption

### Local build flow

```
build_nuget.ps1 [-Linkage Dynamic|Static] [-Toolset v143|v145] [-VisualStudio Latest|2022|2026]
  ├─ vswhere → locate the selected (by default the latest) Visual Studio
  ├─ vcvars64.bat → import build env
  ├─ MSBuild.exe Axodox.Common.sln × { Debug, Release } × { x64, x86, arm64 }
  │    (Static adds -p:AxodoxCommonLinkage=Static -p:PlatformToolset=<toolset>)
  └─ nuget.exe pack <nuspec>.Patched.nuspec → Output/ (static: library + .Symbols package)
```

`-Linkage Dynamic` (the default) packs [Axodox.Common.nuspec](../Axodox.Common.nuspec). `-Linkage Static` packs two packages from templates, after replacing their `$toolset$` / `$toolsetVersion$` tokens: `Axodox.Common.Static-vc<toolset version>` ([nuspec](../Axodox.Common.Static.nuspec), [targets](../Axodox.Common.Static.targets)) with the libraries, and `Axodox.Common.Static-vc<toolset version>.Symbols` ([nuspec](../Axodox.Common.Static.Symbols.nuspec), [targets](../Axodox.Common.Static.Symbols.targets)) with their PDBs, depending on the exact same version of the former. `-Toolset` defaults to the toolset of the selected Visual Studio (VS 2022 → `v143`, VS 2026 → `v145`); passing another one needs that toolset installed. With both Visual Studio versions installed, `.\build_nuget.ps1 -Linkage Static -VisualStudio 2022` builds the vc143 package locally.

The nuspec is patched during packing to inject the package version (`PACKAGE_VERSION`), branch, and commit.

### Layout of the produced NuGet package

[Axodox.Common.nuspec](../Axodox.Common.nuspec) defines this package layout:

```
build/native/Axodox.Common.targets   ← MSBuild targets imported by consumers
include/                              ← every *.h from Axodox.Common.Shared
lib/desktop/<Platform>/<Config>/      ← Desktop .lib / .exp
lib/universal/<Platform>/<Config>/    ← Universal .lib / .exp
bin/desktop/<Platform>/<Config>/      ← Desktop .dll / .pdb
bin/universal/<Platform>/<Config>/    ← Universal .dll / .pdb
```

[Axodox.Common.Static.nuspec](../Axodox.Common.Static.nuspec) defines the layout of the static library packages:

```
build/native/Axodox.Common.Static-vc<ver>.targets  ← MSBuild targets imported by consumers
include/                                          ← every *.h from Axodox.Common.Shared
lib/desktop/<Platform>/<Config>/Axodox.Common.lib ← Desktop static library
lib/universal/<Platform>/<Config>/Axodox.Common.lib ← Universal static library
```

The `.Symbols` packages hold `build/native/Axodox.Common.Static-vc<ver>.Symbols.targets` and the matching `lib/<runtime>/<Platform>/<Config>/Axodox.Common.pdb` files.

The PDBs are in a separate package because together with the libraries they would exceed nuget.org's ~250 MB package limit. They cannot be a `.snupkg` either: nuget.org's symbol server only accepts portable (managed) PDBs, and a static library's PDB is needed at link time anyway, not at debug time.

### Consumer integration ([Axodox.Common.targets](../Axodox.Common.targets))

The `.targets` file selects desktop vs. universal automatically based on `$(ApplicationType)` (set to `Windows Store` for UWP). It then:

1. Adds the matching `lib/<runtime>/<Platform>/<Configuration>` directory to `<AdditionalLibraryDirectories>` and links every `.lib` it finds.
2. Adds the include directory to `<AdditionalIncludeDirectories>`, and defines `PLATFORM_WINDOWS`, so the headers are read with the definitions the DLLs were built with.
3. Copies the matching DLL/PDB pair to the output directory with `<CopyToOutputDirectory>Always</CopyToOutputDirectory>`.

The environment variable **`AxodoxCommon-Location`** overrides the package-relative paths so a consumer can point at a local source build of either DLL project, and a `<ProjectReference>` to the matching `.vcxproj` is added automatically when this override is set. This is what lets the user develop the library and a consumer side-by-side.

### Static library consumer integration ([Axodox.Common.Static.targets](../Axodox.Common.Static.targets))

The static packages select desktop vs. universal the same way, then:

1. Define `AXODOX_COMMON_STATIC` for consumers, so `AXODOX_COMMON_API` expands to nothing instead of `dllimport`, and `PLATFORM_WINDOWS`, so the headers are read with the definitions the libraries were built with.
2. Add the include directory, unless `AxodoxCommon-AddIncludeDirectories` is `false` (for consumers with headers on the same paths, which add `$(AxodoxCommon-Includes)` to selected files instead), and link `lib/<runtime>/<Platform>/<Configuration>/Axodox.Common.lib`. System libraries the library needs (D3D, DXGI, WinSock, …) follow through the `#pragma comment(lib, …)` directives embedded in its objects.
3. Fail the build early when the consumer's toolset is older than the one that built the package (a `v145` library cannot be linked by `v143`), or when the package has no library for the current runtime / platform / configuration.
4. Pass `/ignore:4099` to the linker unless the `.Symbols` package is referenced too (it sets `AxodoxCommon-HasSymbols`), so linking without PDBs does not emit a warning per object.

The objects of the libraries reference their compiler PDB by name, and `link.exe` looks for it next to the `.lib`. The `.Symbols` package therefore copies `Axodox.Common.pdb` beside the library of the referenced static package (in the packages folder) right before `Link`; the linker then merges the library's debug info into the consumer's own PDB.

The static libraries use the dynamic CRT (`/MD`, `/MDd`), like the DLLs, so consumers must too.

### CI ([.github/workflows/build.yml](../.github/workflows/build.yml))

Triggers on pushes and pull requests to `main`. A matrix builds each package on its own runner:

| Package | Runner | Toolset | Runs tests |
| --- | --- | --- | --- |
| `Axodox.Common` | `windows-2025-vs2026` | v145 | yes |
| `Axodox.Common.Static-vc143` | `windows-2022` | v143 | yes |

The static package is only built with v143: toolsets since VS 2015 are binary compatible as long as the final link uses the same or a newer toolset, so v145 (VS 2026) projects link it too. A v145 build (`Axodox.Common.Static-vc145`) can be added back as another matrix entry on `windows-2025-vs2026` with `toolset: v145`.

Each job uploads its `.nupkg` files as an artifact (the static job produces the library and the `.Symbols` package). On `main` only, a `publish` job waits for every build, pushes all packages to nuget.org (trusted publishing via OIDC), and creates a GitHub release with them.

## Cross-cutting build-time switches

These macros gate functionality, mostly inside [common_includes.h](../Axodox.Common.Shared/common_includes.h) and the umbrella headers:

| Macro | Set by | Effect |
| --- | --- | --- |
| `PLATFORM_WINDOWS` | `.vcxproj` (both DLL projects) and the `.targets` of both packages; auto-defined when `WIN32` is set | Enables all Windows-only headers, links Windows SDK libs |
| `PLATFORM_UWP` | Universal `.vcxproj` only | Enables UWP-specific code paths (e.g. logger uses `FileLoggingSession`) |
| `AXODOX_COMMON_EXPORT` | Both DLL projects | Switches `AXODOX_COMMON_API` to `__declspec(dllexport)` and pulls in WinRT projection headers |
| `AXODOX_COMMON_STATIC` | Static library build (`AxodoxCommonLinkage=Static`) and the static package `.targets` | Makes `AXODOX_COMMON_API` empty, both inside the library and for consumers |
| `AXODOX_COMMON_API` | header macro | `dllexport` inside the library, `dllimport` for consumers, empty for static linkage |
| `USE_DIRECTX` | Consumer-defined | Enables D3D-dependent surface area in `Axodox.Graphics.h`. Implicitly true inside the library because `AXODOX_COMMON_EXPORT` is defined |
| `USE_GLOBAL_DEPENDENCIES` | Consumer-defined | Exposes a process-wide `dependency_container dependencies` from `DependencyContainer.h` |

When consuming the library on Windows, including any header automatically links `Axodox.Common.lib` via `#pragma comment(lib, …)` in `common_includes.h`.
