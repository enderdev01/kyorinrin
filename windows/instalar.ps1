# Instala Kyorinrin solo para tu cuenta, sin ser administrador. Para quitarlo: Configuración, Aplicaciones; o -Quitar.
#   powershell -ExecutionPolicy Bypass -File instalar.ps1
param(
    [switch]$Quitar,
    [string]$Destino = "$env:LOCALAPPDATA\Programs\Kyorinrin",
    [string]$Menu = "$env:APPDATA\Microsoft\Windows\Start Menu\Programs",
    [string]$Datos = "$env:LOCALAPPDATA\dev.onilabs.kyorinrin",
    # Para probarlo en una carpeta temporal.
    [switch]$SinRegistro,
    # Abre la app al terminar.
    [switch]$Abrir
)
$ErrorActionPreference = 'Stop'
$key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\dev.onilabs.kyorinrin'
# Con esto sale en «Abrir con» para los .md, sin quitarle el sitio al programa que ya tengas.
$open = 'HKCU:\Software\Classes\Applications\Kyorinrin.exe'
$link = "$Menu\Kyorinrin.lnk"

if (Get-Process Kyorinrin -ErrorAction SilentlyContinue | Where-Object Path -eq "$Destino\Kyorinrin.exe") { throw 'Kyorinrin está abierto. Ciérralo y vuelve a intentarlo.' }

if ($Quitar) {
    # Solo lo que puso este instalador y lo que guarda la app, por su nombre. Una carpeta con algo más se queda.
    foreach ($f in "$Destino\Kyorinrin.exe", "$Destino\instalar.ps1", $link, "$Datos\recientes.txt", "$Datos\bienvenida.txt", "$Datos\actualizacion-fallida", "$Datos\versiones.json") { if (Test-Path -LiteralPath $f -PathType Leaf) { Remove-Item -LiteralPath $f -Force } }
    # Lo que dejó la última actualización: la versión anterior.
    if (Test-Path -LiteralPath "$Destino\.kyorinrin-actualizacion") { Remove-Item -LiteralPath "$Destino\.kyorinrin-actualizacion" -Recurse -Force }
    foreach ($d in $Destino, $Datos) { if ((Test-Path -LiteralPath $d) -and -not (Get-ChildItem -LiteralPath $d -Force)) { Remove-Item -LiteralPath $d } }
    if (-not $SinRegistro -and (Test-Path $key)) { Remove-Item $key }
    if (-not $SinRegistro -and (Test-Path $open)) { Remove-Item $open -Recurse }
    'Kyorinrin ya no está instalado.'
    return
}

$exe = "$PSScriptRoot\Kyorinrin.exe"
if (-not (Test-Path -LiteralPath $exe)) { throw 'Kyorinrin.exe tiene que estar junto a este archivo.' }
New-Item -ItemType Directory -Force $Destino, $Menu | Out-Null
Copy-Item -LiteralPath $exe, $PSCommandPath -Destination $Destino -Force
$shortcut = (New-Object -ComObject WScript.Shell).CreateShortcut($link)
$shortcut.TargetPath = "$Destino\Kyorinrin.exe"
$shortcut.WorkingDirectory = $Destino
$shortcut.Description = 'Lee Markdown sin ver Markdown'
$shortcut.Save()
if (-not $SinRegistro) {
    New-Item $key, "$open\shell\open\command", "$open\SupportedTypes" -Force | Out-Null
    Set-ItemProperty "$open\shell\open\command" '(default)' "`"$Destino\Kyorinrin.exe`" `"%1`""
    foreach ($e in '.md', '.markdown', '.mdown', '.mkd', '.mdx') { Set-ItemProperty "$open\SupportedTypes" $e '' }
    $values = @{
        DisplayName = 'Kyorinrin'; DisplayIcon = "$Destino\Kyorinrin.exe"; Publisher = 'Onilabs'; InstallLocation = $Destino
        DisplayVersion = (Get-Item "$Destino\Kyorinrin.exe").VersionInfo.ProductVersion
        UninstallString = "`"$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe`" -NoProfile -ExecutionPolicy Bypass -File `"$Destino\instalar.ps1`" -Quitar"
    }
    foreach ($v in $values.GetEnumerator()) { Set-ItemProperty $key $v.Key $v.Value }
    Set-ItemProperty $key EstimatedSize ([int]((Get-Item "$Destino\Kyorinrin.exe").Length / 1KB)) -Type DWord
    Set-ItemProperty $key NoModify 1 -Type DWord
    Set-ItemProperty $key NoRepair 1 -Type DWord
}
"Kyorinrin está en $Destino y en el menú Inicio."
if ($Abrir) { Start-Process -FilePath "$Destino\Kyorinrin.exe" -WorkingDirectory $Destino }
