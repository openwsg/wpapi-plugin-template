# AGENTS.md — `openwsg/wpapi-plugin-template` (`v1.0.0`)

- Keep `0` `.py` and `.sh` files in this plugin repository; all build, pack, hygiene, and admission commands live in `openwsg/wpapi-sdk` (`python3 -O -B -m wsg_sdk`).
- Keep `src/` 100% pure Linux x86-64 C/C++ (no `#ifdef _WIN32`, `#ifdef _WIN64`, or `WSG_WINDOWS_V17`).
- Keep `layout.h` and `plugin_spec.h` portable C11/C++17 so Linux DSP and MinGW Win64 control shell share the exact `Coefs` layout.
- Keep `sdk_lock.json` pinned to an exact 40-char lowercase hex `sdk_commit` of `openwsg/wpapi-sdk`, and use strict LF (`\n`) endings on all text files.
- `TPL0` / `TPLM` / `TPLS` and `00000000-0000-4000-8000-54504c300000` are offline template placeholders; replace them before submitting a derived plugin to `openwsg/wpapi-marketplace`.
