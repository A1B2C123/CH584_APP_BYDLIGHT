# Strict GW_INIT_CHL (0x2001) test frame generator
# Based on touch_proto.c parser + touch_security_proto.h TLV definitions

# ============================================================
# Step 1: Fixed values (from device header files)
# ============================================================
$HDR = @(0xA9, 0xCE, 0x31)           # Frame header (3B)
$VER = 0x10                            # Version (1B)
$BIZ = 0x02                            # Business type=AUTH (1B)
$FLAGS = 0x00                          # Flags (1B)
$SEQ = 0x01                            # Sequence number (1B)
$OPCODE_HI = 0x20                      # Opcode high byte
$OPCODE_LO = 0x01                      # Opcode low byte (0x2001 = GW_INIT_CHL)
$TAIL = 0x4E                           # Frame tail (1B)

# ============================================================
# Step 2: Build Payload (TLV format per protocol spec)
# ============================================================

# TLV1: Nonce_GW (Type=0x01, Len=0x0010, Value=16B random)
$Nonce_GW = @(0x91,0x52,0x1B,0x46,0x37,0x26,0x77,0xE7,
              0x7E,0x90,0x6A,0xE8,0x76,0x3B,0xF6,0xD9)
$TLV1 = @(0x01, 0x00, 0x10) + $Nonce_GW   # 3+16=19B

# TLV2: PUB_GW_EPH (Type=0x0D, Len=0x0021, Value=33B compressed pubkey)
# Valid P-256 compressed point (03 prefix = y is even positive)
$Pub_GW_EPH = @(0x03,0x6B,0x17,0xD1,0xF2,0xE1,0x2C,0x42,0x47,0xF8,
                0xBC,0xE6,0xE1,0x39,0xA6,0x75,0x30,0x85,0xA3,0xAC,
                0x77,0xFB,0x14,0x4A,0x25,0x3C,0xA4,0x0B,0xFC,0x18,
                0x0B,0x5D,0x0E)
$TLV2 = @(0x0D, 0x00, 0x21) + $Pub_GW_EPH  # 3+33=36B

# TLV3: Suites (Type=0x0F, Len=0x0001, Value=0x01=ECDH+ECDSA+AES256GCM)
$TLV3 = @(0x0F, 0x00, 0x01, 0x01)          # 4B

# Merge all TLVs -> Payload
$Payload = $TLV1 + $TLV2 + $TLV3
Write-Host "Payload length: $($Payload.Length) bytes" -ForegroundColor Cyan

