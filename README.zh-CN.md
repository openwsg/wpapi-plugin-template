# OpenWSG 插件模板（`v1.0.0`）

[English](README.md) | 简体中文

OpenWSG 插件模板（`StarterGain.bundle`）是基于 **`openwsg/wpapi-sdk`**（`v1.0.0`）开发 Waves SoundGrid V17+ 音频插件的最小标准起点仓库，可直接点 `Use this template` 或 Fork 使用。

它完整展示了一个规范 OpenWSG 插件仓库的工程结构：声明式 `plugin.yaml`、Waves V17 `Contents/` 资源树、跨端共享的参数/系数契约（`plugin_spec.h` + `layout.h`）、纯 C11 Linux 实时 DSP 实现（`src/process.c`）以及开箱即用的 GitHub Actions 流水线——插件仓库内无需维护任何构建脚本。

> **当前状态：** 早期版本（`v1.0.0`），仍在持续开发中，模板与 SDK 接口尚未稳定，暂不建议直接用于关键现场演出。欢迎提交 PR、反馈问题，也欢迎在更多型号 SoundGrid 服务器与 LV1 / SuperRack 版本上协助实测。
>
> **范围声明：** 本仓库仅包含开源插件工程模板，**不包含**任何绕过、破解或规避 Waves / eMotion LV1 授权验证、激活或 DRM 的代码或工具。在 Waves 官方宿主中加载插件需要用户自行持有合法的官方授权。

`StarterGain` 在 Waves eMotion LV1 中的实际运行界面：

![StarterGain 在 Waves eMotion LV1 中运行](docs/lv1_startergain.png)

## 架构设计

```text
插件仓库（0 个 .py / .sh 构建脚本）
  ├── plugin.yaml + sdk_lock.json        声明 Bundle、算力契约及锁定的 SDK 提交号
  ├── Contents/                          Waves V17 XML 描述资源（Info/Alg/Param/GUI/Process/Presets）
  ├── plugin_spec.h + layout.h           Linux DSP 与 Win64 控制壳共用的 Coefs/States 布局与 project_encode()
  └── src/process.c                      纯 Linux x86-64 实时音频算子入口（SFTP）
                │
                │  python3 -O -B -m wsg_sdk build / admit
                ▼
Linux 单主机交叉构建（openwsg/wpapi-sdk）
  ├── Linux64/XLMC + XLAV                原生 GCC 编译的 ELF64 音频算子（DT_SYMBOLIC，GLIBC <= 2.14）
  ├── Win64/StarterGain.dll              MinGW 交叉编译的 LV1 界面与控制壳（.incbin 内嵌 ELF）
  ├── Win64/GenericMultiCoreProcessor.dll  SDK 共享 15 行 Win64 路由哑桩（Windows 端零音频运算）
  └── StarterGain-release.zip            去源码、确定性发行包 + provenance.json
```

- **共享 `Coefs` 契约**：`layout.h` 同时被 Linux DSP（原生 GCC）和 Win64 控制壳（MinGW-w64）包含，从编译期保证 `project_encode()` 与 `SFTP()` 在参数顺序、采样率和结构体布局上完全一致。
- **插件仓零构建胶水**：仓库卫生检查、交叉编译、夹具生成、打包与 6 门禁准入全部统一由 `sdk_lock.json` 锁定的 `openwsg/wpapi-sdk` 执行。
- **占位身份防误发**：模板自带的 `TPL0` / `TPLM` / `TPLS` 与 `00000000-0000-4000-8000-54504c300000` 可通过离线基线验收（`qualification_stage == "offline_ok"`），但在对接正式插件市场注册表时会被自动拒绝，防止未改名的模板误发布。

## `StarterGain` 内置功能

- **单声道/立体声实时增益算子（`src/process.c`）**：实现 `TPLM`（1 进 1 出）与 `TPLS`（2 进 2 出），覆盖 `-60..+12 dB`，采用实例级共享 5 ms 线性平滑斜坡（`rate / 200` 帧）消除拉推子咔嗒声。
- **多采样率与多缓冲区格式支持**：支持 44.1 / 48 / 88.2 / 96 kHz、单次回调 1–65,536 帧，完整覆盖 SoundGrid `fmt=1`（连续 float32）、`fmt=3`（带步长 PCM16）与 `fmt=4`（带步长 float32）。
- **硬实时安全保护**：回调内零堆分配、零锁、零 I/O，接入作用域级 MXCSR FTZ/DAZ 保护（`wsg_rt_guard.h`）、NaN/Inf/非正规数清洗、Mute 优先于 Bypass，并在参数越界或非法采样率时执行 Fail-Silent 输出清零。
- **开箱即用的单主机 CI（`.github/workflows/ci.yml`）**：自动执行零密钥静态守卫（40 位 `sdk_lock.json`、零 `.py`/`.sh`、纯 LF、DSP 零 `#ifdef _WIN32`）、单主机编译打包、26 钩子 `LD_PRELOAD` + `EAGAIN` 实时回放验收以及 `TPL0` 市场拒收反例校验。

