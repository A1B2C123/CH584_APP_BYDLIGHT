# 严格验证Frame B - PowerShell版本
# 输出: 确认无误的hex字符串 + 写入文件

function Get-CRC16Modbus {
    param([byte[]]$Data)
    $crc = 0xFFFF
    foreach ($b in $Data) {
        $crc = $crc -bxor $b
        for ($i = 0; $i -lt 8; $i++) {
            if ($crc -band 1) { $crc = ($crc -shr 1) -bxor 0xA001 }
            else { $crc = $crc -shr 1 }
        }
    }
    return $crc -band 0xFFFF
}

function Format-Hex($b) { '{0:X2}' -f $b }

Write-Host "=" * 70 -ForegroundColor Cyan
Write-Host "STRICT FRAME B VERIFICATION" -ForegroundColor Yellow
Write-Host "=" * 70 -ForegroundColor Cyan

# === Payload 构建 ===
$payload = [byte[]]@()

# TLV1: Nonce_GW
$payload += [byte[]]@(0x01, 0x00, 0x10)
$payload += [byte[]]@(0x91,0x52,0x1B,0x46,0x37,0x26,0x77,0xE7,0x7E,0x90,0x6A,0xE8,0x76,0x3B,0xF6,0xD9)
Write-Host "TLV1 Nonce_GW: $($payload.Length) bytes"

# TLV2: PUB_GW_EPH
$payload += [byte[]]@(0x0D, 0x00, 0x21)
$payload += [byte[]]@(0x03,0x6B,0x17,0xD1,0xF2,0xE1,0x2C,0x42,0x47,0xF8,
    0xBC,0xE6,0xE1,0x39,0xA6,0x75,0x30,0x85,0xA3,0xAC,
    0x77,0xFB,0x14,0x4A,0x25,0x3C,0xA4,0x0B,0xFC,0x18,
    0x0B,0x5D,0x0E)
Write-Host "TLV2 PUB_GW_EPH: 33 bytes (total payload: $($payload.Length))"

# TLV3: Suites
$payload += [byte[]]@(0x0F, 0x00, 0x01, 0x01)
Write-Host "TLV3 Suites: 4 bytes (total payload: $($payload.Length))"

# CRC计算
$crc = Get-CRC16Modbus -Data $payload
Write-Host "`nCRC16 over payload: $($crc.ToString('X4'))"

# PayLen
$payLen = $payload.Length + 2
Write-Host "PayLen value: $payLen (0x$($payLen.ToString('X4')))"

# 组装帧
$frame = [byte[]]@()
$frame += [byte[]]@(0xA9, 0xCE, 0x31) # Header
$frame += [byte[]]@(0x10)              # Ver
$frame += [byte[]]@(0x02)              # BizID
$frame += [byte[]]@(0x00)              # Flags
$frame += [byte[]]@(0x02)              # SeqID
$frame += [byte[]]@(0x20, 0x01)        # Opcode BE
$frame += [byte[]]( ($payLen -shr 8) -band 0xFF, $payLen -band 0xFF ) # PayLen BE
$frame += $payload                      # Payload
$crcHi = ($crc -shr 8) -band 0xFF
$crcLo = $crc -band 0xFF
$frame += [byte[]]@($crcHi, $crcLo)    # CRC BE
$frame += [byte[]]@(0x4E)              # Tail

Write-Host "`nTotal frame: $($frame.Length) bytes"
$expected = 11 + $payLen + 1
Write-Host "Expected: $expected"
if ($frame.Length -eq $expected) { Write-Host "MATCH: YES" -ForegroundColor Green }
else { Write-Host "MISMATCH! Diff=$($frame.Length - $expected)" -ForegroundColor Red }

# Hex输出
$hex = ($frame | ForEach-Object { Format-Hex $_ }) -join ''
Write-Host "`n" + "=" * 70 -ForegroundColor Cyan
Write-Host "FINAL HEX ($($hex.Length) chars):" -ForegroundColor Green
Write-Host "=" * 70 -ForegroundColor Cyan
Write-Host $hex -ForegroundColor Yellow

# 逐行dump
Write-Host "`nBYTE DUMP:"
for ($i = 0; $i -lt $frame.Length; $i += 16) {
    $end = [Math]::Min($i + 16, $frame.Length)
    $line = ($frame[$i..($end-1)] | ForEach-Object { Format-Hex $_ }) -join ' '
    Write-Host ("[{0:D3}-{1:D3}] {2}" -f $i, ($end-1), $line)
}

$hex | Out-File -FilePath "$PSScriptRoot\frame_b_final.txt" -Encoding ascii
Write-Host "`nWritten to: tools\frame_b_final.txt" -ForegroundColor Green
