# Velocímetro de Bicicleta IoT — STM32 B-L475E-IOT01A1

Trabajo práctico en grupo para la asignatura **Sistemas Digitales y Aplicaciones** — *Máster Universitario en Internet de las Cosas (UC3M)*.

## Equipo — Grupo B
- **Jared Arroyo Martín**
- **Sally Soledad Castro Martin**
- **Sofía Perales Díez**

## Descripción
Diseño e implementación de un velocímetro inteligente para bicicleta basado en la placa de desarrollo **STM32 B-L475E-IOT01A1** (STM32L475VGT6), con comunicación **Bluetooth Low Energy (BLE)** hacia una aplicación cliente para la configuración del diámetro de rueda, control del modo entrenamiento y visualización de métricas en tiempo real:

- Velocidad instantánea (`km/h`)
- Velocidad media (`km/h`)
- Distancia total recorrida (`km`)
- Temperatura ambiente (`°C`) *(sensor integrado HTS221)*
- Tiempo de entrenamiento (`hh:mm:ss`)

## Estructura del Repositorio
```text
VelocimetroBicicleta/
├── docs/                           # Análisis de requisitos, arquitectura, pruebas, memoria y presentación
│   ├── ESTRATEGIA_Y_REQUERIMIENTOS.md
│   ├── PRUEBAS_Y_VALIDACION.md
│   ├── MEMORIA_ENTREGA.md
│   └── PRESENTACION_5MIN.md
├── scripts/
│   └── empaquetar_entrega.ps1      # Generador del fichero ZIP final para Aula Global
├── firmware/                       # Proyecto STM32Cube (CMake + VS Code) para B-L475E-IOT01A1
│   ├── App/                        # Módulos propios: env_sensor, wheel_sensor, speedometer, cmd_parser, ble_*
│   └── Core/                       # Arranque, interrupciones, MSP y main.c
├── client/                         # Web App PWA con Web Bluetooth (BLE NUS)
│   ├── index.html
│   ├── manifest.json
│   ├── icon.svg
│   └── README.md
├── .vscode/                        # Tareas CMake/Flash y configuración de depuración ST-LINK
├── .gitignore
└── README.md
```

## Aplicación Web Bluetooth (PWA)
- **URL (GitHub Pages)**: `https://eljarete.github.io/VelocimetroBicicleta/client/` *(Chrome Android / Desktop)*
- **Prueba local**: `python -m http.server 8000` → `http://localhost:8000/client/`
- **Plan B móvil**: **Serial Bluetooth Terminal** (Android, pestaña *Bluetooth LE* → `STM32-Velocimetro`)

## Entorno de Desarrollo
- **Hardware**: STMicroelectronics `B-L475E-IOT01A1` (STM32L475VGT6 + SPBTLE-RF BLE + HTS221) + módulo Hall **KY-003** (`D2` / `PD14`)
- **IDE**: Visual Studio Code + extensión oficial **STM32Cube for VS Code**
- **Toolchain**: CMake + Ninja + ARM GCC (`14.3.1`) + STM32CubeProgrammer (`STM32Cube_FW_L4_V1.18.2`)

## Documentación
- [docs/MEMORIA_ENTREGA.md](docs/MEMORIA_ENTREGA.md) — **memoria técnica de entrega**, versiones exactas y guía de instalación reproducible para el profesor.
- [docs/PRESENTACION_5MIN.md](docs/PRESENTACION_5MIN.md) — guion de la **defensa oral de 5 minutos**, vídeo de backup (< 1 min) y banco de 12 preguntas del tribunal.
- [docs/ESTRATEGIA_Y_REQUERIMIENTOS.md](docs/ESTRATEGIA_Y_REQUERIMIENTOS.md) — análisis de requisitos, mapeo de hardware, arquitectura software y perfil BLE GATT (NUS).
- [docs/PRUEBAS_Y_VALIDACION.md](docs/PRUEBAS_Y_VALIDACION.md) — montaje físico del KY-003, tablas de calibración (`SIM <rps>`), validación de temperatura y matriz de robustez.
- [client/README.md](client/README.md) — instrucciones de despliegue y uso de la Web App PWA.
- [scripts/empaquetar_entrega.ps1](scripts/empaquetar_entrega.ps1) — genera `Entrega_GrupoB_VelocimetroBicicleta.zip` para Aula Global.
