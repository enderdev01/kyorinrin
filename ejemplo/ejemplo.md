---
title: Guía de prueba
autora: Equipo Onilabs
tags:
  - markdown
  - lectura
---

# Todo lo que cabe en un Markdown

Este documento reúne **cada formato** que Kyorinrin sabe leer: texto en *cursiva*, en **negrita**, ***las dos a la vez***, ~~tachado~~, ==resaltado==, `código en línea`, con <sub>índices</sub> y E = mc<sup>2</sup>. También enlaces como [el sitio de CommonMark](https://commonmark.org), otros [documentos](segundo.md) y saltos a [las tablas](#tablas).

> La claridad es la cortesía del filósofo.
>
> > Y una cita puede llevar otra dentro.

## Listas

- Un punto sencillo
- Otro con más texto, para ver cómo se acomoda cuando la línea no cabe entera en la columna y tiene que bajar
  - Uno de segundo nivel
    - Y uno de tercero
- El último

1. Primero se abre el archivo
2. Luego se lee
3. Y se cierra

- [x] Leer el documento
- [x] Dibujar los diagramas
- [ ] Imprimirlo

## Avisos

> [!NOTE]
> Información que conviene saber aunque se lea por encima.

> [!TIP]
> Con `Ctrl +` o `⌘ +` la letra crece.

> [!IMPORTANT]
> Nada sale de tu equipo: la app no se conecta a internet.

> [!WARNING]
> Las imágenes de la web enseñan su nombre en vez de cargarse.

> [!CAUTION] Con título propio
> Esta acción no se puede deshacer.

## Tablas

| Formato | Se ve | Ejemplo | Peso |
|:--------|:-----:|---------|-----:|
| Tabla | Sí | `a \| b` | 12 |
| Diagrama | Sí | flujo, secuencia, estados, clases, entidades | 340 |
| Fórmula | Sí | $a^2 + b^2 = c^2$ | 8 |

## Código

```rust
// Suma los pares de una lista.
pub fn pares(xs: &[u32]) -> u32 {
    let nombre = "suma";
    xs.iter().filter(|x| *x % 2 == 0).sum()
}
```

```diff
- let color = "rojo"
+ let color = "azul"
```

## Fórmulas

La solución de $ax^2 + bx + c = 0$ es:

$$
x = \frac{-b \pm \sqrt{b^2 - 4ac}}{2a}
$$

$$\sum_{i=1}^{n} i = \frac{n(n+1)}{2}$$

## Diagramas

```mermaid
flowchart LR
    A[Archivo .md] --> B{¿Tiene diagramas?}
    B -->|Sí| C[Dibujarlos]
    B -->|No| D[Repartir el texto]
    C --> E((Leer))
    D -.-> E
```

```mermaid
sequenceDiagram
    participant P as Persona
    participant K as Kyorinrin
    participant D as Disco
    P->>K: Suelta un archivo
    K->>D: Lee el Markdown
    D-->>K: Texto
    K-->>P: Página lista
```

```mermaid
pie title En qué se va el tiempo
    "Leer" : 62
    "Buscar" : 23
    "Escribir" : 15
```

```mermaid
stateDiagram-v2
    [*] --> Vacio
    Vacio --> Leyendo : abrir
    Leyendo --> Leyendo : enlace
    Leyendo --> [*] : cerrar
```

```mermaid
classDiagram
    Documento "1" *-- "muchos" Bloque
    Bloque <|-- Tabla
    Bloque <|-- Codigo
    class Bloque {
      +marco
      +dibujar()
    }
```

```mermaid
erDiagram
    CLIENTE ||--o{ PEDIDO : hace
    PEDIDO ||--|{ LINEA : contiene
    CLIENTE {
        string nombre
        string correo
    }
```

```mermaid
mindmap
  root((Markdown))
    Texto
      Negrita
      Cursiva
    Bloques
      Listas
      Tablas
    Gráficas
```

```mermaid
gantt
    title Plan de la versión 1
    dateFormat YYYY-MM-DD
    section Lectura
    Analizar          :done, a1, 2026-01-05, 12d
    Repartir          :a2, after a1, 14d
    section Dibujo
    Diagramas         :crit, b1, 2026-01-20, 18d
    Versión lista     :milestone, 2026-02-10, 0d
```

```mermaid
xychart-beta
    title "Documentos leídos"
    x-axis [ene, feb, mar, abr, may, jun]
    y-axis "Miles" 0 --> 100
    bar [22, 35, 48, 61, 70, 92]
    line [18, 30, 45, 55, 72, 88]
```

```mermaid
gitGraph
    commit
    branch nueva
```

## Imágenes y HTML

![Una imagen junto al documento](paisaje.png)

![Dibujo en SVG](forma.svg) ![Insignia de la web](https://img.shields.io/badge/estado-listo-green)

<div align="center">
<h3>Un título centrado</h3>
Pulsa <kbd>Ctrl</kbd> + <kbd>O</kbd> para abrir.<br>Y esto va en otra línea.
</div>

<details>
<summary>Un apartado que se despliega</summary>

En Kyorinrin siempre está a la vista.

</details>

---

Una afirmación con nota al pie[^1] y otra más[^larga]. :rocket:

[^1]: La nota se lee al final.
[^larga]: Con **formato** y un [enlace](https://example.com).
