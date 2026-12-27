$ErrorActionPreference='Stop'
Add-Type -Path (Join-Path $PSScriptRoot 'FaceCheck.cs') -CompilerOptions '/optimize'
$originalOutput = [Console]::Out
$buffer = [System.IO.StringWriter]::new()
try {
    [Console]::SetOut($buffer)
    [FaceCheck]::Main()
} finally {
    [Console]::SetOut($originalOutput)
    $buffer.ToString() | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'rerun.log') -Encoding utf8
}
Write-Output $buffer.ToString()
