param(
  [ValidateSet("compile", "link")]
  [string]$Action = "compile"
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$outDir = Join-Path $root "_build_check"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$gcc = "D:\APP\AAA_WORK\MounRiver_Studio2\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC12\bin\riscv-wch-elf-gcc.exe"
if (-not (Test-Path $gcc)) { throw "gcc not found: $gcc" }

$incs = @(
  "$root\Startup",
  "$root\APP\include",
  "$root\Profile\include",
  "$root\StdPeriphDriver\inc",
  "$root\HAL\include",
  "$root\Ld",
  "$root\LIB",
  "$root\RVMSIS",
  "$root\Enc",
  "$root\ThirdParty\mbedtls\mbedtls-3.6.6\include",
  "$root\ThirdParty\mbedtls\port"
) | ForEach-Object { "-I$_" }

$cflags = @(
  "-march=rv32imac_zba_zbb_zbc_zbs_xw",
  "-mabi=ilp32",
  "-mcmodel=medany",
  "-msmall-data-limit=8",
  "-mno-save-restore",
  "-Os",
  "-fmessage-length=0",
  "-fsigned-char",
  "-ffunction-sections",
  "-fdata-sections",
  "-fno-common",
  "-g",
  "-DDEBUG=0",
  "-DBLE_BUFF_MAX_LEN=251",
  "-DCH58xBLE_ROM=1",
  "-DLIB_FLASH_BASE_ADDRESSS=0x00054000",
  "-std=gnu99"
) + $incs

function Get-CFiles([string]$dir) {
  if (-not (Test-Path $dir)) { return @() }
  Get-ChildItem -Path $dir -Recurse -Filter *.c -File | Select-Object -ExpandProperty FullName
}

$sources = @()
$sources += Get-CFiles (Join-Path $root "APP")
$sources += Get-CFiles (Join-Path $root "Profile")
$sources += Get-CFiles (Join-Path $root "HAL")
$sources += Get-CFiles (Join-Path $root "StdPeriphDriver")
$sources += Get-CFiles (Join-Path $root "RVMSIS")
$sources += Get-CFiles (Join-Path $root "Enc")
function Get-MbedTlsSources([string]$mbedRoot) {
  if (-not (Test-Path $mbedRoot)) { return @() }
  $lib = Join-Path $mbedRoot "library"
  if (-not (Test-Path $lib)) { return @() }
  $need = @(
    "constant_time.c",
    "aes.c",
    "bignum_core.c",
    "bignum.c",
    "ecp.c",
    "ecp_curves.c",
    "ecdsa.c",
    "ecdh.c",
    "sha256.c",
    "md.c",
    "hkdf.c",
    "asn1parse.c",
    "asn1write.c",
    "ctr_drbg.c",
    "entropy.c",
    "entropy_poll.c",
    "platform_util.c"
  )
  $out = @()
  foreach($f in $need){
    $p = Join-Path $lib $f
    if(Test-Path $p){ $out += $p } else { throw "Missing mbedTLS source: $p" }
  }
  return $out
}

$mbed = Join-Path $root "ThirdParty\\mbedtls\\mbedtls-3.6.6"
$sources += Get-MbedTlsSources $mbed

function Get-SFiles([string]$dir) {
  if (-not (Test-Path $dir)) { return @() }
  Get-ChildItem -Path $dir -Recurse -Filter *.S -File | Select-Object -ExpandProperty FullName
}

$asmSources = @()
$asmSources += Get-SFiles (Join-Path $root "Startup")

if ($sources.Count -eq 0) { throw "No sources found." }

Write-Host ("C Sources: {0}, ASM Sources: {1}" -f $sources.Count, $asmSources.Count)

if ($Action -eq "compile") {
  Remove-Item -Force -ErrorAction SilentlyContinue (Join-Path $outDir "*.o")

  $fail = 0
  foreach ($src in $sources) {
    $rel = $src.Substring($root.Length).TrimStart('\')
    $obj = Join-Path $outDir (($rel -replace '[\\/:\s]', '_') + ".o")
    $args = @($cflags + "-c" + $src + "-o" + $obj)
    & $gcc @args
    if ($LASTEXITCODE -ne 0) {
      Write-Host "FAIL: $rel"
      $fail++
    }
  }
  foreach ($src in $asmSources) {
    $rel = $src.Substring($root.Length).TrimStart('\')
    $obj = Join-Path $outDir (($rel -replace '[\\/:\s]', '_') + ".o")
    $args = @($cflags + "-c" + $src + "-o" + $obj)
    & $gcc @args
    if ($LASTEXITCODE -ne 0) {
      Write-Host "FAIL: $rel"
      $fail++
    }
  }
  if ($fail -ne 0) { throw "Compile failed: $fail files." }
  Write-Host "Compile OK."
  exit 0
}

if ($Action -eq "link") {
  $objs = Get-ChildItem -Path $outDir -Filter *.o -File | Select-Object -ExpandProperty FullName
  if ($objs.Count -eq 0) { throw "No objects in $outDir. Run -Action compile first." }

  $ldscript = Join-Path $root "Ld\Link.ld"
  if (-not (Test-Path $ldscript)) { throw "Missing linker script: $ldscript" }

  $elf = Join-Path $outDir "BackupUpgrade_OTA.elf"
  $libs = @(
    "$root\StdPeriphDriver\libISP585.a"
  ) | Where-Object { Test-Path $_ }

  if ($libs.Count -lt 1) { throw "No expected libs found (ISP585)." }

  $ldflags = @(
    "-T$ldscript",
    "-nostartfiles",
    "-Wl,--gc-sections",
    "--specs=nano.specs",
    "--specs=nosys.specs",
    "-Wl,--print-memory-usage"
  )

  & $gcc @($cflags + $objs + $libs + $ldflags + "-o" + $elf)
  if ($LASTEXITCODE -ne 0) { throw "Link failed." }
  Write-Host "Link OK: $elf"
  exit 0
}

