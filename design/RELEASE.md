# LXlarp++ release checks

The first target is a Windows NVIDIA **developer overlay**. It needs a clean, matching Neo runtime. It contains two executables, two version markers, the licence and notices. It excludes dependencies, game files, saves, settings, caches and logs.

## Version and launcher

Set [VERSION](../VERSION) to three decimal components, each 0–999999 without leading zeroes. Configure with `-DLXLARP_RELEASE=ON`. For example, `0.1.0` yields tag `lxlarp-0.1.0` and window title `LXlarp++ · v0.1.0`. Keep prerelease status in GitHub release metadata. Suffixes are outside this tag format. Bump VERSION for every published build.

The launcher compares numeric components of fork tags in the returned release list. It keeps Neo test ordering for legacy lists and reports unknown when comparing different families. The launcher checks for updates. It does not install them.

## Build and verify

Use a clean checkout at the intended commit. Run PowerShell 7 from the repository root with the [Windows build prerequisites](../README.md). Use a new output directory per build.

```powershell
.github/ci/build-and-test.ps1 -Bin "$PWD\build\native" -Configuration RelWithDebInfo -ForkRelease
tools/package-overlay.ps1 -Bin "$PWD\build\native" -Output "$PWD\build\dist"
git submodule update --init third_party/larp
rustup toolchain install 1.98.1-x86_64-pc-windows-msvc --profile minimal
.github/ci/build-and-test.ps1 -Bin "$PWD\build\linked" -Configuration RelWithDebInfo -ForkRelease -RustGpu -FetchRust
```

Reconfigure after changing commits. CMake records the commit at configure time. The packager checks the native build configuration and executable identity. Compare the ZIP's `Get-FileHash` output with its adjacent `.sha256` file before use.

[PR checks](../.github/workflows/ci.yml) keep the native Debug job. [Release checks](../.github/workflows/release-check.yml) run both optimized builds on pushes to main and manual dispatch, including unit, launcher and reference tests. Only the native job verifies packaging. Neither workflow tags, uploads or publishes a release.

## Manual acceptance before publication

1. Record the exact upstream snapshot and runtime archive checksum. Verify the archive and extract to a fresh directory. Keep the existing installation and saves separate.
2. Extract the overlay beside the fresh `LarpNeo` directory so its contents merge into that directory. Confirm `BUILD.txt`, `bin/package.txt` and `bin/larp.exe --version` agree. The launcher retains the filename `LarpNeo.exe`.
3. Check startup and gameplay with user-supplied files. Test a cold shader cache and a warm restart. Exercise audio, input, saves and a sustained streaming session. Record GPU, driver, runtime, commit and frame times.
4. Review the matching source, licence notices and distribution requirements. Document the required base runtime and observed issues. Publish only after a separate release decision.
