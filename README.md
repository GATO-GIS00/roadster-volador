# roadster-volador

Simulación de los sistemas del Tesla Roadster: gas frío, COPV, succión y PID 🐱

## Qué es

Un simulador en **C++17** con **[raylib](https://www.raylib.com/)** del Tesla Roadster "volador". raylib solo se usa para la ventana, el render, la cámara y el teclado; **el motor de física está escrito a mano**, sin librerías de física.

Sistemas que se simularán:

- **Gas frío**: propulsores de gas frío para elevar y maniobrar el coche.
- **COPV**: los depósitos a presión (Composite Overwrapped Pressure Vessels) que almacenan ese gas.
- **Succión**: el sistema de succión del coche.
- **PID**: el controlador PID que estabiliza la actitud y la altura.

Estado actual: cuerpo rígido 3D (2.350 kg), 4 ruedas con suspensión y agarre máximo de 1 g, choques de la carrocería y un escenario con suelo, rampa, túnel y un camión de 4,1 m. Los sistemas de arriba todavía no están.

## Estructura

```text
src/
  main.cpp              bucle principal, paso de física fijo (1/120 s), cámara, HUD
  world.h/.cpp          escenario de cajas: suelo, rampa, túnel, camión; rayos y dibujo
  physics/
    math3d.h            vectores, cuaterniones y matrices 3x3
    rigidbody.h/.cpp    cuerpo rígido: fuerzas, pares e integración
    wheels.h/.cpp       suspensión y neumáticos de las 4 ruedas
    contacts.h/.cpp     choques de la carrocería con el escenario
assets/roadster.glb     modelo 3D del coche (+X adelante, +Y arriba)
model/                  fuente Blender del modelo y su validador
```

## Cómo compilar en Windows

Necesitas **CMake 3.16+** y un compilador C++17. La primera configuración descarga raylib 5.5 con `FetchContent`, así que hace falta conexión a internet.

### Con MinGW (por ejemplo, WinLibs o MSYS2)

```bash
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
build\roadster_volador.exe
```

(Con Ninja instalado también vale `-G Ninja`.)

### Con Visual Studio 2022

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\roadster_volador.exe
```

O abre la carpeta directamente en Visual Studio ("Abrir carpeta"), que detecta el `CMakeLists.txt`.

Después de compilar, `assets/` se copia junto al ejecutable automáticamente.

## Controles

| Tecla | Acción |
|---|---|
| W | Acelerar |
| S | Frenar / marcha atrás |
| A / D | Girar a la izquierda / derecha |
| R | Reiniciar |

El HUD muestra la velocidad, la aceleración en g y la altura.

## Créditos

Modelo 3D del coche: [0GiS0/tesla-roadster-demo](https://github.com/0GiS0/tesla-roadster-demo) (licencia MIT). El aviso de copyright se conserva en [LICENSE](LICENSE) y el README original en [docs/README-original.md](docs/README-original.md).
