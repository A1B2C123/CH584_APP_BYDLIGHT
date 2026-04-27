param(
  [string]$KeyHex = "6260C17E707DE6CCD077FD095579BCEBEBEF288B733BBA8D79BA24FE64977B43",
  [string]$IvHex  = "054f01627652298b2241b61d",
  [string]$TagHex = "1583d92e8ffc8c7d2a88d0133117450f",
  [string]$CtHex  = "6788e6e845d0f798ceb2164254b7ee2318acae0ca98234f3e873c62ede89c270eb76f839147a27f15663c20149b2f3e6e2c0fe8ea19abf874b9d4083454001903ddbef0c2be0028924bac09cc379a6b1118c211db12f96929265e821871002ec821be9d21a7d02b6df1c502a9d2c58e527d61902377a03019519384ae77f21f69def23d42f5329f16d1322d65e611895ddb75971afc8adb049353281"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function HexToBytes([string]$h) {
  if (($h.Length % 2) -ne 0) { throw "Invalid hex length" }
  $bytes = New-Object byte[] ($h.Length / 2)
  for ($i = 0; $i -lt $bytes.Length; $i++) {
    $bytes[$i] = [Convert]::ToByte($h.Substring($i * 2, 2), 16)
  }
  return ,$bytes
}

$key = HexToBytes $KeyHex
$iv  = HexToBytes $IvHex
$tag = HexToBytes $TagHex
$ct  = HexToBytes $CtHex

$pt = New-Object byte[] ($ct.Length)
$aes = [System.Security.Cryptography.AesGcm]::new($key)
try {
  $aad = [byte[]]::new(0)
  $aes.Decrypt($iv, $ct, $tag, $pt, $aad)
} finally {
  $aes.Dispose()
}

$ptHex = ($pt | ForEach-Object { $_.ToString("X2") }) -join ""
Write-Output ("PT_HEX=" + $ptHex)

