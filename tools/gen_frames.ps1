# Touch Protocol Frame Generator - Correct Format (PowerShell)
# Based on device source code in touch_proto.c

function Get-Crc16Modbus {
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
    return $crc
}

function New-TouchFrame {
    param(
        [int]$Seq,
        [int]$Opcode,
        [byte]$Flags,
        [byte[]]$Payload
    )
    
    $pay_crc_len = $Payload.Length + 2
    
    # Build header (11 bytes) - matching device's touch_build_frame()
    $hdr = [byte[]::new(11)
    $hdr[0] = 0xA9   # TOUCH_FRM_HDR0
    $hdr[1] = 0xCE   # TOUCH_FRM_HDR1
    $hdr[2] = 0x31   # TOUCH_FRM_HDR2
    $hdr[3] = 0x10   # TOUCH_VER_V10 (version v1.0)
    $hdr[4] = 0x02   # TOUCH_BIZ_AUTH (business type)
    $hdr[5] = $Flags # Flags
    $hdr[6] = $Seq -band 0xFF  # Sequence number
    # Opcode BIG ENDIAN at [7-8]
    $hdr[7] = ($Opcode -shr 8) -band 0xFF  # Opcode high byte
    $hdr[8] = $Opcode -band 0xFF           # Opcode low byte
    # Payload Length BIG ENDIAN at [9-10]
    $hdr[9] = ($pay_crc_len -shr 8) -band 0xFF  # PayLen high byte
    $hdr[10] = $pay_crc_len -band 0xFF          # PayLen low byte
    
    # Calculate CRC over payload only
    $crc_val = Get-Crc16Modbus -Data $Payload
    
    # Assemble: header + payload + CRC(BE) + tail
    $frame = @($hdr) + $Payload + @(($crc_val -shr 8), ($crc_val -band 0xFF), 0x4E)
    return [byte[]]$frame
}

function Format-Hex {
    param([byte[]]$Data)
    return ($Data | ForEach-Object { "{0:X2}" -f $_ }) -join " "
}

function Format-HexNrf {
    param([byte[]]$Data)
    return ($Data | ForEach-Object { "{0:X2}" -f $_ }) -join ""
}

Write-Host ""
Write-Host ("=" * 70)
Write-Host "=== Frame A: QUERY_CAP (查询设备能力) ==="
Write-Host ("=" * 70)

# TLV: Suites request (type=0x0F, len=1, value=0x01)
$payload_a = @(0x0F, 0x01)
$frame_a = New-TouchFrame -Seq 1 -Opcode 0x2000 -Flags 0x00 -Payload $payload_a

Write-Host "Length: $($frame_a.Length) bytes"
Write-Host "Hex: $(Format-Hex $frame_a)"
Write-Host ""
Write-Host "Field breakdown:"
Write-Host "  [0-2]  Header:       $($frame_a[0]:X2) $($frame_a[1]:X2) $($frame_a[2]:X2)"
Write-Host "  [3]    Version:      $($frame_a[3]:X2) (expected 0x10)"
Write-Host "  [4]    BizType:      $($frame_a[4]:X2) (expected 0x02)"
Write-Host "  [5]    Flags:        $($frame_a[5]:X2)"
Write-Host "  [6]    Seq:          $($frame_a[6]:X2)"
Write-Host "  [7-8]  Opcode (BE):  $($frame_a[7]:X2) $($frame_a[8]:X2) = 0x$(($frame_a[7] -shl 8 + $frame_a[8]):X4)"
Write-Host "  [9-10] PayLen (BE):  $($frame_a[9]:X2) $($frame_a[10]:X2) = $(($frame_a[9] -shl 8 + $frame_a[10]))"
Write-Host ""

Write-Host ("=" * 70)
Write-Host "=== Frame B: GW_INIT_CHL (GW初始化信道) ==="
Write-Host ("=" * 70)

# Use fixed test values for reproducibility
$nonce_gw = @(0x91, 0x52, 0x1B, 0x46, 0x37, 0x26, 0x77, 0xE7,
               0x7E, 0x90, 0x6A, 0xE8, 0x76, 0x3B, 0xF6, 0xD9)

# P-256 generator point G compressed format (33 bytes)
$pub_gw_eph = @(0x03, 
                0x6B, 0x17, 0xD1, 0xF2, 0xE1, 0x2C, 0x42, 0x47, 0xF8, 0xBC, 0xE6, 0xE1, 0x39, 0xA6, 0x75, 0x30,
                0x85, 0xA3, 0xAC, 0x77, 0xFB, 0x14, 0x4A, 0x25, 0x3C, 0xA4, 0x0B, 0xFC, 0x18, 0x0B, 0x5D, 0xE)

Write-Host "Nonce_GW (16 bytes): $(Format-Hex $nonce_gw)"
Write-Host "Pub_GW_EPH compressed (33 bytes): $(Format-Hex $pub_gw_eph)"

# Build TLV payload
$tlv_nonce = @(0x01, 0x10) + $nonce_gw                    # 18 bytes
$tlv_pubkey = @(0x0D, 0x21) + $pub_gw_eph                  # 35 bytes
$tlv_suites = @(0x0F, 0x01, 0x01)                           # 3 bytes
$payload_b = $tlv_nonce + $tlv_pubkey + $tlv_suites         # 56 bytes total

Write-Host "Payload breakdown:"
Write-Host "  TLV Nonce_GW: $($tlv_nonce.Length) bytes"
Write-Host "  TLV PubKey:   $($tlv_pubkey.Length) bytes"
Write-Host "  TLV Suites:   $($tlv_suites.Length) bytes"
Write-Host "  Total:        $($payload_b.Length) bytes"

$frame_b = New-TouchFrame -Seq 2 -Opcode 0x2001 -Flags 0x00 -Payload $payload_b

Write-Host ""
Write-Host "Frame B length: $($frame_b.Length) bytes"
Write-Host "Hex: $(Format-Hex $frame_b)"
Write-Host ""
Write-Host "Field breakdown:"
Write-Host "  [0-2]  Header:       $($frame_b[0]:X2) $($frame_b[1]:X2) $($frame_b[2]:X2)"
Write-Host "  [3]    Version:      $($frame_b[3]:X2)"
Write-Host "  [4]    BizType:      $($frame_b[4]:X2)"
Write-Host "  [5]    Flags:        $($frame_b[5]:X2)"
Write-Host "  [6]    Seq:          $($frame_b[6]:X2)"
$op_parsed = ($frame_b[7] -shl 8) + $frame_b[8]
Write-Host "  [7-8]  Opcode (BE):  $($frame_b[7]:X2) $($frame_b[8]:X2) = 0x$($op_parsed:X4)"
$pl_parsed = ($frame_b[9] -shl 8) + $frame_b[10]
Write-Host "  [9-10] PayLen (BE):  $($frame_b[9]:X2) $($frame_b[10]:X2) = $pl_parsed"
Write-Host ""

Write-Host ("=" * 70)
Write-Host "=== Frame C: AUTH_RESULT (认证结果=成功) ==="
Write-Host ("=" * 70)

# TLV: Type=0x10 (AUTH_RESULT), Len=1, Value=0x01 (success)
$payload_c = @(0x10, 0x01, 0x01)
$frame_c = New-TouchFrame -Seq 3 -Opcode 0x2006 -Flags 0x00 -Payload $payload_c

Write-Host "Length: $($frame_c.Length) bytes"
Write-Host "Hex: $(Format-Hex $frame_c)"
Write-Host ""

# ════════════════════════════════════════════════════════════════
# FINAL OUTPUT
# ════════════════════════════════════════════════════════════════
Write-Host ""
Write-Host ("=" * 80)
Write-Host "  🎯🎯🎯  COPY BELOW INTO nRF Connect (Write Without Response)  🎯🎯🎯"
Write-Host ("=" * 80)
Write-Host ""
Write-Host "╔" + ("═" * 78) + "╗"
Write-Host "║" + " Frame A (QUERY_CAP)".PadRight(78) + "║"
Write-Host "╠" + ("─" * 78) + "╣"
$nrf_a = Format-HexNrf $frame_a
Write-Host "║ $nrf_a".PadRight(78) + "║"
Write-Host "╠" + ("─" * 78) + "╣"
Write-Host "║" + " Frame B (GW_INIT_CHL) - $($frame_b.Length) bytes".PadRight(78) + "║"
Write-Host "╠" + ("─" * 78) + "╣"
$nrf_b = Format-HexNrf $frame_b
Write-Host "║ $nrf_b".PadRight(78) + "║"
Write-Host "╠" + ("─" * 78) + "╣"
Write-Host "║" + " Frame C (AUTH_RESULT)".PadRight(78) + "║"
Write-Host "╠" + ("─" * 78) + "╣"
$nrf_c = Format-HexNrf $frame_c
Write-Host "║ $nrf_c".PadRight(78) + "║"
Write-Host "╚" + ("═" * 78) + "╝"
Write-Host ""
Write-Host ("=" * 80)
Write-Host "  CORRECT FRAME FORMAT (from device source code):"
Write-Host ("=" * 80)
Write-Host ""
Write-Host "  Position:  0   1   2   3   4   5   6   7   8   9  10  11+  ..  n-2 n-1   n"
Write-Host "  ───────────────────────────────────────────────────────────────────────────"
Write-Host "  Field:    HDR     VER BIZ FL SEQ OPH OPL PLH PLL PAYLOAD  CRCH CRCL TAIL"
Write-Host "  Size:      3B     1B  1B  1B 1B  2B   2B  2B           2B   1B"
Write-Host "  Value:   A9CE31  0x10 0x02                    (BIG-ENDIAN)       0x4E"
