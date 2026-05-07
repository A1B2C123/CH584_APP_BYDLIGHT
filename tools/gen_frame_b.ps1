function Get-CRC16Modbus {
    param([byte[]]$data)
    $crc = 0xFFFF
    for ($i = 0; $i -lt $data.Length; $i++) {
        $crc = $crc -bxor $data[$i]
        for ($j = 0; $j -lt 8; $j++) {
            if (($crc -band 0x0001) -ne 0) {
                $crc = ($crc -shr 1) -bxor 0xA001
            } else {
                $crc = $crc -shr 1
            }
        }
    }
    return $crc
}

$payload = @(0x01, 0x00, 0x10, 0x91, 0x52, 0x1B, 0x46, 0x37, 0x26, 0x77, 0xE7,
             0x7E, 0x90, 0x6A, 0xE8, 0x76, 0x3B, 0xF6, 0xD9,
             0x0D, 0x00, 0x21,
             0x02, 0x6B, 0x17, 0xD1, 0xF2, 0xE1, 0x2C, 0x42, 0x47, 0xF8, 0xBC,
             0xE6, 0xE1, 0x39, 0xA6, 0x75, 0x30, 0x85, 0xA3, 0xAC, 0x77, 0xFB,
             0x14, 0x4A, 0x25, 0x3C, 0xA4, 0x0B, 0xFC, 0x18, 0x0B, 0x5D, 0x0E,
             0x0F, 0x00, 0x01, 0x01)

$crc_val = Get-CRC16Modbus $payload
Write-Host "CRC16: 0x$($crc_val.ToString('X4'))"

$crc_hi = [byte](($crc_val -shr 8) -band 0xFF)
$crc_lo = [byte]($crc_val -band 0xFF)

$frame = [byte[]]::new(73)
$hdr = @(0xA9, 0xCE, 0x31, 0x10, 0x02, 0x00, 0x01, 0x20, 0x01, 0x00, 0x3D)
[System.Array]::Copy($hdr, 0, $frame, 0, 11)
[System.Array]::Copy($payload, 0, $frame, 11, 59)
$frame[70] = $crc_hi
$frame[71] = $crc_lo
$frame[72] = 0x4E

Write-Host "Frame length: $($frame.Length)"
if ($frame.Length -eq 73) { Write-Host "Length: PASS" -ForegroundColor Green }

$hex = ($frame | ForEach-Object { '{0:X2}' -f $_ }) -join ''
Write-Host ""
Write-Host "=== FINAL FRAME B (prefix=02, CRC=0x$($crc_val.ToString('X4'))) ==="
Write-Host $hex

$outPath = Join-Path $PSScriptRoot 'frame_b_raw.bin'
[System.IO.File]::WriteAllBytes($outPath, $frame)
Write-Host "Saved: $outPath"
