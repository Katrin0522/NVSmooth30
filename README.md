# NVSmooth30

NVSmooth30 is a clean-room, source-available compatibility experiment for
running NVIDIA's `NvPresent64.dll` Smooth Motion path on SM86/RTX 30-series
hardware. It is not NVIDIA software and contains no NVIDIA binaries or copied
source code.

##Download Release##

https://www.nexusmods.com/site/mods/2344

1. Extract the version.dll into the game folder with the executable (Rename the version.dll into a .asi if needed, use Ultimate ASI Loader only if using ASI).
2. Download Nvidia Profile Inspector.
3. Open up Nvidia Profile Inspector and enable Smooth motion for your game and hit "Apply Changes" (You will need to do this everytime your drivers are updated)
4. Launch your game.

## Status and safety

This is an **alpha interoperability project**. It was designed against the
observed behavior of one reference `NvPresent64.dll` build, SHA-256:

`cd395d58f41c6e393c31a9898f2be3da83f7bc109a2228935c23e8c89b944c15`

It does not hard-code that build's internal RVAs. Runtime scanners require the validated compare/capability structure used by
the reference path and abort without patching when that structure is unknown. New NVIDIA versions can still change semantics, kernel formats, or
presentation behavior.

The CUDA step is conservative metadata retargeting, not a general SASS binary
translator. It is suitable only while the shipped SM89 kernels use instructions
that are valid on SM86. Unknown fatbin layouts are rejected instead of edited.

Do not use this in competitive or anti-cheat-protected games. Keep a backup of
every replaced file. A driver reset, game crash, corrupted frame, or black
screen remains possible.

## Building

Requirements:

- 64-bit Windows 10 or 11;
- Visual Studio 2022 with **Desktop development with C++**;
- Windows 10/11 SDK;
- CMake 3.24 or newer.

Run:

```bat
build_release.bat
```

The result is `build\Release\version.dll`. Copy it beside the game's main
executable. Do not copy `NvPresent64.dll`; NVSmooth30 loads the installed driver
copy from DriverStore.

## Configuration

Edit `NVSmooth30.ini` next to the loaded `version.dll` or `.asi` file. The mod creates it on first launch if the directory is writable. Existing files are preserved. Restart the game to apply changes. Missing or invalid settings use defaults. Environment variables are ignored.

| INI key | Default | Purpose |
|---|---:|---|
| `SM86_SMOOTH_MOTION` | `1` | Initial requested state for the experimental NvPresent wrapper controls. |
| `SM86_TOGGLE_KEY` | `F10` | Toggle while the game has focus, even with OSD disabled. F1–F12 except F11, or `NONE`. |
| `SM86_ENABLE_OSD` | `1` | Show the DirectX 11 overlay by default. F11 toggles visibility. Set to `0` to disable the overlay and hotkey. |
| `SM86_ENABLE_D3D11_BRIDGE` | `1` | Enable the experimental D3D11-to-D3D12 bridge; set to `0` to disable it. |
| `SM86_FORCE_VSYNC` | `0` | Force swapchain sync interval 1. |
| `SM86_DIAGNOSTICS` | `0` | Reserve verbose diagnostic behavior. |
| `SM86_LOW_LATENCY` | `1` | Request maximum frame latency 1 when supported. |
| `SM86_HALF_REFRESH_CAP` | `0` | Pace base frames at half the active refresh rate. |
| `SM86_BASE_FPS_CAP` | `0` | Explicit base-frame cap; zero disables it. |
| `SM86_BRIDGE_LINEARIZE` | `0` | Map sRGB source formats to linear for the bridge; default keeps source format. |
| `SM86_NVPRESENT_PATH` | auto | Override the full path to `NvPresent64.dll`. |

Example `NVSmooth30.ini`:

```ini
[NVSmooth30]
SM86_SMOOTH_MOTION=1
SM86_TOGGLE_KEY=F10
SM86_ENABLE_D3D11_BRIDGE=1
SM86_ENABLE_OSD=1
SM86_BASE_FPS_CAP=0
```

The hotkey requires a validated private NvPresent wrapper on the current presentation path. With no wrapper (including some DX11 fallback sessions), the command is unavailable. `[motion]` in `nvsmooth30.log` records each attempt. `REQUEST SENT` only confirms that the two undocumented calls returned. Driver behavior is unverified and may vary. Hotkey changes last for this session only.

Diagnostics are written to `nvsmooth30.log` beside the game executable.

`PRESENT` counts primary non-test Present calls per second, including attempts that may fail. It does not measure displayed or generated frames. `NVP: DETECTED` means the mod found an NvPresent wrapper or hook. `UNSEEN` means neither was detected. Neither state proves whether frame generation is running.

`DX11-DX12` indicates that the bridge handled the frame. `DX11 NATIVE` means the bridge was not attempted. `DX11 FALLBACK` means the bridge failed and the mod used the original Present path. Check `nvsmooth30.log` for details. The overlay supports single-sample 8-bit RGBA and BGRA DirectX 11 back buffers.

This fork includes [Chiamare's v0.1.1-r620fix](https://github.com/Chiamare/NVSmooth30/releases/tag/v0.1.1-r620fix) for NVIDIA drivers 621.01 and newer.

## Offline driver inspection

The regression inspector does not load or modify the DLL:

```bat
py tools\inspect_nvp.py "C:\path\to\NvPresent64.dll"
```

For the reference build it should find the validated `cmp [rcx+14h], 2/3` +
`SETGE SIL` capability structure, `NVP_Init_D3D`, and one writable configuration
target. Unknown layouts are intentionally unsupported until reviewed.

## Architecture

1. The version proxy loads the real Windows `version.dll` from System32.
2. The NvPresent module is located and inspected as a normal PE image.
3. The CUDA load path is intercepted through a named import or NvPresent's
   standard `GetProcAddress` import.
4. Only valid SM89 cubin entries are copied and retargeted to SM86; SM120 and
   unknown entries remain untouched.
5. Gate/config changes are applied as a transaction and restored on failure.
6. Shared DXGI vtables expose newly created game swapchains to the presentation
   path. D3D11 can optionally copy through a two-buffer D3D12 shadow swapchain.
7. The D3D11 bridge mirrors the reference shared-resource path: NT-handle sharing
   with a legacy SHARED fallback, D3D11 event-query synchronization, and validated
   NvPresent wrapper activation when the private wrapper object is discovered.

## Clean-room note

The project is organized from observed inputs, outputs, public PE/DXGI/D3D/CUDA
interfaces, and independently written code. It is not a variable-renamed
decompilation. The external binary that motivated the experiment is not
included and its authorship is not claimed.

## License

The independently written source in this archive is released under the MIT
License. NVIDIA, CUDA, DirectX, and Windows are trademarks of their respective
owners. No NVIDIA or third-party binaries are redistributed.