## 目录结构

- `plugin.yaml` — 构建、打包与算力拓扑声明（`direct` 模式、`src/process.c`、`XLMC` + `XLAV`）。
- `sdk_lock.json` — 锁定构建与 CI 使用的 40 位 `openwsg/wpapi-sdk` 提交号。
- `plugin_spec.h` / `layout.h` — 共用的 C11/C++17 参数范围、`Coefs`/`States` 布局及 `project_encode`。
- `src/process.c` — 纯 Linux x86-64 实时音频入口 `SFTP`。
- `Contents/` — Waves V17 描述资源（`Info.xml`、`manifest.yaml`、`AlgXML`、`GUIXML`、`ParamXML`、`Presets`、`ProcessXML`、`PNG_`）。
- `.github/workflows/ci.yml` — `ubuntu-24.04` 单主机 CI，公开后自动走 HTTPS 拉取锁定版本的 `openwsg/wpapi-sdk`。

## 快速开始

需要 Linux x86-64（或 WSL2），安装 `gcc`、`g++`、`mingw-w64`、`binutils`、Python 3.11+、`PyYAML`，并检出 `sdk_lock.json` 对应提交的 **`openwsg/wpapi-sdk`**：

```sh
export PYTHONPATH="/path/to/wpapi-sdk"

# 1. 仓库卫生与 SDK 版本锁校验
python3 -O -B -m wsg_sdk hygiene --repo . --tracked-only
python3 -O -B -m wsg_sdk locate --sdk "$PYTHONPATH" --lock sdk_lock.json

# 2. 单主机编译 Linux XLMC/XLAV + 交叉编译 Win64 控制壳 + 生成确定性发行包 + 负向篡改自检
python3 -O -B -m wsg_sdk build . --out build/release --profile release --pack-zip --verify-negatives

# 3. 独立 6 门禁离线基线验收（静态 ELF/PE 审计 + 26 钩子 LD_PRELOAD 实时回放）
python3 -O -B -m wsg_sdk admit build/release/StarterGain-release.zip \
  --provenance build/release/provenance.json \
  --out build/release/baseline_report.json
```

如需面向更高版本的已注册 `WavesLib` 构建，可在 `build` 命令中追加 `--waveslib X.Y.Z`（默认为 `17.1.42`）。

## 基于模板创建新插件

1. 在 `plugin.yaml`、`plugin_spec.h`、`src/process.c` 与 `Contents/` 中替换占位符 FourCC（`TPL0`、`TPLM`/`TPLS`）、DSP 符号（`SFTP`）、Bundle 名称并生成新的 UUIDv4 `LicenseGUID`。
2. 将 `plugin.yaml` 中的 `template_placeholder` 改为 `false` 并更新 `repository`。
3. 保持 `src/` 为纯 Linux C/C++ 代码（不引入 `#ifdef _WIN32`），不要在插件仓内添加 `.py`/`.sh` 构建胶水。
4. 在 `openwsg/wpapi-marketplace` 登记新插件身份后，传入 `--registry` 与 `--ledger` 跑通完整发布验收。

## 配套仓库

- **`openwsg/wpapi-sdk`**（`v1.0.0`，GPL-3.0-or-later）— 核心 SDK、头文件、单主机交叉构建与准入验收工具链。
- **`openwsg/wpapi-marketplace`**（`v1.0.0`，GPL-3.0-or-later）— 插件身份注册表、能力策略与不可变发布台账。
- **`openwsg/wsg-firmware`**（`v1.0.0`，GPL-3.0-or-later）— 可选外部 Linux 算力守护进程（`openwsg-acceld`），用于重型 DSP / AI 算力卸载。

## 参与贡献与硬件测试

欢迎提交 PR、反馈问题，或在不同型号 SoundGrid 硬件与 Waves V17+ 版本下补充实测结果。提交改动前请先运行 `wsg_sdk hygiene`、`build --pack-zip --verify-negatives` 与 `admit`。

## 许可证

采用 **GPL-3.0-or-later** 开源协议，完整条款见 [LICENSE](LICENSE)。

*Waves*、*SoundGrid*、*eMotion LV1* 与 *SuperRack* 为 Waves Audio Ltd. 的商标。本项目为独立开源项目，与 Waves Audio Ltd. 无关联或背书关系。
