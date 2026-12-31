# OpenWSG `wpapi-plugin-template` — v1.0.0 Baseline Summary

Baseline verification summary for **`openwsg/wpapi-plugin-template` `v1.0.0`** (`GPL-3.0-or-later`, placeholder `TPL0` / `StarterGain.bundle`).

- **Zero Python build glue**: `0` `.py` files in the repository; all hygiene, build, packing, and admission checks run via `openwsg/wpapi-sdk` (`python3 -O -B -m wsg_sdk`).
- **Pure Linux DSP**: `src/process.c` (`SFTP`, `TPLM` mono / `TPLS` stereo) compiles strictly for Linux x86-64 (`XLMC` + `XLAV`, `DT_SYMBOLIC`, `libc.so.6`/`libm.so.6` only, `GLIBC <= 2.14`, zero `#ifdef _WIN32`).
- **Single-host cross-build**: Ubuntu 24.04 CI builds Linux ELF processors and cross-compiles `Win64/StarterGain.dll` + SDK `Win64/GenericMultiCoreProcessor.dll` stub without a Windows runner.
- **6-gate admission**: Passes offline baseline admission (`qualification_stage == "offline_ok"`, `verification_scope == "baseline_template"`) and fails closed when tested against a production registry that rejects `TPL0`.
