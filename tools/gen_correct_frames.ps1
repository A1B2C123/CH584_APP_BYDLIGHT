# PowerShell script to generate correct BLE test frames
# Uses BIG-ENDIAN byte order as per protocol specification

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

function New-TouchFrame {
    param(
        [int]$Seq,
        [int]$Opcode,
        [byte]$Flags,
        [byte[]]$Payload
    )
    
    $payCrcLen = $Payload.Length + 2
    $frameLen = 11 + $payCrcLen + 1
    
    $frame = New-Object byte[] $frameLen
    
    # Header
    $frame[0] = 0xA9
    $frame[1] = 0xCE
    $frame[2] = 0x31
    
    # Version
    $frame[3] = 0x10
    
    # BizID
    $frame[4] = 0x02
    
    # Flags
    $frame[5] = $Flags
    
    # SeqID
    $frame[6] = $Seq -band 0xFF
    
    # Opcode BIG-ENDIAN
    $frame[7] = ($Opcode -shr 8) -band 0xFF  # High byte
    $frame[8] = $Opcode -band 0xFF           # Low byte
    
    # Payload Length BIG-ENDIAN
    $frame[9] = ($payCrcLen -shr 8) -band 0xFF  # High byte
    $frame[10] = $payCrcLen -band 0xFF          # Low byte
    
    # Copy payload
    if ($Payload.Length -gt 0) {
        [Array]::Copy($Payload, 0, $frame, 11, $Payload.Length)
    }
    
    # CRC16 BIG-ENDIAN
    $crc = Get-CRC16Modbus -Data $Payload
    $crcOffset = 11 + $Payload.Length
    $frame[$crcOffset] = ($crc -shr 8) -band 0xFF     # High byte
    $frame[$crcOffset + 1] = $crc -band 0xFF          # Low byte
    
    # Tail
    $frame[$frameLen - 1] = 0x4E
    
    return $frame
}

# ============================================================
# FRAME A: QUERY_CAP (Opcode: 0x2000)
# ============================================================
Write-Host "=" * 70 -ForegroundColor Cyan
Write-Host "FRAME A: QUERY_CAP" -ForegroundColor Yellow
Write-Host "=" * 70 -ForegroundColor Cyan

$payloadA = @(0x0F, 0x00, 0x01, 0x01)  # Suites TLV
$frameA = New-TouchFrame -Seq 1 -Opcode 0x2000 -Flags 0x00 -Payload $payloadA

$hexA = ($frameA | ForEach-Object { "{0:X2}" -f $_ }) -join ''
Write-Host "Length: $($frameA.Length) bytes"
Write-Host "Hex: $hexA"
Write-Host ""
Write-Host "Field verification:"
Write-Host "  [7-8]  Opcode:  $($frameA[7]:X2) $($frameA[8]:X2)  (expect: 20 00)"
$opcodeVal = ($frameA[7] -shl 8) -bor $frameA[8]
Write-Host "         Value: 0x$($opcodeVal.ToString('X4'))"
Write-Host "  [9-10] PayLen: $($frameA[9]:X2) $($frameA[10]:X2)"
$paylenVal = ($frameA[9] -shl 8) -bor $frameA[10]
Write-Host "         Value: $paylenVal (should be $($payloadA.Length)+2=$($payloadA.Length+2))"
Write-Host ""

# ============================================================
# FRAME B: GW_INIT_CHL (Opcode: 0x2001) ⭐
# ============================================================
Write-Host "=" * 70 -ForegroundColor Cyan
Write-Host "FRAME B: GW_INIT_CHL ⭐" -ForegroundColor Yellow
Write-Host "=" * 70 -ForegroundColor Cyan

$nonceGW = @(0x91, 0x52, 0x1B, 0x46, 0x37, 0x26, 0x77, 0xE7,
             0x7E, 0x90, 0x6A, 0xE8, 0x76, 0x3B, 0xF6, 0xD9)

