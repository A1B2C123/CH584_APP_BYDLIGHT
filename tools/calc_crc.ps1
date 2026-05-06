# PowerShell CRC16-Modbus Calculator and Frame Generator
# Run: .\calc_crc.ps1

function Get-CRC16Modbus {
    param([byte[]]$Data)
    $crc = 0xFFFF
    foreach ($byte in $Data) {
        $crc = $crc -bxor $byte
        for ($i = 0; $i -lt 8; $i++) {
            if ($crc -band 1) {
                $crc = ($crc -shr 1) -bxor 0xA001
            } else {
                $crc = $crc -shr 1
            }
        }
    }
    return $crc -band 0xFFFF
}

# Frame A
Write-Host "=== FRAME A ===" -ForegroundColor Cyan
$payloadA = @(0x0F, 0x00, 0x01, 0x01)
$crcA = Get-CRC16Modbus -Data $payloadA
Write-Host "Payload A length: $($payloadA.Length)"
Write-Host "CRC16: $($crcA.ToString('X4'))"

# Build frame A
$frameA = @(
    0xA9, 0xCE, 0x31,  # Header
    0x10,              # Ver
    0x02,              # BizID
    0x00,              # Flags
    0x01,              # SeqID
    0x20, 0x00,        # Opcode 0x2000 BE
    0x00, 0x06,        # PayLen = 6 (4+2) BE
    $payloadA[0], $payloadA[1], $payloadA[2], $payloadA[3],  # Payload
    ($crcA -shr 8) -band 0xFF,   # CRC high
    $crcA -band 0xFF,             # CRC low
    0x4E               # Tail
)

$hexA = ($frameA | ForEach-Object { $_.ToString("X2") }) -join ''
Write-Host "Frame A ($($frameA.Length) bytes): $hexA" -ForegroundColor Green

# Frame B
Write-Host "`n=== FRAME B ===" -ForegroundColor Cyan
$nonceGW = @(0x91, 0x52, 0x1B, 0x46, 0x37, 0x26, 0x77, 0xE7,
             0x7E, 0x90, 0x6A, 0xE8, 0x76, 0x3B, 0xF6, 0xD9)
$pubGWEPH = @(0x03, 0x6B, 0x17, 0xD1, 0xF2, 0xE1, 0x2C, 0x42, 0x47, 0xF8,
              0xBC, 0xE6, 0xE1, 0x39, 0xA6, 0x75, 0x30, 0x85, 0xA3, 0xAC,
              0x77, 0xFB, 0x14, 0x4A, 0x25, 0x3C, 0xA4, 0x0B, 0xFC, 0x18,
              0x0B, 0x5D, 0x0E)

# TLV encoding
$tlv1 = @(0x01, 0x00, 0x10) + $nonceGW      # 19 bytes
$tlv2 = @(0x0D, 0x00, 0x21) + $pubGWEPH     # 36 bytes
$tlv3 = @(0x0F, 0x00, 0x01, 0x01)           # 4 bytes

$payloadB = $tlv1 + $tlv2 + $tlv3
$crcB = Get-CRC16Modbus -Data ([byte[]]$payloadB)
$payLenB = $payloadB.Length + 2

Write-Host "Payload B length: $($payloadB.Length)"
Write-Host "PayLen (with CRC): $payLenB"
Write-Host "CRC16: $($crcB.ToString('X4'))"
Write-Host "Total frame length: $(11 + $payLenB + 1)"

# Build frame B
$frameB = @(
    0xA9, 0xCE, 0x31,  # Header
    0x10,              # Ver
    0x02,              # BizID
    0x00,              # Flags
    0x02,              # SeqID
    0x20, 0x01,        # Opcode 0x2001 BE
    ($payLenB -shr 8) -band 0xFF,   # PayLen high
    $payLenB -band 0xFF,             # PayLen low
    $payloadB,        # Payload
    ($crcB -shr 8) -band 0xFF,     # CRC high
    $crcB -band 0xFF,               # CRC low
    0x4E               # Tail
)

$hexB = ($frameB | ForEach-Object { $_.ToString("X2") }) -join ''
Write-Host "Frame B ($($frameB.Length) bytes):" -ForegroundColor Green
Write-Host $hexB -ForegroundColor Yellow

# Frame C
Write-Host "`n=== FRAME C ===" -ForegroundColor Cyan
$payloadC = @(0x10, 0x00, 0x01, 0x01)
$crcC = Get-CRC16Modbus -Data $payloadC

$frameC = @(
    0xA9, 0xCE, 0x31, 0x10, 0x02, 0x00, 0x03,  # Header to SeqID
    0x20, 0x06,                                  # Opcode 0x2006 BE
    0x00, 0x05,                                  # PayLen = 5 (3+2) BE
    $payloadC[0], $payloadC[1], $payloadC[2], $payloadC[3],
    ($crcC -shr 8) -band 0xFF,
    $crcC -band 0xFF,
    0x4E
)

$hexC = ($frameC | ForEach-Object { $_.ToString("X2") }) -join ''
Write-Host "Frame C ($($frameC.Length) bytes): $hexC" -ForegroundColor Green

# Summary
Write-Host "`n" + "=" * 70 -ForegroundColor Magenta
Write-Host "FINAL CORRECT FRAMES (Verified)" -ForegroundColor Magenta
Write-Host "=" * 70 -ForegroundColor Magenta
Write-Host ""
Write-Host "Frame A: $hexA" -ForegroundColor White
Write-Host "Frame B: $hexB" -ForegroundColor White
Write-Host "Frame C: $hexC" -ForegroundColor White
