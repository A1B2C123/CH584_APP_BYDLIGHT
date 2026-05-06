# Touch Protocol Frame Generator - Correct Format v2
function Get-Crc16Modbus {
    param([byte[]]$Data)
    $crc = 0xFFFF
    foreach ($b in $Data) {
        $crc = $crc -bxor $b
        for ($i = 0; $i -lt 8; $i++) {
            if ($crc -band 1) { $crc = ($crc -shr 1) -bxor 0xA001 }
            else { $crc = $crc -shr 1 }
        }
    }
    return $crc
}

function New-TouchFrame {
    param([int]$Seq, [int]$Opcode, [byte]$Flags, [byte[]]$Payload)
    $pcl = $Payload.Length + 2
    $hdr = @(0xA9, 0xCE, 0x31, 0x10, 0x02, $Flags, ($Seq -band 0xFF),
             ($Opcode -shr 8) -band 0xFF, $Opcode -band 0xFF,
             ($pcl -shr 8) -band 0xFF, $pcl -band 0xFF)
    $crc = Get-Crc16Modbus -Data $Payload
    return $hdr + $Payload + @(($crc -shr 8), ($crc -band 0xFF), 0x4E)
}

$fmt = { param([byte[]]$d) return (($d | % { "{0:X2}" -f $_ }) -join "") }

# Frame A: QUERY_CAP
$pa = @(0x0F, 0x01)
$fa = New-TouchFrame 1 0x2000 0x00 $pa
Write-Host "=== Frame A: QUERY_CAP ($($fa.Length) bytes) ==="
Write-Host "nRF: &$fmt.Invoke($fa)"

# Frame B: GW_INIT_CHL
$nonce = @(0x91,0x52,0x1B,0x46,0x37,0x26,0x77,0xE7,0x7E,0x90,0x6A,0xE8,0x76,0x3B,0xF6,0xD9)
$pubkey = @(0x03,0x6B,0x17,0xD1,0xF2,0xE1,0x2C,0x42,0x47,0xF8,0xBC,0xE6,0xE1,0x39,0xA6,0x75,
             0x30,0x85,0xA3,0xAC,0x77,0xFB,0x14,0x4A,0x25,0x3C,0xA4,0x0B,0xFC,0x18,0x0B,0x5D,0x0E)
$pb = @(0x01,0x10)+$nonce + @(0x0D,0x21)+$pubkey + @(0x0F,0x01,0x01)
$fb = New-TouchFrame 2 0x2001 0x00 $pb
Write-Host "=== Frame B: GW_INIT_CHL ($($fb.Length) bytes) ==="
Write-Host "nRF: &$fmt.Invoke($fb)"

# Frame C: AUTH_RESULT
$pc = @(0x10, 0x01, 0x01)
$fc = New-TouchFrame 3 0x2006 0x00 $pc
Write-Host "=== Frame C: AUTH_RESULT ($($fc.Length) bytes) ==="
Write-Host "nRF: &$fmt.Invoke($fc)"
