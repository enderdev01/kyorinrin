# Abre la app con un documento y pulsa de verdad los botones de arriba: editar, terminar, cerrar.
$ErrorActionPreference = 'Stop'
Add-Type -Namespace K -Name W -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(System.IntPtr h);
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
[DllImport("user32.dll")] public static extern void mouse_event(uint f, uint x, uint y, uint d, System.IntPtr e);
[DllImport("user32.dll")] public static extern bool GetClientRect(System.IntPtr h, int[] r);
[DllImport("user32.dll")] public static extern bool ClientToScreen(System.IntPtr h, int[] p);
[DllImport("user32.dll")] public static extern uint GetDpiForWindow(System.IntPtr h);
'@
[K.W]::SetProcessDPIAware() | Out-Null
$app = Start-Process "$PSScriptRoot\Kyorinrin.exe" -ArgumentList "$PSScriptRoot\..\ejemplo\ejemplo.md" -PassThru
try {
    Start-Sleep 4
    $app.Refresh()
    $h = $app.MainWindowHandle
    if ($app.MainWindowTitle -ne 'ejemplo.md') { throw "Al abrir, el título es «$($app.MainWindowTitle)»" }
    [K.W]::SetForegroundWindow($h) | Out-Null
    $scale = [K.W]::GetDpiForWindow($h) / 96
    # Desde el borde derecho, en puntos.
    function Pulsar($right) {
        $r = [int[]]::new(4); [K.W]::GetClientRect($h, $r) | Out-Null
        $p = [int[]](($r[2] - [int]($right * $scale)), [int](20 * $scale)); [K.W]::ClientToScreen($h, $p) | Out-Null
        [K.W]::SetCursorPos($p[0], $p[1]) | Out-Null; Start-Sleep -Milliseconds 300
        [K.W]::mouse_event(2, 0, 0, 0, 0); Start-Sleep -Milliseconds 80; [K.W]::mouse_event(4, 0, 0, 0, 0)
        Start-Sleep -Milliseconds 1500
    }
    Add-Type -AssemblyName System.Drawing, System.Windows.Forms
    New-Item -ItemType Directory -Force capturas | Out-Null
    function Foto($name) {
        $b = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $i = [Drawing.Bitmap]::new($b.Width, $b.Height)
        [Drawing.Graphics]::FromImage($i).CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$PWD\capturas\$name.png")
    }
    # Abrir otro lo manda a esta misma app; al cerrarlo se vuelve al primero.
    $other = Start-Process "$PSScriptRoot\Kyorinrin.exe" -ArgumentList "$PSScriptRoot\..\ejemplo\segundo.md" -PassThru
    if (-not $other.WaitForExit(10000)) { $other.Kill(); throw 'El segundo documento abrió otra app' }
    Start-Sleep 2; $app.Refresh(); Foto 'dos-abiertos'
    if ($app.MainWindowTitle -ne 'segundo.md') { throw "El segundo documento no llegó: el título es «$($app.MainWindowTitle)»" }
    Pulsar 166; $app.Refresh()
    if ($app.MainWindowTitle -ne 'ejemplo.md') { throw "Al cerrar el segundo, el título es «$($app.MainWindowTitle)»" }
    Pulsar 198; Foto 'clic-1-editar'
    Pulsar 198; Foto 'clic-2-terminar'
    Pulsar 166; Foto 'clic-3-cerrar'
    $app.Refresh()
    if ($app.HasExited) { throw 'La app se cerró: el clic cayó en el botón de la ventana' }
    if ($app.MainWindowTitle -ne 'Kyorinrin') { throw "Cerrar no hizo nada: el título sigue siendo «$($app.MainWindowTitle)»" }
    'Los botones de arriba responden.'
} finally { if (-not $app.HasExited) { $app.Kill() } }
