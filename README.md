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

La tira de colores de la derecha marca por dónde vas, y se arrastra. Un documento nunca hace que la app se conecte a internet: las imágenes de la web enseñan su nombre.

## Varios documentos

Abre, suelta o pega los que quieras: con más de uno, sale a la izquierda la lista de los abiertos. Un punto marca los que tienen cambios sin guardar, y cambiar de uno a otro no los pierde. Los enlaces y los documentos de una carpeta se abren en el sitio del que lees, para no llenar la lista.

## Carpetas

Abre o suelta una carpeta y sus Markdown salen en árbol a la izquierda, con las subcarpetas que tengan alguno. Arriba se lee en cuál estás. Empieza por el README, si lo hay.

Se saltan las carpetas ocultas, `node_modules` y los enlaces a otras carpetas, y se enseñan hasta 2000 documentos.

## Editar

Con `⌘E` el Markdown aparece a la izquierda y la página, a la derecha, cambia mientras escribes. Al desplazar uno de los dos lados, el otro lo acompaña.

![El editor](docs/editor.png)

Tu archivo solo cambia cuando pulsas `⌘S`; arriba se lee si falta guardar o a qué hora se guardó. Mientras tanto se guarda una copia de seguridad en tu equipo: si sales sin guardar, o la app se cierra sola, al abrirla sigue todo donde estaba. Al cerrar un documento con cambios, pregunta.

Si otro programa cambia el archivo que tienes abierto (un agente, por ejemplo), lo ves al momento, sin volver a abrirlo. Si tú tenías cambios sin guardar, los tuyos se quedan y la app te avisa. Un archivo que no esté en UTF-8 solo se puede leer.

## Tema

Sigue el claro u oscuro del sistema. Para elegirlo tú, pulsa **Automático**, al pie de la barra lateral o en la esquina del inicio: cada clic cambia de tema, y se recuerda.

## Actualizaciones

Cuando hay una versión nueva, la mascota se asoma en una esquina (por un lado, a pantalla completa) con un botón; al pulsarlo se descarga, se comprueba su firma y la app se cambia sola. Si la hay al abrir y todavía no has tocado nada, se actualiza sin preguntar. Lo que no hayas guardado sigue ahí después.

Es lo único para lo que se conecta: a GitHub, a buscar versiones y descargarlas. No envía nada de tus documentos ni de ti; GitHub ve tu dirección IP, como en cualquier descarga.

## Instalar en Mac

Necesitas un Mac con Apple Silicon (M1 o posterior) y macOS 15 o más nuevo.

1. Descarga el `.dmg` de la [página de versiones](https://github.com/enderdev01/kyorinrin/releases) y arrastra Kyorinrin a **Aplicaciones**. Abierta desde el `.dmg` no puede actualizarse sola.
2. Ábrela. macOS avisará de que no puede verificarla, porque **no está firmada con una cuenta de pago de Apple**. Cierra el aviso.
3. Ve a **Ajustes del Sistema › Privacidad y seguridad**, baja hasta el final, pulsa **Abrir igualmente** y confirma. [Así lo explica Apple](https://support.apple.com/en-us/102445).

## Instalar en Windows

Necesitas Windows 11 de 64 bits. No pide ser administrador.

- **Sin instalar:** descarga el `.exe` de la [página de versiones](https://github.com/enderdev01/kyorinrin/releases) y ábrelo.
- **Instalado para tu cuenta:** descarga el `.zip` de Windows, descomprímelo entero y haz doble clic en `Instalar.cmd`. Sale en el menú Inicio y se quita desde **Configuración › Aplicaciones**.

El `.exe` no está firmado: la primera vez Windows avisa de «editor desconocido».

## Atajos

En Windows, `Ctrl` en vez de `⌘`.

| Tecla | Hace |
|---|---|
| `⌘N` | Escribir un documento nuevo |
| `⌘O` | Abrir documentos o una carpeta (en Windows, la carpeta tiene su propio botón) |
| `⌘E` | Editar, o volver a leer |
| `⌘S` | Guardar |
| `⌘V` | Leer el Markdown que copiaste, sea texto o archivo |
| `⌘W` | Cerrar el documento |
| `Ctrl` `Tab` | Pasar al siguiente documento abierto; con `Mayús`, al anterior |
| `⌘+` `⌘−` `⌘0` | Tamaño de letra |
| `⌘C` `⌘A` | Copiar, elegir todo |
| `⌘[` | Volver al documento anterior |
| `⌥↓` `⌥↑` | Documento siguiente o anterior de la carpeta |
| `Espacio`, flechas, `Inicio`, `Fin` | Moverse |

## Compilar

Hace falta [Blood](https://github.com/anomalyco/blood) 0.0.28.

- `./check.sh` revisa y prueba.
- `./build.sh` arma `build/Kyorinrin.app`; `./release.sh` arma y firma lo que se publica.
- `.\windows\compilar.ps1` compila `windows\Kyorinrin.exe`, e `Instalar.cmd` lo instala en tu cuenta.
- `./shots.sh CARPETA` fotografía `ejemplo/ejemplo.md` en claro y oscuro.
