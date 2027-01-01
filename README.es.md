# Joystick Doctor en Blood

[English](README.md)

Una app de Windows que revisa un mando, lo corrige y entrega a los juegos la versión corregida como un mando virtual de Xbox 360. Es la app de Python [joystick-doctor](https://github.com/NandStudio/joystick-doctor) portada a [Blood](https://github.com/anomalyco/blood), ventana incluida.

![La pantalla de diagnóstico](.github/screenshot.png)

## Qué hace

- Muestra en vivo los sticks, los gatillos y los botones, leídos 250 veces por segundo.
- Diagnostica un mando en 12 segundos: deriva, hasta dónde llegan los sticks y el recorrido de los gatillos.
- Mide sus límites reales en cinco pasos guiados.
- Ajusta la zona muerta y la curva de respuesta de cada stick y gatillo.
- Sustituye combinaciones de botones por otros botones.
- Guarda un perfil por modelo de mando. La primera vez copia los perfiles y ajustes de la app de Python, que quedan como estaban.
- Español e inglés, con temas claro, oscuro y de alto contraste. Todo se puede usar con el teclado.

## Qué necesita

- Windows 10 u 11 de 64 bits, en un procesador con AVX2.
- [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) para el mando virtual. Lo demás funciona sin él.

## Límites conocidos

- Lee mandos de Xbox y otros que usan XInput. Los de PlayStation, Switch y genéricos que admite la app de Python aún no están portados.
- No oculta el mando real, así que algunos juegos ven dos.
- Con varios mandos conectados lee el primero que da Windows, y aún no se puede elegir otro.
- Dos mandos del mismo modelo comparten perfil.
- Hasta ahora se ha probado con un mando virtual, no con uno real.

## Comparada con la app de Python

Cada celda es la mediana de 5 vueltas, 10 en el arranque, con la menor y la mayor entre paréntesis. La CPU es un porcentaje de un núcleo.

| | Python 0.2.3 | Blood 0.1.0 |
|---|---|---|
| De abrir a ver la ventana | 1,95 s (1,88 a 2,17) | 0,58 s (0,56 a 0,87) |
| RAM, esperando un mando | 90,8 MB (90,6 a 91,2) | 99,7 MB (99,6 a 99,7) |
| RAM, mostrando un mando | 79,9 MB (79,4 a 80,7) | 100,6 MB (100,5 a 100,7) |
| RAM, con el mando virtual | 87,7 MB (87,0 a 89,0) | 101,2 MB (100,9 a 101,4) |
| Memoria reservada, con el mando virtual | 279,7 MB (279,4 a 280,8) | 240,5 MB (239,5 a 241,5) |
| CPU, esperando un mando | 1,6 % (1,2 a 2,2) | 3,4 % (2,2 a 4,4) |
| CPU, mostrando un mando | 108,2 % (106,0 a 110,8) | 5,0 % (4,1 a 5,3) |
| CPU, con el mando virtual | 111,2 % (111,0 a 113,6) | 4,4 % (3,4 a 6,5) |
| Retraso añadido a un botón, mediana | 2,9 ms (2,6 a 3,1) | 2,0 ms (1,9 a 2,1) |
| Retraso añadido a un botón, percentil 95 | 5,0 ms (4,9 a 5,1) | 3,9 ms (3,7 a 3,9) |
| Actualizaciones por segundo | 210 (209 a 210) | 250 (250 a 250) |
| Disco, sin el instalador | 653,4 MB, 3977 archivos | 2,4 MB, 1 archivo |

La app de Python usa menos RAM, y menos CPU mientras espera. Su alto uso de CPU con un mando viene de leer los de Xbox sin ninguna pausa.

Medido el 1 de enero de 2027 con `tools/measure.ps1`: Ryzen 7 5700X3D, GTX 1660 SUPER, Windows 11 compilación 26300. `tools/latency` crea un mando virtual, cambia un botón 200 veces por vuelta y espera a verlo en el que crea la app, así que no incluye el retraso de un mando USB ni el de la pantalla. El método en sí añade 0,04 ms. Las filas del mando virtual ejecutan la app de Python desde su código, sin ocultar el mando real. Con el mando virtual encendido 10 minutos, la memoria de ninguna de las dos creció. El arranque tras reiniciar y la memoria tras horas de uso no se han medido.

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