$pubGWEPH = @(0x03, 0x6B, 0x17, 0xD1, 0xF2, 0xE1, 0x2C, 0x42, 0x47, 0xF8,
              0xBC, 0xE6, 0xE1, 0x39, 0xA6, 0x75, 0x30, 0x85, 0xA3, 0xAC,
              0x77, 0xFB, 0x14, 0x4A, 0x25, 0x3C, 0xA4, 0x0B, 0xFC, 0x18,
              0x0B, 0x5D, 0x0E)

$payloadB = @()
# TLV 1: Nonce_GW (Type=0x01, Len=16 BE)
$payloadB += 0x01
$payloadB += 0x00, 0x10
$payloadB += $nonceGW

# TLV 2: PUB_GW_EPH (Type=0x0D, Len=33 BE)
$payloadB += 0x0D
$payloadB += 0x00, 0x21
$payloadB += $pubGWEPH

# TLV 3: Suites (Type=0x0F, Len=1 BE)
$payloadB += 0x0F
$payloadB += 0x00, 0x01
$payloadB += 0x01

$frameB = New-TouchFrame -Seq 2 -Opcode 0x2001 -Flags 0x00 -Payload ([byte[]]$payloadB)

$hexB = ($frameB | ForEach-Object { "{0:X2}" -f $_ }) -join ''
Write-Host "Length: $($frameB.Length) bytes"
Write-Host "Hex: $hexB"
Write-Host ""
Write-Host "Field verification:"
Write-Host "  [7-8]  Opcode:  $($frameB[7]:X2) $($frameB[8]:X2)  (expect: 20 01)"
$opcodeValB = ($frameB[7] -shl 8) -bor $frameB[8]
Write-Host "         Value: 0x$($opcodeValB.ToString('X4'))"
Write-Host "  [9-10] PayLen: $($frameB[9]:X2) $($frameB[10]:X2)"
$paylenValB = ($frameB[9] -shl 8) -bor $frameB[10]
Write-Host "         Value: $paylenValB"
Write-Host ""

# ============================================================
# FRAME C: AUTH_RESULT (Opcode: 0x2006)
# ============================================================
Write-Host "=" * 70 -ForegroundColor Cyan
Write-Host "FRAME C: AUTH_RESULT" -ForegroundColor Yellow
Write-Host "=" * 70 -ForegroundColor Cyan

$payloadC = @(0x10, 0x00, 0x01, 0x01)  # Auth Result TLV
$frameC = New-TouchFrame -Seq 3 -Opcode 0x2006 -Flags 0x00 -Payload $payloadC

$hexC = ($frameC | ForEach-Object { "{0:X2}" -f $_ }) -join ''
Write-Host "Length: $($frameC.Length) bytes"
Write-Host "Hex: $hexC"
Write-Host ""
Write-Host "Field verification:"
Write-Host "  [7-8]  Opcode:  $($frameC[7]:X2) $($frameC[8]:X2)  (expect: 20 06)"

# ============================================================
# SUMMARY
# ============================================================
Write-Host ""
Write-Host "=" * 70 -ForegroundColor Green
Write-Host "✅ 正确的测试帧（复制到 nRF Connect）" -ForegroundColor Green
Write-Host "=" * 70 -ForegroundColor Green
Write-Host ""
Write-Host "📌 Frame A - QUERY_CAP:" -ForegroundColor White
Write-Host "   $hexA" -ForegroundColor Cyan
Write-Host ""
Write-Host "📌 Frame B - GW_INIT_CHL:" -ForegroundColor White
Write-Host "   $hexB" -ForegroundColor Cyan
Write-Host ""
Write-Host "📌 Frame C - AUTH_RESULT:" -ForegroundColor White
Write-Host "   $hexC" -ForegroundColor Cyan
Write-Host ""
Write-Host "=" * 70 -ForegroundColor Green
Write-Host "🔑 关键：Opcode和PayLen都是大端序（高字节在前）！" -ForegroundColor Yellow
Write-Host "   例：0x2000 → 写作 '20 00' 而不是 '00 20'" -ForegroundColor Yellow
Write-Host "=" * 70 -ForegroundColor Green
