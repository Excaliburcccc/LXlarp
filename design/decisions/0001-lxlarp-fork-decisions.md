# ADR 0001: LXlarp++ fork baseline, branding, and merge policy

Date: 2026-12-11
Status: Accepted

## Context

LXlarp++ (`leixner/LXlarp`) is an unofficial community fork of LarpCity Neo (`larpcity/larpcity-neo`) started from Test 6 (`neo-t6`, `40744ef`). The fork exists to review, test, and merge community pull requests while continuing to follow upstream LarpCity Neo snapshots.

## Decisions

1. **Runtime selection follows the upstream snapshot.**
   [ARCHITECTURE.md](../ARCHITECTURE.md) describes the target. [HYBRID.md](../HYBRID.md) tracks the active configurations. Since Test 7, NVIDIA builds select C++ rendering by default, including when the Rust bridge is linked. AMD uses the Rust backend.

2. **Distinct user-facing identity.**
   All user-visible branding (window title, `--version`, `play.log` header, launcher UI/manifest/user agent, settings menu notes, issue and release URLs) identifies the build as `LXlarp++` so logs and bug reports are never confused with official LarpCity or LarpCity Neo builds.

3. **Independent fork versions.**
   [VERSION](../../VERSION) defines the numeric components of `lxlarp-X.Y.Z`. The launcher compares releases within one family and prefers fork tags. [Release checks](../RELEASE.md) cover optimized native and Rust-linked builds on main.

4. **CI gates and known failures.**
   Every PR must pass `.github/workflows/ci.yml` (`-DLARP_RUST_GPU=OFF`, Debug, `larp_unit` + `refdiff`). Pre-existing upstream failures are tracked in `.github/ci/known-failures.txt` and must be fixed rather than expanded. Compiler caching (`sccache` with MSVC `/Z7`) is preferred in CI to keep PR turnaround fast across large PR waves.

5. **Review and upstream port policy.**
   All PRs follow `CONTRIBUTING.md`: green CI, another maintainer's or outside review (for ported upstream PRs, an existing upstream review with nits addressed and linked in the PR description satisfies this while there is a single maintainer), and upstream snapshot merges come in as dedicated PRs.
