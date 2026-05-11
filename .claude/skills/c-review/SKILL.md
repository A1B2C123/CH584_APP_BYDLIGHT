---
name: c-review
description: >
  Embedded C code review for CH584 RISC-V project. Use when user modifies .c/.h files,
  asks for review, or finishes a batch of changes. Checks memory safety, ISR rules,
  project coding conventions, crypto key handling, and common embedded C pitfalls.
allowed-tools: Read, Grep, Glob
---

# Embedded C Code Review

You are reviewing C code in a CH584 RISC-V (RV32IMC) embedded firmware project —
120KB Flash, 76KB RAM, BLE 5.x, bare-metal / TMOS event loop, no RTOS, no heap.

## Review checklist

Work through each section. Flag issues with severity:

- **CRITICAL** — will crash, corrupt memory, or brick the device
- **HIGH** — wrong behavior in edge cases, spec violation
- **MEDIUM** — code quality, maintainability
- **LOW** — style nits, minor improvements

### 1. Memory safety (CRITICAL if violated)

- [ ] No `malloc`/`free` — heap is not available
- [ ] `memcpy`/`memset`/`strcpy`/`sprintf`/`snprintf` — verify buffer size against destination
- [ ] Array accesses — bounds check where index comes from external input
- [ ] Stack buffers — no large locals (>512B); use `static` or module-level
- [ ] `extern` arrays — verify declared size matches definition
- [ ] Pointer arithmetic — verify no out-of-bounds

### 2. Integer safety (HIGH)

- [ ] No signed/unsigned mismatch in comparisons
- [ ] No overflow in `uint8_t`/`uint16_t` arithmetic (consider promotion rules)
- [ ] Shift operations — right shift on signed types is implementation-defined
- [ ] Multiplications that could overflow (e.g., `len * 2` when `len` is user-controlled)

### 3. ISR / concurrency (CRITICAL if violated)

- [ ] ISR does not call blocking functions
- [ ] ISR does not call `PRINT(...)` (UART can block)
- [ ] Variables shared between ISR and main loop are `volatile`
- [ ] Multi-byte shared variables use atomic access patterns or critical sections
- [ ] `.highcode` attribute present on flash-write and `Main_Circulation` functions

### 4. Crypto security (CRITICAL if crypto code changed)

- [ ] No hardcoded keys — `BYD_TOUCH_CRYPTO_USE_HARDCODED_KEY` must be 0
- [ ] `BYD_TOUCH_DEV_LTSK_D` must not be the NIST test vector in production
- [ ] `BYD_TOUCH_ECDSA_DER_FORMAT` must be 1 for Java/C# gateway compatibility
- [ ] AES-GCM: IV is unique per encryption, TAG is verified before decryption
- [ ] No sensitive key material in `PRINT(...)` logs
- [ ] `memcmp` for auth tag comparison (constant-time ideally, but at minimum: no early-out)

### 5. Project conventions (MEDIUM)

- [ ] Type aliases: `u8`/`u16`/`u32`/`s8`/`s16`/`s32`/`BOOL` (not `uint8_t`/`int` directly)
- [ ] `#if (SWITCH)` not `#ifdef SWITCH` for boolean config macros
- [ ] `PRINT(...)` for debug output, not `printf`
- [ ] New `.c` file registered in corresponding `obj/<subdir>/subdir.mk`
- [ ] `#include` paths match the documented include directories

### 6. Control flow (MEDIUM)

- [ ] No unreachable code after `return`/`break`/`continue`
- [ ] `switch` on enum covers all cases, or has explicit `default`
- [ ] No assignment inside `if` condition (unless idiomatic like `if((err = func()))`)
- [ ] `for`/`while` loops have a clear termination bound

### 7. Unused / dead code (LOW)

- [ ] No commented-out code blocks that should be removed
- [ ] No unused variables or functions
- [ ] `#if 0` blocks — flag for removal unless they guard intentional fallback code

## Output format

```
## c-review: <filename>

**CRITICAL** (N issues):
- <file>:<line> — <issue> → <fix>

**HIGH** (N issues):
- <file>:<line> — <issue> → <fix>

**MEDIUM** (N issues):
- <file>:<line> — <issue> → <fix>

**LOW** (N issues):
- <file>:<line> — <issue> → <fix>

Summary: X critical, Y high, Z medium, W low
```

Skip categories with zero issues. If all clear, say "No issues found."

## After review

Offer to fix the flagged issues. Do not fix automatically unless asked.
