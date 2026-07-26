# Repository Guidelines

## Project Structure & Module Organization

This repository is a WCH CH584/CH585 embedded firmware project for BYD ambient light hardware. Core application code lives in `APP/`, including OTA, SN storage, DUT mode, crypto, and BLE peripheral logic. BLE GATT services are under `Profile/` and `Profile/include/`. Hardware abstraction and touch/RGB/temperature logic are under `HAL/` and `HAL/Touch_Key/`. Linker scripts are in `Ld/`; vendor libraries and drivers are in `LIB/`, `StdPeriphDriver/`, `RVMSIS/`, and `Startup/`. Product manuals, schematics, and extracted references belong in `Hardware/` or `docs/`. Build outputs are generated in `obj/` and `_build_check/`; avoid committing temporary logs or generated binaries unless they are deliberate release evidence.

## Build, Test, and Development Commands

- `cd CH584_APP_BYDLIGHT_V00_SRC/obj && make clean && make all`: vendor make build, including post-build OTA image generation.
- `powershell -ExecutionPolicy Bypass -File .\tools\utils\build_check.ps1 -Action link`: fast compile/link validation used during code review.
- `python tools/patch_crc32.py APP_A.bin.tmp --link-base 0x4000`: patch image CRC/link-base metadata when reproducing OTA packaging manually.
- `python tools/make_ota_image.py APP_A.bin.tmp APP_A.bin --prefix-size 0x4000`: create OTA payload with the expected prefix layout.

## Coding Style & Naming Conventions

Use C99 style with 4-space indentation and braces on their own control blocks as existing files do. Prefer `uint8_t`, `uint16_t`, and explicit-width types. Macros use uppercase names, usually prefixed by `BYD_`, `OTA_`, or module names. Keep module-owned settings in that module's header where practical; keep only cross-cutting board/config switches in `HAL/include/CONFIG.h`.

## Testing Guidelines

There is no single unit-test framework. Use targeted Python tools in `tools/test_tools/` for BLE, crypto, OTA, touch FSM, and simulator checks. Hardware-sensitive changes must include serial/BLE logs and state what board, image bank, firmware version, and macro settings were used. OTA changes require A/B package validation, CRC/link-base checks, and rollback evidence where applicable.

## Commit & Pull Request Guidelines

History uses both Chinese summaries and conventional prefixes such as `feat:`, `docs:`, and `chore:`. Keep commits focused, for example `feat: add SN lock query flow` or `docs: update OTA acceptance checklist`. PRs should describe behavior changes, list touched modules, include build/test evidence, and call out production-impacting macros.

## Security & Release Configuration

Before release, verify debug/test paths are disabled: `BYD_TEST_ENABLE`, rollback test hooks, GCM test trigger, verbose OTA logs, temperature ADC notify/logs, and any crypto key material printing. Do not expose secrets, session keys, SN provisioning data, or generated customer binaries in routine commits.
