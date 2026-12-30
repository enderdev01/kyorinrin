# Kyorinrin

Lee y escribe Markdown en Mac y Windows. Abres un `.md` y lo lees como una página, sin asteriscos ni almohadillas; si quieres cambiarlo, la ventana se parte en dos.

El *kyōrinrin* es un espíritu de los cuentos japoneses: un pergamino olvidado que cobra vida para que alguien lo lea. Es pariente del [akaname](https://github.com/enderdev01/akaname).

![Un documento abierto](docs/lectura.png)

La primera vez sale una página de bienvenida que enseña lo que puede hacer. Sirve de plantilla: guárdala o ciérrala, no vuelve a salir.

## Qué entiende

- **Texto:** títulos, negrita, cursiva, tachado, resaltado, enlaces, notas al pie, emojis, listas, tareas, citas, avisos de GitHub y el HTML habitual de los README.
- **Tablas y código**, con colores según el lenguaje y un botón para copiar.
- **Diagramas de Mermaid:** flujo, secuencia, estados, clases, entidades, mapas mentales, Gantt, pastel, barras y líneas. De los demás tipos enseña el código.
- **Fórmulas** de LaTeX, escritas en una línea: `\frac{a}{b}` se lee «a/b».
- **Imágenes** que estén en tu equipo, SVG incluidos.

![Diagramas](docs/diagramas.png)

La tira de colores de la derecha marca por dónde vas, y se arrastra. No se conecta a internet: las imágenes de la web enseñan su nombre.

## Carpetas

Abre o suelta una carpeta y sus Markdown salen en árbol a la izquierda, con las subcarpetas que tengan alguno. Arriba se lee en cuál estás. Empieza por el README, si lo hay.

Se saltan las carpetas ocultas, `node_modules` y los enlaces a otras carpetas, y se enseñan hasta 2000 documentos.

## Editar

Con `⌘E` el Markdown aparece a la izquierda y la página, a la derecha, cambia mientras escribes. Al desplazar el texto, la página lo acompaña.

![El editor](docs/editor.png)

Tu archivo solo cambia cuando pulsas `⌘S`. Mientras tanto se guarda una copia de seguridad en tu equipo: si sales sin guardar, o la app se cierra sola, al abrirla sigue todo donde estaba. Al cerrar un documento con cambios, pregunta. Si otro programa cambió el archivo, también avisa. Un archivo que no esté en UTF-8 solo se puede leer.

## Atajos

En Windows, `Ctrl` en vez de `⌘`.

| Tecla | Hace |
|---|---|
| `⌘N` | Escribir un documento nuevo |
| `⌘O` | Abrir un documento o una carpeta (en Windows, la carpeta tiene su propio botón) |
| `⌘E` | Editar, o volver a leer |
| `⌘S` | Guardar |
| `⌘V` | Leer el Markdown que copiaste, sea texto o archivo |
| `⌘W` | Cerrar el documento y volver al inicio |
| `⌘+` `⌘−` `⌘0` | Tamaño de letra |
| `⌘C` `⌘A` | Copiar, elegir todo |
| `⌘[` | Volver al documento anterior |
| `⌥↓` `⌥↑` | Documento siguiente o anterior de la carpeta |
| `Espacio`, flechas, `Inicio`, `Fin` | Moverse |

## Compilar

Hace falta [Blood](https://github.com/anomalyco/blood) 0.0.25.

- `./check.sh` revisa y prueba.
- `./build.sh` arma `build/Kyorinrin.app`; `./release.sh`, el `.dmg`.
- `.\windows\compilar.ps1` compila `windows\Kyorinrin.exe`, e `Instalar.cmd` lo instala en tu cuenta.
- `./shots.sh CARPETA` fotografía `ejemplo/ejemplo.md` en claro y oscuro.
