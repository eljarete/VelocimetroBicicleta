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
├── docs/                           # Análisis de requisitos, arquitectura, guía de instalación y presentación
│   └── ESTRATEGIA_Y_REQUERIMIENTOS.md
├── firmware/                       # Proyecto STM32Cube (CMake + VS Code) para B-L475E-IOT01A1
├── client/                         # Aplicación cliente BLE (móvil / Web Bluetooth)
├── .gitignore
└── README.md
```

## Entorno de Desarrollo
- **Hardware**: STMicroelectronics `B-L475E-IOT01A1` (STM32L475VGT6 + SPBTLE-RF BLE + HTS221)
- **IDE**: Visual Studio Code + extensión oficial **STM32Cube for VS Code**
- **Toolchain**: STM32CubeCLT / STM32CubeMX (CMake + ARM GCC + ST-LINK)

## Documentación
Consulta [docs/ESTRATEGIA_Y_REQUERIMIENTOS.md](docs/ESTRATEGIA_Y_REQUERIMIENTOS.md) para el análisis completo de requisitos, mapeo de hardware, arquitectura software, perfil BLE GATT y plan de implementación por fases.
