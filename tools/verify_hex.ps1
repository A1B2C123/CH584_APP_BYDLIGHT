$p = 'd:\AAA_DY\my_project\BYD_LED\AAA_project_OK\4.14\4_27\CH584_4_27_updata\CH584_APP_BYDLIGHT_V00_SRC\tools\frame_b_hex.txt'
$f = Get-Content $p -Raw
Write-Host "String length: $($f.Length)"
$bytes = [System.Text.Encoding]::UTF8.GetBytes($f)
Write-Host "Byte count: $($bytes.Length)"
Write-Host "Hex dump:"
($bytes | ForEach-Object { '{0:X2}' -f $_ }) -join ''
