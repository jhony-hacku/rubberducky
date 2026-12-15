# RubberDucky — compilador web + lector mínimo

Proyecto para Arduino Pro Micro / Leonardo (ATmega32u4) que ejecuta payloads de
teclado (estilo DuckyScript) leyéndolos desde una tarjeta SD.

La idea central: **el intérprete no vive en el microcontrolador**. Un compilador
web convierte el DuckyScript al formato plano `DuckyFlat`, y el Arduino solo
ejecuta ese formato línea por línea. Así el Pro Micro queda casi sin carga de RAM
(no hay variables, ni evaluador de expresiones, ni control de flujo a bordo).

> **Uso previsto:** equipos propios, un laboratorio aislado (máquinas virtuales
> que controlas) o pruebas de seguridad **autorizadas por escrito**. Inyectar
> pulsaciones en equipos ajenos sin permiso es ilegal.

## Estructura

```
rubberducky/
├── README.md
├── firmware/
│   └── rubberducky_reader/
│       └── rubberducky_reader.ino   Lector mínimo (ejecuta DuckyFlat)
├── web/
│   └── index.html                   DuckyScript Studio (compila/valida/simula)
├── docs/
│   └── formato.md                   Especificación del formato DuckyFlat
└── tests/
    ├── demo.ducky                   Script de prueba en DuckyScript
    ├── demo.compiled.txt            Su salida compilada (referencia)
    └── README.md
```

## Flujo de trabajo

1. Abre `web/index.html` en el navegador (o la versión publicada en claude.ai).
2. Escribe tu DuckyScript, pulsa **Validar** y **Simular** para revisarlo.
3. Pulsa **Compilar**: obtienes el formato `DuckyFlat`.
4. Guarda esa salida en la raíz de la SD como `1.txt` (o `2.txt` si usas el switch).
5. Sube `firmware/rubberducky_reader/rubberducky_reader.ino` al Pro Micro una sola
   vez. A partir de ahí, para cambiar el payload solo reemplazas el `.txt` de la SD.

## Conexión de la SD (SPI del Pro Micro)

| Módulo SD | Pro Micro |
|-----------|-----------|
| MISO | 14 |
| MOSI | 16 |
| SCK  | 15 |
| CS   | 10 |
| VCC  | 5V (módulo con regulador) |
| GND  | GND |

## Switch opcional de 2 posiciones

Permite elegir entre `1.txt` y `2.txt`. En el `.ino`, descomenta `SW_PIN`, el
`pinMode(...)` de `setup()` y el bloque "MODO CON SWITCH" de `loop()`. Conexión:
un extremo del switch al pin elegido y el otro a GND (usa `INPUT_PULLUP`).

## Layout del teclado

El lector arranca con `KeyboardLayout_es_ES`. Si el PC destino usa otra
distribución, los símbolos (`@ \ | # ~ { } [ ]`, tildes, ñ) saldrán cambiados.
Ajusta el layout en `Keyboard.begin(...)` según el caso.

## Notas de versión

Este repo reemplaza el intérprete embebido anterior (que corría dentro del micro)
por la arquitectura compilador-web + lector. El intérprete sigue existiendo como
simulador dentro de la web, para validar y simular antes de compilar.
