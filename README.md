# OpenWSG Plugin Template (`v1.0.0`)

English | [简体中文](README.zh-CN.md)

OpenWSG Plugin Template (`StarterGain.bundle`) is the minimal, ready-to-fork starter repository for building Waves SoundGrid V17+ audio plugins with **`openwsg/wpapi-sdk`** (`v1.0.0`).

It shows the standard structure of an OpenWSG plugin repository: a declarative `plugin.yaml`, Waves V17 `Contents/` metadata, a shared parameter/coefficient contract (`plugin_spec.h` + `layout.h`), a pure C11 Linux real-time DSP implementation (`src/process.c`), and a pre-configured GitHub Actions workflow—with zero custom build scripts inside the plugin repo.

> **Status:** Early release (`v1.0.0`) under active development. The template and SDK are still evolving and are not yet production-stable. Contributions, issue reports, and testing across more SoundGrid servers and LV1/SuperRack versions are welcome.
>
> **Scope:** This repository contains only an example plugin template. It does **not** contain any Waves or eMotion LV1 licensing, activation, DRM, or authorization bypass code. Loading plugins in official Waves hosts requires valid licenses from Waves Audio Ltd.

`StarterGain` loaded in Waves eMotion LV1:

![StarterGain running in Waves eMotion LV1](docs/lv1_startergain.png)

## Architecture

```text
Plugin Repository (0 .py / .sh scripts)
  ├── plugin.yaml + sdk_lock.json        Declares bundle, compute contract, and pinned SDK commit
  ├── Contents/                          Waves V17 XML descriptors (Info, Alg, Param, GUI, Process, Presets)
  ├── plugin_spec.h + layout.h           Shared C11/C++17 Coefs/States layout and project_encode()
  └── src/process.c                      Pure Linux x86-64 real-time DSP entry (SFTP)
                │
                │  python3 -O -B -m wsg_sdk build / admit
                ▼
Single-Host Linux Build (openwsg/wpapi-sdk)
  ├── Linux64/XLMC + XLAV                Native GCC ELF64 audio processors (DT_SYMBOLIC, GLIBC <= 2.14)
  ├── Win64/StarterGain.dll              MinGW cross-compiled LV1 UI & Coefs control shell (.incbin ELF)
  ├── Win64/GenericMultiCoreProcessor.dll  SDK shared 15-line Win64 route stub (zero Windows DSP)
  └── StarterGain-release.zip            Deterministic, source-free archive + provenance.json
```

- **Shared `Coefs` contract**: `layout.h` compiles into both the Linux DSP binary (native GCC) and the Windows x64 control shell (MinGW-w64), guaranteeing that `project_encode()` and `SFTP()` agree on parameter order, sample rate, and byte layout.
- **Zero Python build glue**: All hygiene, cross-compilation, fixture generation, packaging, and 6-gate admission logic lives in `openwsg/wpapi-sdk` pinned by `sdk_lock.json`.
- **Placeholder identity protection**: `TPL0` / `TPLM` / `TPLS` and `00000000-0000-4000-8000-54504c300000` pass offline baseline admission (`qualification_stage == "offline_ok"`), while marketplace registries reject them so an unmodified template cannot be published accidentally.

## Features Included in `StarterGain`

- **Mono & stereo real-time gain DSP (`src/process.c`)**: implements `TPLM` (1-in/1-out) and `TPLS` (2-in/2-out) with a single shared 5 ms de-zippered linear amplitude ramp (`rate / 200` frames) across `-60..+12 dB`.
- **Multi-rate & multi-format buffer contract**: accepts 44.1, 48, 88.2, and 96 kHz, 1–65,536 frames per callback, and SoundGrid formats `fmt=1` (contiguous float32), `fmt=3` (strided PCM16), and `fmt=4` (strided float32).
- **Real-time safety by construction**: zero heap allocations, zero locks, zero I/O, scoped MXCSR FTZ/DAZ guard (`wsg_rt_guard.h`), NaN/Inf/subnormal sanitization, mute priority over bypass, and fail-silent output zeroing on invalid parameters or rejected sample rates.
- **Turnkey single-host CI (`.github/workflows/ci.yml`)**: runs zero-secret static checks (40-hex `sdk_lock.json`, zero `.py`/`.sh` files, LF endings, no `#ifdef _WIN32` in DSP), builds `StarterGain-release.zip`, runs 6-gate offline admission under 26 `LD_PRELOAD` hooks + `EAGAIN` replay, and verifies `TPL0` marketplace rejection.

