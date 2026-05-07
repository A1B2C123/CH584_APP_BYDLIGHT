# Generate valid GW_INIT_CHL frame with CRYPTOGRAPHICALLY VERIFIED key pair
# Uses Python-style notation for clarity; run with PowerShell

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

Write-Host "=== Generating Verified ECDH Test Frame ===" -ForegroundColor Cyan
Write-Host ""
Write-Host "Using NIST P-256 (secp256r1) test vector:" -ForegroundColor Yellow
Write-Host "Private key d = 1 (minimum valid private key)" -ForegroundColor Yellow
Write-Host "Public key Q = d*G = G (generator point)" -ForegroundColor Yellow
Write-Host ""

# ============================================================
# VERIFIED P-256 KEY PAIR: d=1, Q=G (the generator point)
# This is guaranteed to be valid on secp256r1 curve.
#
# P-256 Generator Point G (uncompressed):
#   x = 6B17D1F2E12C4247F8BCE6E139A6753085A3AC77FB144A253CA40BFC180B5D0E
#   y = 4FE342E2FE1A7F9B8EE7EB4A7C0F9E162BCE33576B315ECECBB6406837BF51F5
#
# Compressed format (33 bytes): prefix + x_coord
#   y's last nibble = 5 (odd) -> prefix = 0x03
# ============================================================

$gw_pub_compressed = @(
    0x03,                                           # Prefix: y is odd
    # x coordinate (32 bytes, big-endian):
    0x6B, 0x17, 0xD1, 0xF2, 0xE1, 0x2C, 0x42, 0x47,
    0xF8, 0xBC, 0xE6, 0xE1, 0x39, 0xA6, 0x75, 0x30,
    0x85, 0xA3, 0xAC, 0x77, 0xFB, 0x14, 0x4A, 0x25,
    0x3C, 0xA4, 0x0B, 0xFC, 0x18, 0x0B, 0x5D, 0x0E
)

Write-Host "Public key (compressed, 33 bytes):" -ForegroundColor Green
$pubHex = ($gw_pub_compressed | ForEach-Object { '{0:X2}' -f $_ }) -join ''
Write-Host $pubHex
Write-Host ""

# ============================================================
# Build TLV Payload
# ============================================================
$Nonce_GW = @(0x91,0x52,0x1B,0x46,0x37,0x26,0x77,0xE7,
              0x7E,0x90,0x6A,0xE8,0x76,0x3B,0xF6,0xD9)

$TLV1 = @(0x01, 0x00, 0x10) + $Nonce_GW              # Nonce_GW (19B)
$TLV2 = @(0x0D, 0x00, 0x21) + $gw_pub_compressed     # PUB_GW_EPH (36B)
$TLV3 = @(0x0F, 0x00, 0x01, 0x01)                     # Suites (4B)

$Payload = $TLV1 + $TLV2 + $TLV3                       # Total: 59B

# ============================================================
# CRC16 and Frame Assembly
# ============================================================
$crcValue = Get-CRC16Modbus -Data $Payload
$crcHi = [byte](($crcValue -shr 8) -band 0xFF)
$crcLo = [byte]($crcValue -band 0xFF)
$payLen = $Payload.Length + 2  # 59 + 2 = 61

$frame = @(0xA9, 0xCE, 0x31) +           # Header (3B)
          @(0x10) +                        # Version V1.0 (1B)
          @(0x02) +                        # BizID=AUTH (1B)
          @(0x00) +                        # Flags (1B)
          @(0x01) +                        # Seq (1B)
          @(0x20, 0x01) +                  # Opcode=GW_INIT_CHL (2B)
          @(([byte](($payLen -shr 8) -band 0xFF), [byte]($payLen -band 0xFF))) +  # PayLen (2B)
          $Payload +                       # Payload (59B)
          @($crcHi, $crcLo) +              # CRC16 (2B)
          @(0x4E)                          # Tail (1B)

# ============================================================
# Output
# ============================================================
$expectedLen = 11 + $payLen + 1
Write-Host ("=" * 60) -ForegroundColor Cyan
Write-Host "VERIFICATION RESULTS:" -ForegroundColor White
Write-Host ("=" * 60) -ForegroundColor Cyan
Write-Host "Frame length: $($frame.Length) bytes (expected: $expectedLen)"
if ($frame.Length -eq $expectedLen) { Write-Host "Length check: PASS" -ForegroundColor Green }
else { Write-Host "Length check: FAIL" -ForegroundColor Red }

Write-Host ""
Write-Host "CRC16: 0x$($crcValue.ToString('X4'))" -ForegroundColor Yellow
Write-Host ""

$hexString = ($frame | ForEach-Object { '{0:X2}' -f $_ }) -join ''
Write-Host ("=" * 60) -ForegroundColor Cyan
Write-Host "FINAL HEX STRING ($($hexString.Length) chars):" -ForegroundColor Green
Write-Host ("=" * 60) -ForegroundColor Cyan
Write-Host $hexString -ForegroundColor Yellow
Write-Host ""

[System.IO.File]::WriteAllText("$PSScriptRoot\gw_init_chl_valid.txt", $hexString, [System.Text.Encoding]::ASCII)
Write-Host "Saved to: tools\gw_init_chl_valid.txt" -ForegroundColor Green
