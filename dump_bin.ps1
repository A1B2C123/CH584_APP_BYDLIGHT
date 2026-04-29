$ErrorActionPreference = "Stop"
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$binPath = "D:\AAA_DY\my_project\BYD_LED\AAA_project_OK\4.14\4_27\CH584_4_27_updata\1\p2.bin"
$b = [System.IO.File]::ReadAllBytes($binPath)
Write-Host "p1.bin size = $($b.Length) bytes"

# WRITE#1: addr=0x00022000 len=276
# p2.bin: first 0x4000 bytes = zeros (IAP hole), real APP data starts at 0x4000
# Flash[0x22000] should map to p2.bin[0x4000]
$w1_bin_off = 0x4000  # p2.bin offset where APP data starts -> maps to Flash 0x22000

# WRITE#1 data from log (276 bytes) - exact hex dump from log line 228-243
$log_w1 = @(
    # +0000
    0x6F,0x00,0xD0,0x1E,0xE4,0x62,0x00,0x20,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    # +0010
    0xA0,0x50,0x00,0x20,0x9A,0x54,0x00,0x20,0xA9,0xBD,0xF9,0xF3,0x08,0x52,0x00,0x20,
    # +0020
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x08,0x52,0x00,0x20,0xA0,0x50,0x00,0x20,
    # +0030
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xA0,0x50,0x00,0x20,0x00,0x00,0x00,0x00,
    # +0040
    0xA0,0x50,0x00,0x20,0x00,0x00,0x00,0x00,0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,
    # +0050
    0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,0x4C,0x55,0x00,0x20,
    # +0060
    0xA0,0x50,0x00,0x20,0x00,0x00,0x00,0x00,0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,
    # +0070
    0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,0xEA,0x55,0x00,0x20,0xA0,0x50,0x00,0x20,
    # +0080
    0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,
    # +0090
    0xA0,0x50,0x00,0x20,0xBA,0x14,0x01,0x00,0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,
    # +00A0
    0xA0,0x50,0x00,0x20,0xA0,0x50,0x00,0x20,0x01,0xA0,0xB7,0x17,0x00,0x40,0x98,0x4B,
    # +00B0
    0x41,0x11,0x13,0x67,0x07,0x01,0x98,0xCB,0x98,0x2B,0x13,0x77,0xE7,0x0F,0x98,0xAB,
    # +00C0
    0x13,0x07,0x80,0x08,0x73,0x37,0x07,0x80,0x13,0x77,0x87,0x08,0x3A,0xC6,0x0F,0x10,
    # +00D0
    0x00,0x00,0x13,0x07,0x70,0x05,0x23,0x80,0xE7,0x04,0x13,0x07,0x80,0xFA,0x23,0x80,
    # +00E0
    0xE7,0x04,0x0F,0x10,0x00,0x00,0xB8,0x47,0xB7,0x06,0x00,0x06,0x95,0x06,0x55,0x8F,
    # +00F0
    0xB8,0xC7,0x03,0xC7,0xB7,0x04,0x13,0x77,0xF7,0x0D,0xA3,0x85,0xE7,0x04,0xB8,0x27
)

Write-Host "log_w1 count = $($log_w1.Count)"
Write-Host ""
Write-Host "=== WRITE#1 vs p1.bin[0..275] ==="
Write-Host ""

$diff_count = 0
$first_diff = -1

for ($i = 0; $i -lt $log_w1.Count; $i++) {
    if ($w1_bin_off + $i -ge $b.Length) {
        Write-Host "  +{0:X3}: bin=EOF log=0x{1:X2}" -f $i, $log_w1[$i]
        continue
    }
    $binVal = $b[$w1_bin_off + $i]
    $logVal = $log_w1[$i]
    if ($binVal -ne $logVal) {
        if ($first_diff -eq -1) { $first_diff = $i }
        $diff_count++
        if ($diff_count -le 60) {
            Write-Host ("  +{0:X3} (abs 0x{1:X4}): bin=0x{2:X2} log=0x{3:X2} !" -f ($i), ($w1_bin_off+$i), $binVal, $logVal)
        }
    }
}

if ($diff_count -eq 0) {
    Write-Host "  PERFECT MATCH! All 276 bytes identical"
} else {
    Write-Host ""
    Write-Host "Total diffs: $diff_count / $($log_w1.Count)"
    Write-Host "First diff at offset +$([Convert]::ToString($first_diff, 16).ToUpper())"

    # Show context around first diff
    $ctx_start = [Math]::Max(0, $first_diff - 16)
    $ctx_end = [Math]::Min($log_w1.Count - 1, $first_diff + 32)
    Write-Host ""
    Write-Host "--- Context around first diff (+/-16 bytes) ---"
    for ($i = $ctx_start; $i -le $ctx_end; $i++) {
        $mark = " "
        if ($i -eq $first_diff) { $mark = ">>>" }
        $bv = "?"
        $lv = $log_w1[$i].ToString("X2")
        if ($w1_bin_off + $i -lt $b.Length) {
            $bv = $b[$w1_bin_off + $i].ToString("X2")
            if ($b[$w1_bin_off + $i] -eq $log_w1[$i]) { $mark = "=" } else { $mark = "!" }
        }
        Write-Host ("  {0} +{1:X3}: bin={2}  log={3}  {4}" -f $mark, $i, $bv, $lv, $mark)
    }

    # Also check: what if we compare at a DIFFERENT p1.bin offset?
    Write-Host ""
    Write-Host "=== Searching for best alignment in p1.bin ==="
    $best_off = -1
    $best_match = 9999
    for ($try_off = 0; $try_off -lt 512; $try_off++) {
        $m = 0
        for ($j = 0; $j -lt $log_w1.Count; $j++) {
            if ($try_off + $j -ge $b.Length) { break }
            if ($b[$try_off + $j] -eq $log_w1[$j]) { $m++ }
        }
        if ($m -gt $best_match -or ($m -eq $best_match -and $try_off -eq 0)) {
            if ($try_off -ne 0 -or $m -gt $best_match) {
                $best_off = $try_off
                $best_match = $m
            }
        }
    }
    Write-Host "Best match: offset 0x$([Convert]::ToString($best_off, 16).ToUpper()) with $best_match/$($log_w1.Count) bytes matching"

    # Show what's at that best offset
    Write-Host ""
    Write-Host "=== At best offset 0x$([Convert]::ToString($best_off, 16).ToUpper()) ==="
    for ($i = 0; $i -lt [Math]::Min(64, $log_w1.Count); $i++) {
        $mark = " "
        $bv = "?"
        $lv = $log_w1[$i].ToString("X2")
        if ($best_off + $i -lt $b.Length) {
            $bv = $b[$best_off + $i].ToString("X2")
            if ($b[$best_off + $i] -eq $log_w1[$i]) { $mark = "=" } else { $mark = "!" }
        }
        Write-Host ("  +{0:X3}: bin={1}  log={2}  {3}" -f $i, $bv, $lv, $mark)
    }
}

# Also show p1.bin first 32 bytes for reference
Write-Host ""
Write-Host "=== p1.bin header (first 32 bytes) ==="
for ($i = 0; $i -lt 32; $i++) {
    Write-Host ("  [{0:X3}] = 0x{1:X2}" -f $i, $b[$i])
}