## Repository Layout

- `plugin.yaml` — Build, bundle, and compute topology manifest (`direct` mode, `src/process.c`, `XLMC` + `XLAV`).
- `sdk_lock.json` — Pins the exact 40-hex `openwsg/wpapi-sdk` commit.
- `plugin_spec.h` / `layout.h` — Shared C11/C++17 parameter limits, `Coefs`/`States` structs, and `project_encode`.
- `src/process.c` — Pure Linux x86-64 DSP entry `SFTP`.
- `Contents/` — Waves V17 metadata (`Info.xml`, `manifest.yaml`, `AlgXML`, `GUIXML`, `ParamXML`, `Presets`, `ProcessXML`, `PNG_`).
- `.github/workflows/ci.yml` — Single-host `ubuntu-24.04` CI with automatic public HTTPS checkout of `openwsg/wpapi-sdk`.

## Quick Start

Requires Linux x86-64 (or WSL2) with `gcc`, `g++`, `mingw-w64`, `binutils`, Python 3.11+, `PyYAML`, and a checkout of **`openwsg/wpapi-sdk`** at the commit pinned in `sdk_lock.json`:

```sh
export PYTHONPATH="/path/to/wpapi-sdk"

# 1. Repository hygiene & SDK lock verification
python3 -O -B -m wsg_sdk hygiene --repo . --tracked-only
python3 -O -B -m wsg_sdk locate --sdk "$PYTHONPATH" --lock sdk_lock.json

# 2. Single-host build (Linux XLMC/XLAV + MinGW Win64 control shell + deterministic ZIP + tamper checks)
python3 -O -B -m wsg_sdk build . --out build/release --profile release --pack-zip --verify-negatives

# 3. Independent 6-gate offline baseline admission (ELF/PE static audit + 26-hook LD_PRELOAD RT replay)
python3 -O -B -m wsg_sdk admit build/release/StarterGain-release.zip \
  --provenance build/release/provenance.json \
  --out build/release/baseline_report.json
```

Use `--waveslib X.Y.Z` on `build` to target a newer registered `WavesLib` version (default is `17.1.42`).

## Adapting for a New Plugin

1. Replace the placeholder family FourCC (`TPL0`), component FourCCs (`TPLM`/`TPLS`), DSP symbol (`SFTP`), bundle name, and `LicenseGUID` (generate a new UUIDv4) in `plugin.yaml`, `plugin_spec.h`, `src/process.c`, and `Contents/`.
2. Set `template_placeholder: false` in `plugin.yaml` and update `repository`.
3. Keep `src/` pure Linux C/C++ (no `#ifdef _WIN32`) and keep the plugin repository free of `.py`/`.sh` build glue.
4. Register your plugin identity in `openwsg/wpapi-marketplace` and run full admission with `--registry` and `--ledger`.

## Companion Repositories

- **`openwsg/wpapi-sdk`** (`v1.0.0`, GPL-3.0-or-later) — Core SDK, headers, single-host cross-compiler, and admission verifier.
- **`openwsg/wpapi-marketplace`** (`v1.0.0`, GPL-3.0-or-later) — Plugin identity registry, capability policy, and immutable release ledger.
- **`openwsg/wsg-firmware`** (`v1.0.0`, GPL-3.0-or-later) — Optional external Linux compute daemon (`openwsg-acceld`) for heavy DSP / AI offload.

## Contributing & Hardware Testing

PRs, bug reports, and real-world test results across additional SoundGrid hardware and Waves V17+ versions are welcome. Run `wsg_sdk hygiene`, `build --pack-zip --verify-negatives`, and `admit` before submitting changes.

## License

Licensed under **GPL-3.0-or-later**; see [LICENSE](LICENSE).

*Waves*, *SoundGrid*, *eMotion LV1*, and *SuperRack* are trademarks of Waves Audio Ltd. This project is independent and not affiliated with or endorsed by Waves Audio Ltd.