# ============================================================
# Step 3: Calculate CRC16 (Modbus, matches touch_crc16_modbus in device)
# ============================================================
function Get-CRC16Modbus {
    param([byte[]]$Data)
    $crc = 0xFFFF
    foreach ($b in $Data) {
        $crc = $crc -bxor $b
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

$crcValue = Get-CRC16Modbus -Data $Payload
$crcHi = [byte](($crcValue -shr 8) -band 0xFF)
$crcLo = [byte]($crcValue -band 0xFF)
Write-Host "CRC16 (Modbus): 0x$($crcValue.ToString('X4')) -> [$($crcHi.ToString('X2')) $($crcLo.ToString('X2'))]" -ForegroundColor Yellow

# ============================================================
# Step 4: Calculate PayLen (payload length + 2 bytes CRC)
# ============================================================
$payLen = $Payload.Length + 2
$payLenHi = [byte](($payLen -shr 8) -band 0xFF)
$payLenLo = [byte]($payLen -band 0xFF)
Write-Host "PayLen: $payLen (0x$($payLen.ToString('X4'))) -> [$($payLenHi.ToString('X2')) $($payLenLo.ToString('X2'))]" -ForegroundColor Green

# ============================================================
# Step 5: Assemble complete frame
# ============================================================
$frame = $HDR + @($VER) + @($BIZ) + @($FLAGS) + @($SEQ) +
         @($OPCODE_HI, $OPCODE_LO) +
         @($payLenHi, $payLenLo) +
         $Payload +
         @($crcHi, $crcLo) +
         @($TAIL)

# ============================================================
# Step 6: Verify frame structure byte by byte
# ============================================================
Write-Host ""
Write-Host ("=" * 70) -ForegroundColor Cyan
Write-Host "FRAME STRUCTURE VERIFICATION:" -ForegroundColor White
Write-Host ("=" * 70) -ForegroundColor Cyan
Write-Host "[0-2]   Header: $($frame[0].ToString('X2')) $($frame[1].ToString('X2')) $($frame[2].ToString('X2')) (expect A9 CE 31)"
Write-Host "[3]     Ver:    $($frame[3].ToString('X2')) (expect 10)"
Write-Host "[4]     Biz:    $($frame[4].ToString('X2')) (expect 02)"
Write-Host "[5]     Flags:  $($frame[5].ToString('X2'))"
Write-Host "[6]     Seq:    $($frame[6].ToString('X2'))"
Write-Host "[7-8]   Opcode: $($frame[7].ToString('X2')) $($frame[8].ToString('X2')) (expect 20 01)"
Write-Host "[9-10]  PayLen: $($frame[9].ToString('X2')) $($frame[10].ToString('X2')) (=$payLen)"
Write-Host "[11..]  Payload: $($Payload.Length) bytes TLV data"

$payloadEndIdx = 11 + $Payload.Length - 1
Write-Host "[$($payloadEndIdx+1)..$($payloadEndIdx+2)] CRC:    $($frame[$payloadEndIdx+1].ToString('X2')) $($frame[$payloadEndIdx+2].ToString('X2'))"
Write-Host "[$($frame.Length-1)] Tail:   $($frame[$frame.Length-1].ToString('X2')) (expect 4E)"

# ============================================================
# Step 7: Length verification
# ============================================================
$expectedLen = 11 + $payLen + 1
Write-Host ""
Write-Host "Actual frame length: $($frame.Length) bytes"
Write-Host "Expected length: $expectedLen bytes (11 + $payLen + 1)"

if ($frame.Length -eq $expectedLen) {
    Write-Host "Length check: PASS" -ForegroundColor Green
} else {
    Write-Host ("Length check: FAIL diff=" + ($frame.Length - $expectedLen)) -ForegroundColor Red
}

if ($frame.Length -ge 14) {
    Write-Host "Min length check: PASS (>=14)" -ForegroundColor Green
} else {
    Write-Host "Min length check: FAIL (<14)" -ForegroundColor Red
}

# Device parser check: total = 11 + pay_len + 1 must equal len
$deviceCheck_total = 11 + $payLen + 1
Write-Host ""
Write-Host "Device parser check: total=11+$payLen+1=$deviceCheck_total, len=$($frame.Length)"
if ($deviceCheck_total -eq $frame.Length) {
    Write-Host "Parser compatibility: PASS" -ForegroundColor Green
} else {
    Write-Host "Parser compatibility: FAIL" -ForegroundColor Red
}

# ============================================================
# Step 8: Output final HEX string
# ============================================================
$hexString = ($frame | ForEach-Object { '{0:X2}' -f $_ }) -join ''
Write-Host ""
Write-Host ("=" * 70) -ForegroundColor Cyan
Write-Host ("FINAL HEX STRING (" + $hexString.Length + " chars):") -ForegroundColor Green
Write-Host ("=" * 70) -ForegroundColor Cyan
Write-Host $hexString -ForegroundColor Yellow

# Write to file (ASCII, no BOM, no newline)
[System.IO.File]::WriteAllText("$PSScriptRoot\gw_init_chl_strict.txt", $hexString, [System.Text.Encoding]::ASCII)
Write-Host ""
Write-Host "Written to: tools\gw_init_chl_strict.txt" -ForegroundColor Green
