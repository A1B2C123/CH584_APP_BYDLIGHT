---
name: build-verify
description: >
  Build verification for CH584 RISC-V firmware. Use when user asks to build,
  compile, verify, or after batch of changes. Runs make, parses errors, fixes
  and rebuilds. Also use after c-review auto-fixes.
allowed-tools: Bash, Read, Grep, Glob, Edit
---

# Build Verification

You are building CH584 RISC-V firmware with `riscv-wch-elf-gcc` via MounRiver
Studio's generated Makefile.

## Step 1: Locate toolchain

The toolchain (`riscv-wch-elf-gcc`) is NOT in PATH by default. Try these in order:

```bash
# Option A: Check common MounRiver install paths
TOOLCHAIN=$(find /d/MounRiver* /c/MounRiver* -maxdepth 4 -name "riscv-wch-elf-gcc.exe" 2>/dev/null | head -1)
# Option B: Check WCH official IDE
TOOLCHAIN=$(find /d/ -maxdepth 5 -path "*/MRS*" -name "riscv-wch-elf-gcc.exe" 2>/dev/null | head -1)
TOOLCHAIN=$(find /c/ -maxdepth 5 -path "*/MRS*" -name "riscv-wch-elf-gcc.exe" 2>/dev/null | head -1)
# Option C: Check .cproject for the exact prefix used
# (the IDE uses "riscv-none-elf-" prefix, but makefile uses "riscv-wch-elf-")
```

If found, add its directory to PATH:
```bash
export PATH="$(dirname "$TOOLCHAIN"):$PATH"
```

If NOT found, report to user: "riscv-wch-elf-gcc not found. Build from MounRiver Studio,
then paste any errors here. Or tell me where the toolchain is installed."

## Step 2: Build

```bash
cd "<PROJECT_ROOT>/obj" && make -j$(nproc) all 2>&1
```

The project root is the directory containing `.cproject`.

## Step 3: Parse errors

Parse GCC error output. Each error has the format:
```
<file>:<line>:<col>: error: <message>
<file>:<line>:<col>: warning: <message>
```

Common error patterns and likely causes:

| Error pattern | Likely cause |
|---|---|
| `undefined reference to` | Missing function definition or library link |
| `implicit declaration` | Missing `#include` or function declared after use |
| `expected ';'` / `expected '}'` | Syntax error in recent edits |
| `incompatible pointer type` | Type mismatch, missing cast |
| `suggest parentheses around` | Operator precedence ambiguity |
| `unused variable` | `-Os` with unused locals — remove or `(void)var;` |
| `may be used uninitialized` | Variable not initialized before use |
| `warning: passing argument` | Wrong type passed to function |

## Step 4: Fix errors

1. Read the file at the reported line
2. Understand the root cause (don't just suppress the warning)
3. Apply the minimal fix
4. Rebuild

## Step 5: Loop

Repeat steps 2-4 until:
- Build succeeds (0 errors, 0 warnings)
- OR the same error persists 3 times (stop and ask user)
- OR errors are in precompiled/third-party code (flag to user, don't modify)

## Step 6: Report

```
## Build result

**Toolchain:** <path or "not found">
**Build:** SUCCESS / FAILED
**Errors:** 0
**Warnings:** 0 (or list them)
**Memory:** FLASH: XXXX/122880 bytes, RAM: XXXX/77824 bytes
```

The memory usage is printed by `--print-memory-usage` at the end of the linker step.

## If build succeeds

- Report memory usage
- If FLASH > 110K or RAM > 70K, warn about headroom
- Suggest running c-review on changed files
