# Abre un documento largo y comprueba que la hoja y el editor se siguen, que se ve lo que escribe otro programa y que el tema se elige.
$ErrorActionPreference = 'Stop'
Add-Type -Namespace K -Name E -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(System.IntPtr h);
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
[DllImport("user32.dll")] public static extern void mouse_event(uint f, uint x, uint y, int d, System.IntPtr e);
[DllImport("user32.dll")] public static extern bool GetClientRect(System.IntPtr h, int[] r);
[DllImport("user32.dll")] public static extern bool ClientToScreen(System.IntPtr h, int[] p);
[DllImport("user32.dll")] public static extern uint GetDpiForWindow(System.IntPtr h);
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern System.IntPtr FindWindowExW(System.IntPtr p, System.IntPtr a, string c, string n);
[DllImport("user32.dll")] public static extern bool GetScrollInfo(System.IntPtr h, int bar, int[] info);
[DllImport("user32.dll")] public static extern System.IntPtr SendMessageW(System.IntPtr h, uint m, System.IntPtr w, System.IntPtr l);
'@
[K.E]::SetProcessDPIAware() | Out-Null
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
New-Item -ItemType Directory -Force capturas | Out-Null
# Más de 65 535 píxeles de alto: por encima de eso algunos mensajes de RichEdit se quedan cortos.
$lines = @('# Documento largo', '')
foreach ($i in 1..400) { $lines += "## Sección $i", '', ('Un párrafo que ocupa varios renglones en las dos mitades. ' * 5), '', '- uno', '- dos', '' }
$lines += '## Final', '', ('Última línea del documento. ' * 12)
$doc = Join-Path $env:TEMP 'largo.md'
[IO.File]::WriteAllText($doc, ($lines -join "`r`n") + "`r`n")
$app = Start-Process "$PSScriptRoot\Kyorinrin.exe" -ArgumentList $doc -PassThru
try {
    Start-Sleep 4
    $app.Refresh()
    $h = $app.MainWindowHandle
    [K.E]::SetForegroundWindow($h) | Out-Null
    $scale = [K.E]::GetDpiForWindow($h) / 96
    $r = [int[]]::new(4); [K.E]::GetClientRect($h, $r) | Out-Null
    function Foto($name) {
        $b = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $i = [Drawing.Bitmap]::new($b.Width, $b.Height)
        [Drawing.Graphics]::FromImage($i).CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$PWD\capturas\$name.png")
    }
    function Mover($x, $y) { $p = [int[]]([int]$x, [int]$y); [K.E]::ClientToScreen($h, $p) | Out-Null; [K.E]::SetCursorPos($p[0], $p[1]) | Out-Null; Start-Sleep -Milliseconds 200 }
    function Pulsar($x, $y) { Mover $x $y; [K.E]::mouse_event(2, 0, 0, 0, 0); Start-Sleep -Milliseconds 80; [K.E]::mouse_event(4, 0, 0, 0, 0); Start-Sleep -Milliseconds 1200 }
    function Rueda($x, $notches, $times) { Mover $x ($r[3] / 2); foreach ($i in 1..$times) { [K.E]::mouse_event(0x800, 0, 0, 120 * $notches, 0); Start-Sleep -Milliseconds 20 }; Start-Sleep -Milliseconds 900 }
    # Por dónde va el editor, de 0 a 1.
    function Parte {
        $s = [int[]](28, 23, 0, 0, 0, 0, 0)
        if (-not [K.E]::GetScrollInfo($edit, 1, $s)) { throw 'El editor no tiene barra' }
        [Math]::Round($s[5] / [Math]::Max($s[3] - $s[4], 1), 4)
    }
    function Entre($name, $low, $high) { $p = Parte; "$name`: $p"; if ($p -lt $low -or $p -gt $high) { Foto "fallo-$name"; throw "$name`: el editor va por $p y debía estar entre $low y $high" } }
    $hoja = $r[2] * 0.75; $texto = $r[2] * 0.25

    Pulsar ($r[2] - 198 * $scale) (20 * $scale)
    $pane = [K.E]::FindWindowExW(0, 0, 'KyorinrinEditor', $null)
    $edit = [K.E]::FindWindowExW($pane, 0, 'RICHEDIT50W', $null)
    if ($edit -eq 0) { throw 'El editor no se abrió' }
    Entre 'abierto' 0 0.001
    # La hoja manda: su barra a la mitad, y luego hasta el final.
    Pulsar ($r[2] - 9 * $scale) (($r[3] + 40 * $scale) / 2)
    Entre 'hoja-a-la-mitad' 0.45 0.55; Foto 'editor-1-mitad'
    Pulsar ($r[2] - 9 * $scale) ($r[3] - 20 * $scale); Rueda $hoja -1 30
    Entre 'hoja-al-final' 0.9999 1.01; Foto 'editor-2-final'
    # El editor manda: arriba del todo, y al final. Después, un paso de la hoja mueve poco al editor: ella ya estaba ahí.
    Pulsar $texto ($r[3] / 2)
    [K.E]::SendMessageW($edit, 0x115, 6, 0) | Out-Null; Start-Sleep 1
    Rueda $hoja -1 1; Entre 'editor-arriba' 0 0.01; Foto 'editor-3-arriba'
    [K.E]::SendMessageW($edit, 0x115, 7, 0) | Out-Null; Start-Sleep 1
    Entre 'editor-abajo' 0.9999 1.01; Foto 'editor-4-abajo'
    Rueda $hoja 1 1; Entre 'editor-abajo-y-un-paso' 0.985 0.9999

    # Otro programa escribe en el archivo.
    function Largo { [K.E]::SendMessageW($edit, 14, 0, 0).ToInt64() }
    $before = Largo
    [IO.File]::AppendAllText($doc, "`r`nEsto lo escribió otro programa.`r`n"); Start-Sleep 3
    $after = Largo; "Letras en el editor: $before -> $after"
    if ($after -le $before) { Foto 'fallo-otro-programa'; throw 'Lo que escribió otro programa no llegó al editor' }
    Foto 'editor-5-otro-programa'

    # Al terminar de editar vuelve la barra lateral, con el tema al pie.
    Pulsar ($r[2] - 198 * $scale) (20 * $scale)
    $saved = "$env:LOCALAPPDATA\dev.onilabs.kyorinrin\recientes.txt"
    foreach ($i in 1..2) {
        Pulsar (190 * $scale) ($r[3] - 24 * $scale); Foto "tema-$i"
        $first = (Get-Content $saved)[0]; "Tema guardado: $first"
        if ($first -notmatch '^\d (claro|oscuro)$') { throw "El tema no se guardó: «$first»" }
    }
    'La hoja y el editor se siguen, el archivo se vigila y el tema se elige.'
} finally { if (-not $app.HasExited) { $app.Kill() }; Remove-Item $doc -ErrorAction SilentlyContinue }
