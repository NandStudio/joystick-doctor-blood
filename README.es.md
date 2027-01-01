# Joystick Doctor en Blood

[English](README.md)

Una app de Windows que revisa un mando, lo corrige y entrega a los juegos la versión corregida como un mando virtual de Xbox 360. Es la app de Python [joystick-doctor](https://github.com/NandStudio/joystick-doctor) portada a [Blood](https://github.com/anomalyco/blood), ventana incluida.

![La pantalla de diagnóstico](.github/screenshot.png)

## Qué hace

- Muestra en vivo los sticks, los gatillos y los botones, leídos 250 veces por segundo, o 1000 con el mando virtual encendido.
- Diagnostica un mando en 12 segundos: deriva, hasta dónde llegan los sticks y el recorrido de los gatillos.
- Mide sus límites reales en cinco pasos guiados.
- Ajusta la zona muerta y la curva de respuesta de cada stick y gatillo.
- Sustituye combinaciones de botones por otros botones.
- Guarda un perfil por modelo de mando. La primera vez copia los perfiles y ajustes de la app de Python, que quedan como estaban.
- Español e inglés, con temas claro, oscuro y de alto contraste. Todo se puede usar con el teclado.

## Qué necesita

- Windows 10 u 11 de 64 bits, en un procesador con AVX2.
- [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) para el mando virtual. Lo demás funciona sin él.
- [HidHide](https://github.com/nefarius/HidHide/releases), opcional, para que los juegos no vean dos mandos. La app se añade a la lista de programas que pueden ver los dispositivos ocultos, y se queda en ella. Abierta con `--no-hide`, nunca usa HidHide.

## Límites conocidos

- Lee mandos de Xbox y otros que usan XInput, el DualShock 3, el DualShock 4, el DualSense, el Switch Pro Controller y mandos USB genéricos.
- Los mandos de PlayStation, Switch y genéricos se probaron con reportes generados, un DualShock 4 virtual y reportes capturados de dos mandos genéricos. Ninguno se probó conectado todavía.
- Ocultar con HidHide se probó con un DualShock 4 virtual, todavía no con un mando real ni con uno de Xbox.
- Dos mandos del mismo modelo comparten perfil.
- La barra de título es la de Windows, pintada como la app en Windows 11. La app de Python dibuja la suya.
- Hasta ahora se ha probado con un mando virtual, no con uno real.

## Comparada con la app de Python

Cada celda es la mediana de 3 vueltas, 6 en el arranque, con la menor y la mayor entre paréntesis. La CPU es un porcentaje de un núcleo. La primera columna se midió aparte el mismo día: 5 vueltas, 10 en el arranque y 4 con la ventana minimizada, que se muestran de menor a mayor.

| | Python 0.2.3 | Python con los arreglos | Blood |
|---|---|---|---|
| De abrir a ver la ventana | 1,95 s | 1,95 s (1,89 a 2,21) | 0,59 s (0,56 a 0,88) |
| RAM, esperando un mando | 90,8 MB | 90,0 MB (90,0 a 91,3) | 67,6 MB (67,6 a 67,8) |
| RAM, mostrando un mando | 79,9 MB | 79,6 MB (79,2 a 79,7) | 68,6 MB (68,6 a 68,8) |
| RAM, con el mando virtual | 87,7 MB | 87,5 MB (86,4 a 87,7) | 68,9 MB (68,8 a 69,3) |
| Memoria reservada, con el mando virtual | 279,7 MB | 279,8 MB (279,7 a 281,0) | 190,9 MB (189,9 a 191,3) |
| CPU, esperando un mando | 1,6 % | 1,9 % (1,6 a 2,5) | 0,3 % (0,3 a 0,6) |
| CPU, mostrando un mando | 108,2 % | 9,7 % (8,7 a 10,9) | 5,0 % (5,0 a 6,2) |
| CPU, con el mando virtual | 111,2 % | 14,3 % (10,6 a 18,7) | 8,1 % (5,9 a 8,7) |
| Retraso añadido a un botón, mediana | 2,9 ms | 3,0 ms (3,0 a 3,1) | 0,5 ms (0,5 a 0,6) |
| Retraso añadido a un botón, percentil 95 | 5,0 ms | 5,5 ms (5,4 a 5,6) | 1,1 ms (1,1 a 1,1) |
| Lo mismo con la ventana minimizada, mediana | 2,8 a 6,7 ms | 3,2 ms (3,1 a 3,3) | 0,6 ms (0,5 a 0,6) |
| Actualizaciones por segundo | 210 | 240 (239 a 240) | 985 (967 a 989) |
| Actualizaciones por segundo, con la ventana minimizada | 65 a 211 | 240 (239 a 240) | 976 (916 a 990) |
| Disco, sin el instalador | 653,4 MB | 659,9 MB | 2,4 MB, 1 archivo |

La versión 0.2.3 de la app de Python lee los mandos de Xbox sin ninguna pausa, y eso ocupa un núcleo entero. En 2 de sus 4 vueltas con la ventana minimizada también bajó a 65 actualizaciones por segundo. La segunda columna tiene las dos cosas corregidas, en una rama que aún no está publicada.

Parte de la diferencia de retraso es una elección: con el mando virtual encendido, esta app copia el real 1000 veces por segundo, y la de Python, 250. Puesta a 1000, la app de Python corregida llegó a 645 actualizaciones por segundo, con 2,0 ms de retraso y entre un 23 y un 27 % de un núcleo (2 vueltas).

Medido el 1 de enero de 2027 con `tools/measure.ps1`: Ryzen 7 5700X3D, GTX 1660 SUPER, Windows 11 compilación 26300. `tools/latency` crea un mando virtual, cambia un botón 120 veces por vuelta (200 en la primera columna) y espera a verlo en el que crea la app, así que no incluye el retraso de un mando USB ni el de la pantalla. El método en sí añade 0,04 ms. Las filas del mando virtual ejecutan la app de Python desde su código, sin ocultar el mando real. El arranque tras reiniciar y la memoria tras horas de uso no se han medido.

## Compilarla

Hacen falta Blood 0.0.30, LLVM 23 (`clang` y `lld-link`) y las herramientas de C++ de Visual Studio con un SDK de Windows. `.github/setup.ps1` descarga los mismos Blood y LLVM que usan las comprobaciones:

```powershell
.github\setup.ps1 -Root C:\toolchain
$env:PATH = "C:\toolchain\blood\bin;C:\toolchain\llvm\bin;$env:PATH"
$env:BLOOD_CC = "C:\toolchain\llvm\bin\clang.exe"
blood build joystick_doctor.main -o joystick-doctor.exe
```

Las pruebas que necesitan el driver o un mando llevan etiqueta:

```powershell
blood test --skip-tag driver,pad
$env:BLOOD_JOBS = 1; blood test --tag driver
```

## Cómo está organizada

| Carpeta | Contenido |
|---|---|
| `pad_core` | Calibración, curvas, diagnóstico y reglas de botones. Sin acceso al sistema. |
| `pad_io` | XInput, ViGEmBus, el temporizador y las demás llamadas a Windows. |
| `joystick_doctor` | La ventana, el bucle de lectura y los archivos. |
| `fixtures` | Resultados del código de Python con los que comparan las pruebas. Los escribe `tools/export_fixtures.py`. |
| `tools` | La comparación con la app de Python. |

## Licencia

[GPL-3.0](LICENSE). El código y las fuentes de terceros están en [THIRD-PARTY.md](THIRD-PARTY.md) y [BLOOD-NOTICES.md](BLOOD-NOTICES.md).
