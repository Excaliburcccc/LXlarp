# LXlarp++ standalone release

The 0.2.0 candidate targets Windows x64 NVIDIA. Extract into a fresh folder and open `LXlarp/LXlarp.exe`. Select the folder containing your own game files. The launcher supplies the title filename and intro switch internally. It keeps saves, settings, cache and logs under the package root. The optional series command files use the same launcher. The 0.1.0 overlay remains available under its original tag.

## Runtime inventory

[The manifest](../packaging/runtime.json) records the source URL, version, download SHA-256, destination and installed SHA-256 for each vendor file. The build downloads directly from the vendors. The source of the shader compiler and shader set is the pinned Git submodule. No Neo package is read.

| Component | Source and delivery |
|---|---|
| LXlarp.exe and bin/larp.exe | Native optimized build with the static MSVC runtime. No app-local Visual C++ DLLs. |
| Replacement shaders | [LarpCity shader sources](https://github.com/larpcity/larp/tree/06c7b8573e2062678a3f8ee3e463ee9abffc2d48/shaders/replace) and [compiler driver](https://github.com/larpcity/larp/blob/06c7b8573e2062678a3f8ee3e463ee9abffc2d48/apps/larp/build.rs), compiled with Windows SDK DXC. Includes binding metadata, both heap layouts and NVIDIA variants. |
| SDL 3.4.0 | [Official x64 archive](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.0), DLL and license included. |
| AMD FidelityFX SDK 2.4.0 | Three signed DLLs from [the SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/tree/v2.4.0/Kits/FidelityFX/signedbin) with [AMD notices](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/blob/v2.4.0/Kits/FidelityFX/docs/license.md). FSR support does not make this the AMD GPU build. |
| Microsoft Direct3D Agility 1.620.2 | Optional direct [NuGet download](https://www.nuget.org/packages/Microsoft.Direct3D.D3D12/1.620.2) via configure.cmd. Only the x64 core and license are installed. Windows D3D12 fallback may lack byte-offset views. |
| NVIDIA DLSS 310.9.16 | Optional direct [vendor download](https://github.com/NVIDIA/DLSS/tree/v310.9.16/lib/Windows_x86_64/rel) via configure.cmd, with [terms](https://github.com/NVIDIA/DLSS/blob/v310.9.16/LICENSE.txt). |

Review the vendor terms before installing graphics components. The setup script verifies existing files, rejects mismatches and installs missing files only. It never needs a game directory or elevated privileges. No optional vendor files enter the build ZIP.

## Build and verify

Use a clean checkout, PowerShell 7, Git, Visual Studio Build Tools with the Windows SDK and DXC, CMake, Ninja and rustup. The native runtime is C++. Rust compiles only the upstream shader build driver during packaging. Use separate build directories per configuration and a fresh output directory per version.

```powershell
git submodule update --init third_party/larp
rustup toolchain install 1.98.1-x86_64-pc-windows-msvc --profile minimal
.github/ci/build-and-test.ps1 -Bin "$PWD\build\standalone" -Configuration RelWithDebInfo -ForkRelease
tools/package-standalone.ps1 -Bin "$PWD\build\standalone" -Output "$PWD\build\dist" -Cache "$PWD\build\downloads"
tools/test-standalone.ps1 -Zip (Get-Item build/dist/*.zip).FullName
```

Add `-Graphics` to the last command to test the optional direct downloads as well. A separate local clone holding the same submodule commit can be passed as `-Source` to the packager. The shader driver builds from a clean Git export and ignores local modifications. Intermediate build and test directories are retained beside the ZIP for inspection.

[Release checks](../.github/workflows/release-check.yml) run on pushes to main and manual dispatch. The native job packages, extracts, verifies and renders launcher screens. The Rust-linked job checks the alternate linkage. CI retains the native ZIP and checksum for seven days. Publication is a separate step.

## Release checklist

- Bump [VERSION](../VERSION) for each published tag. Use three numeric components of up to six digits without leading zeroes, for example `lxlarp-0.2.0`. Set prerelease status on GitHub. Launchers compare numeric tags within one family.
- Reconfigure after committing. Verify the tag, executable, package markers and matching source commit. Include access to the pinned shader sources and all notices.
- For dependency updates, check vendor terms and hashes, shader variants, architecture and runtime compatibility. Keep the vendor checksum review separate from downloads.
- Test on a clean Windows PC with the intended graphics configuration and user-supplied game files. Record GPU, driver, startup, cold and warm cache timing, audio, input, saves, and an extended streaming session. Record known limitations in release notes.
