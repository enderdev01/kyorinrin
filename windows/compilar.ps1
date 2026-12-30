# Revisa, prueba y compila windows\Kyorinrin.exe: .\windows\compilar.ps1
# Hace falta Blood 0.0.25, LLVM (clang y lld-link) y las herramientas de C++ de Visual Studio.
param([switch]$SinPruebas)
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot)
if (-not (Get-Command clang -ErrorAction SilentlyContinue)) { $env:PATH = "$env:ProgramFiles\LLVM\bin;$env:PATH" }
if (-not $SinPruebas) {
    $files = Get-ChildItem *.blood | Where-Object Name -ne 'package.blood' | ForEach-Object Name
    blood check @files; if ($LASTEXITCODE) { throw 'La revisión falló' }
    blood test; if ($LASTEXITCODE) { throw 'Las pruebas fallaron' }
}
$exe = "$PSScriptRoot\Kyorinrin.exe"
blood build kyorinrin.main --release -o $exe; if ($LASTEXITCODE) { throw 'La compilación falló' }
$cert = Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert | Where-Object NotAfter -gt (Get-Date) | Select-Object -First 1
if ($cert) { Set-AuthenticodeSignature $exe $cert -HashAlgorithm SHA256 -TimestampServer http://timestamp.digicert.com | Out-Null }
else { Write-Warning 'Sin certificado: Windows avisará de «editor desconocido» la primera vez que se abra.' }
$exe
