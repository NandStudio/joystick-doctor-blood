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
- Descarga y abre los instaladores de ViGEmBus, HidHide y DsHidMini cuando lo pides, después de comprobar quién los firmó, y cambia el modo de DsHidMini de un DualShock 3.
- Lleva un registro que se puede copiar, y puede anotar los reportes de un mando genérico para ayudar a añadir su mapa. Si la app falla, deja un archivo con el error en su carpeta.
- Español e inglés, con temas claro, oscuro y de alto contraste. Todo se puede usar con el teclado.
- Pregunta a GitHub por la última versión cada vez que se abre, y avisa cuando hay una más nueva.

## Qué necesita

- Windows 10 u 11 de 64 bits, en un procesador con AVX2.
- [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) para el mando virtual. Lo demás funciona sin él.
- [HidHide](https://github.com/nefarius/HidHide/releases), opcional, para que los juegos no vean dos mandos. La app se añade a la lista de programas que pueden ver los dispositivos ocultos, y se queda en ella. Abierta con `--no-hide`, nunca usa HidHide.

## Límites conocidos

- Lee mandos de Xbox y otros que usan XInput, el DualShock 3, el DualShock 4, el DualSense, el Switch Pro Controller y mandos USB genéricos.
- Los mandos de PlayStation, Switch y genéricos se probaron con reportes generados, un DualShock 4 virtual y reportes capturados de dos mandos genéricos. Ninguno se probó conectado todavía.
- La vibración de un juego no llega al mando mientras el virtual está encendido.
- Instalar un driver desde la app se probó hasta abrir el instalador oficial, y cambiar el modo de DsHidMini solo con sustitutos.
- Ocultar con HidHide se probó con un DualShock 4 virtual, todavía no con un mando real ni con uno de Xbox.
- Dos mandos del mismo modelo comparten perfil.
- La barra de título es la de Windows, pintada como la app en Windows 11. La app de Python dibuja la suya.
- Hasta ahora se ha probado con un mando virtual, no con uno real, y en una pantalla a escala 100 %.

## Comparada con la app de Python

La versión 0.2.3 de la app de Python frente a la 0.2.0 de esta. Cada celda es la mediana de 5 vueltas, 10 en el arranque, con la menor y la mayor entre paréntesis. Las celdas sin paréntesis salen de una sola lectura, o de una sola sesión de 10 minutos. La CPU es un porcentaje de un núcleo.

<!-- results -->
| | Python 0.2.3 | Blood |
|---|---|---|
| De abrir a ver la ventana | 1,86 s (1,83 a 2,12) | 0,37 s (0,36 a 0,63) |
| RAM, esperando un mando | 90,7 MB (90,1 a 90,9) | 68,5 MB (68,2 a 68,6) |
| RAM, mostrando un mando | 79,1 MB (78,9 a 80,7) | 70,2 MB (69,9 a 70,4) |
| RAM, con el mando virtual | 87,8 MB (86,3 a 88,2) | 70,6 MB (70,5 a 70,6) |
| Memoria reservada, con el mando virtual | 279,6 MB (277,1 a 280,8) | 195,8 MB (194,6 a 196,0) |
| CPU, esperando un mando | 1,8 % (1,1 a 2,5) | 0,7 % (0,5 a 0,9) |
| CPU, mostrando un mando | 107,6 % (107,0 a 109,7) | 4,9 % (4,2 a 5,2) |
| CPU, con el mando virtual | 109,3 % (106,5 a 109,4) | 11,5 % (8,8 a 11,9) |
| CPU, lo mismo con la ventana minimizada | 110,0 % (108,9 a 110,9) | 10,3 % (9,6 a 10,7) |
| Retraso añadido a un botón, mediana | 2,4 ms (2,3 a 2,7) | 0,6 ms (0,5 a 0,6) |
| Retraso añadido a un botón, percentil 95 | 4,8 ms (4,6 a 5,1) | 1,1 ms (1,0 a 1,1) |
| Retraso minimizada, mediana | 7,3 ms (6,9 a 7,9) | 0,5 ms (0,5 a 0,6) |
| Retraso minimizada, percentil 95 | 14,9 ms (14,7 a 15,4) | 1,1 ms (1,0 a 1,1) |
| Actualizaciones por segundo | 209 (206 a 209) | 946 (916 a 990) |
| Actualizaciones por segundo, con la ventana minimizada | 63 (63 a 63) | 948 (928 a 967) |
| RAM que suma en 10 minutos, con el mando virtual | 1,2 MB | 0,2 MB |
| Instalador | 162,9 MB | 3,3 MB |
| Disco una vez instalada | 653,4 MB | 3,6 MB |
| Archivos | 3979 | 11 |
| Arranque tras reiniciar | sin medir | sin medir |
<!-- /results -->

La app de Python lee los mandos de Xbox sin ninguna pausa, y eso ocupa un núcleo entero. Además, Windows la frena a 63 actualizaciones por segundo cuando su ventana está minimizada o tapada por otra. Las dos cosas están corregidas en [una rama](https://github.com/NandStudio/joystick-doctor/tree/fix/calibracion-remap-cpu) que todavía no está en ninguna versión. En una comparación anterior de 3 vueltas, esa rama usó un 9,7 % de un núcleo mostrando un mando y un 14,3 % con el virtual, y mantuvo 240 actualizaciones por segundo minimizada.

Parte de la diferencia de retraso es una elección: con el mando virtual encendido, esta app copia el real 1000 veces por segundo, y la de Python, 250. Puesta a 1000, la app de Python corregida llegó a 645 actualizaciones por segundo, con 2,0 ms de retraso y entre un 23 y un 27 % de un núcleo (2 vueltas).

Medido el 1 de enero de 2027 con `tools/measure.ps1`, que escribe todas las lecturas en [bench/results.csv](bench/results.csv): Ryzen 7 5700X3D, GTX 1660 SUPER, Windows 11 compilación 26300, las dos ventanas a 1280 por 800. `tools/latency` crea un mando virtual, cambia un botón 200 veces por vuelta (1000 por app) y espera a verlo en el que crea la app, así que no incluye el retraso de un mando USB ni el de la pantalla. No se perdió ningún cambio. El método en sí añade 0,04 ms. Para el arranque y las filas sin mando virtual se usó la app de Python instalada. Las filas con mando virtual la ejecutan desde su código, sin ocultar el mando real, y esta app se abrió con `--no-hide`. La memoria tras horas de uso no se ha medido.

## Compilarla

Hacen falta Blood 0.0.30, LLVM 23 (`clang` y `lld-link`) y las herramientas de C++ de Visual Studio con un SDK de Windows. `.github/setup.ps1` descarga los mismos Blood y LLVM que usan las comprobaciones:

```powershell
.github\setup.ps1 -Root C:\toolchain
$env:PATH = "C:\toolchain\blood\bin;C:\toolchain\llvm\bin;$env:PATH"
$env:BLOOD_CC = "C:\toolchain\llvm\bin\clang.exe"
blood build joystick_doctor.main -o joystick-doctor.exe
```

`tools/package.ps1` crea el instalador y el zip. Necesita Inno Setup 6.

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
| `tools` | La comparación con la app de Python y el empaquetado. |
| `bench` | Todas las lecturas de esa comparación. |

## Licencia

[GPL-3.0](LICENSE). El código y las fuentes de terceros están en [THIRD-PARTY.md](THIRD-PARTY.md) y [BLOOD-NOTICES.md](BLOOD-NOTICES.md).
