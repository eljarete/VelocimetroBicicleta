# Memoria Técnica de Entrega — Velocímetro de Bicicleta IoT

**Asignatura**: Sistemas Digitales y Aplicaciones  
**Titulación**: Máster Universitario en Internet de las Cosas (UC3M)  
**Grupo B**:
- Jared Arroyo Martín
- Sally Soledad Castro Martin
- Sofía Perales Díez

**Repositorio GitHub**: https://github.com/eljarete/VelocimetroBicicleta  
**Aplicación Web Bluetooth (PWA)**: https://eljarete.github.io/VelocimetroBicicleta/client/

---

## 1. Plataforma Utilizada y Versiones Exactas

| Componente | Herramienta / Paquete | Versión |
|---|---|---|
| **IDE** | Visual Studio Code | Extensión oficial **STM32Cube for VS Code** `3.12.0` |
| **Extensiones STM32Cube** | `stm32cube-ide-core` / `build-cmake` / `debug-stlink-gdbserver` | `1.6.0` / `1.48.0` / `1.6.0` |
| **Compilador cruzado** | ARM GNU Toolchain (`arm-none-eabi-gcc`) | `14.3.1` *(incluido en STM32CubeIDE `2.2.0`)* |
| **Sistema de compilación** | CMake + Ninja | `4.4.3+st.1` / `1.13.2+st.1` |
| **Programador / Flasher** | STM32CubeProgrammer (`STM32_Programmer_CLI`) | `2.24.0+st.1` |
| **Paquete Firmware ST** | `STM32Cube_FW_L4` (HAL, CMSIS, BSP `B-L475E-IOT01A`, `ble_core`) | `V1.18.2` |
| **Cliente principal** | Web App PWA (HTML/CSS/JS + **Web Bluetooth API**) | Sin dependencias externas |
| **Cliente alternativo** | **Serial Bluetooth Terminal** (Android, modo BLE NUS) | Plan B / depuración |

---

## 2. Guía de Instalación Reproducible

### 2.1 Placa y Hardware Utilizado
- **Placa principal**: STMicroelectronics **`B-L475E-IOT01A1`** (Discovery Kit IoT Node)
  - Microcontrolador: **STM32L475VGT6** (ARM Cortex-M4F @ `80 MHz`, FPU hardware, `1 MB` Flash, `128 KB` SRAM).
  - Módulo BLE integrado: **SPBTLE-RF** (BlueNRG-MS, BLE 4.1) por `SPI3`.
  - Sensor ambiental integrado: **HTS221** (temperatura y humedad) por `I2C2`.
  - Depurador integrado: **ST-LINK/V2-1** (SWD + Virtual COM Port por `USART1`).
- **Hardware externo**:
  - **Módulo sensor de efecto Hall KY-003** (interruptor unipolar A3144/44E con LED indicador y *pull-up*).
  - **1 imán permanente** fijado en la rueda (orientando el **polo sur** hacia la cara marcada del A3144).
  - *Opcional de respaldo*: módulo Hall analógico **KY-035** (no utilizado en la versión final).
- **Dispositivo cliente**: smartphone Android (Google Chrome) o PC (Google Chrome / Microsoft Edge) con Bluetooth LE.

### 2.2 Tabla Completa de Conexiones y Pinout

| Componente | Señal | Pin STM32L475 | Header / Ubicación | Configuración |
|---|---|---|---|---|
| **KY-003** (Hall externo) | `S` (OUT) | `PD14` | Arduino `D2` | `GPIO_MODE_IT_FALLING`, *pull-up* interno, 5V-tolerant (`FT`), debounce `30 ms` |
| **KY-003** (Hall externo) | `+` (VCC) | `3.3 V` *(o `5 V`)* | Arduino `3V3` / `5V` | Alimentación del módulo |
| **KY-003** (Hall externo) | `-` (GND) | `GND` | Arduino `GND` | Masa común |
| **Botón `USER`** (simulador) | `B1` | `PC13` | Integrado (azul) | `GPIO_MODE_IT_FALLING`, debounce `120 ms` |
| **HTS221** (Temp/HR) | `SCL` / `SDA` | `PB10` / `PB11` | Integrado (`I2C2`) | ODR `1 Hz`, BDU activo, `WHO_AM_I = 0xBC` |
| **SPBTLE-RF** (BLE) | `SCK / MISO / MOSI` | `PC10 / PC11 / PC12` | Integrado (`SPI3`) | `AF6`, Master 8-bit, **`5.0 MHz`** |
| **SPBTLE-RF** (BLE) | `CS` / `RESET` / `IRQ` | `PD13` / `PA8` / `PE6` | Integrado | Output PP / Output PP / Input *pull-down* |
| **ST-LINK VCP** | `TX` / `RX` | `PB6` / `PB7` | Integrado (`USART1`) | `115200 8N1`, RX por interrupción `RXNE` |
| **LED1** (pulso) | `LD1` | `PA5` | Integrado (verde) | Output PP, destello `60 ms` por pulso |
| **LED2** (heartbeat) | `LD2` | `PB14` | Integrado (verde) | Output PP, conmutación cada `1 s` |

### 2.3 Parámetros del Compilador y del Entorno

- **Flags de arquitectura (Cortex-M4F con FPU hardware)**:
  `-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard`
- **Estándar y avisos**: `-std=gnu11 -Wall -Wextra -fdata-sections -ffunction-sections`
- **Defines de preprocesador**: `USE_HAL_DRIVER`, `STM32L475xx`, `BLUENRG_MS=1`
- **Flags de enlazado**:
  `-TSTM32L475VGTX_FLASH.ld -specs=nano.specs -u _printf_float -Wl,--gc-sections -Wl,--print-memory-usage`
- **Perfiles CMake ([`firmware/CMakePresets.json`](../firmware/CMakePresets.json))**:

| Perfil | Flags de optimización | Flash (`ROM`) | RAM |
|---|---|---:|---:|
| **`Debug`** | `-O0 -g3` | `56.25 KB / 1 MB` (`5.36 %`) | `4.35 KB / 96 KB` (`4.43 %`) |
| **`Release`** | `-O2 -g0` | **`44.84 KB / 1 MB` (`4.28 %`)** | `4.35 KB / 96 KB` (`4.43 %`) |

> **Justificación del uso sin `.ioc` (STM32CubeMX)**: los ficheros de arranque (`startup_stm32l475vgtx.s`), *linker script* (`STM32L475VGTX_FLASH.ld`), `system_stm32l4xx.c`, HAL y BSP provienen directamente de **`STM32Cube_FW_L4_V1.18.2`**. El archivo `.ioc` es solo la entrada del generador gráfico y nunca se compila; gestionar directamente la configuración en C y CMake evita bloques `USER CODE`, facilita las *Pull Requests* entre los 3 miembros y garantiza activación mínima de relojes (*clock gating*).

### 2.4 Cómo Compilar, Flashear y Ejecutar
1. **Conectar la placa** mediante el puerto micro-USB **ST-LINK** (junto al botón negro `RESET`).
2. **Opción A — Flashear directamente el ejecutable incluido en el ZIP**:
   ```powershell
   STM32_Programmer_CLI.exe -c port=SWD mode=UR -w ejecutables\Release\VelocimetroBicicleta.elf -v -rst
   ```
3. **Opción B — Compilar desde VS Code**:
   - Abrir la carpeta raíz del proyecto en VS Code (con la extensión *STM32Cube for VS Code* y el paquete `STM32Cube_FW_L4_V1.18.2` en `%USERPROFILE%\STM32Cube\Repository`).
   - Ejecutar `Ctrl+Shift+P` → **Tasks: Run Task** → **`STM32: Flash (ST-LINK)`** (compila `Debug` y graba en un paso).
   - Para depurar paso a paso con *breakpoints* y *Live Watch*, pulsar **`F5`** (`STM32: Debug (ST-LINK GDB Server)`).
4. **Opción C — Compilar desde línea de comandos (dentro de `firmware/`)**:
   ```powershell
   cmake --preset Release
   cmake --build --preset Release
   ```
   *(Si `STM32Cube_FW_L4` está en otra ruta, añadir `-DSTM32CUBE_L4_DIR=<ruta>`.)*
5. **Abrir consola serie (opcional)**: **Serial Monitor** de VS Code en el COM del ST-LINK a **`115200 8N1`** con **`Line ending: LF`**.
6. **Conectar la aplicación cliente**:
   - **Web App PWA**: abrir `https://eljarete.github.io/VelocimetroBicicleta/client/` en Chrome (Android o PC), o en local `python -m http.server 8000` → `http://localhost:8000/client/`. Pulsar **Conectar** → elegir **`STM32-Velocimetro`** (no requiere PIN ni vinculación previa en Ajustes de Android).
   - **Plan B móvil**: **Serial Bluetooth Terminal** (Android) → **Devices → Bluetooth LE → Scan → `STM32-Velocimetro`**.

---

## 3. Descripción de la Solución y Organización del Código

### 3.1 Diagrama de Bloques del Sistema

```mermaid
flowchart LR
    subgraph SENS["Sensores"]
        HALL["Sensor Hall KY-003\n+ Imán (polo sur)"]
        BTN["Botón USER (PC13)\nSimulador banco"]
        HTS["HTS221 Integrado\nTemp / Humedad"]
    end

    subgraph MCU["STM32L475VGT6 (80 MHz)"]
        WHEEL["wheel_sensor.c\nEXTI14 / EXTI13 + debounce"]
        ENV["env_sensor.c\nBSP I2C2"]
        SPEEDO["speedometer.c\nFSM + V(dt) + Media móvil"]
        CMD["cmd_parser.c\nSTART / STOP / DIAM / SIM"]
        UART["USART1 (115200)\nprintf + RXNE IRQ"]
        BLE_DRV["ble_transport.c + ble_service.c\nSPI3 5 MHz + ble_core"]
    end

    subgraph RF["BLE 4.1"]
        SPBTLE["SPBTLE-RF\nBlueNRG-MS (NUS GATT)"]
    end

    subgraph CLIENTS["Clientes"]
        PWA["Web App PWA\nWeb Bluetooth (Chrome)"]
        SBT["Serial Bluetooth Terminal\nAndroid (Plan B)"]
        PC["Serial Monitor PC\nDepuración UART"]
    end

    HALL --> WHEEL
    BTN --> WHEEL
    HTS --> ENV
    WHEEL --> SPEEDO
    ENV --> SPEEDO
    CMD --> SPEEDO
    SPEEDO --> UART
    UART --> PC
    UART --> CMD
    SPEEDO --> BLE_DRV
    BLE_DRV <--> SPBTLE
    SPBTLE <--> PWA
    SPBTLE <--> SBT
    BLE_DRV --> CMD
```

### 3.2 Organización en Ficheros y Librerías

```text
VelocimetroBicicleta/
├── firmware/
│   ├── CMakeLists.txt              # Build CMake (flags, HAL selectivo, BSP, ble_core)
│   ├── CMakePresets.json           # Perfiles Debug (-O0 -g3) y Release (-O2 -g0)
│   ├── STM32L475VGTX_FLASH.ld      # Mapa de memoria STM32L475VGT6 (1 MB Flash / 128 KB SRAM)
│   ├── cmake/gcc-arm-none-eabi.cmake
│   ├── Core/
│   │   ├── Startup/startup_stm32l475vgtx.s
│   │   ├── Inc/                    # main.h, stm32l4xx_hal_conf.h, stm32l4xx_it.h
│   │   └── Src/                    # main.c (superloop), stm32l4xx_it.c, hal_msp.c, syscalls.c
│   └── App/                        # Lógica propia desacoplada por capas
│       ├── app_config.h            # Pines, constantes físicas, parámetros y UUIDs NUS
│       ├── env_sensor.{h,c}        # Abstracción del BSP HTS221 (I2C2)
│       ├── wheel_sensor.{h,c}      # EXTI14/EXTI13, anti-rebote y periodo dt atómico
│       ├── speedometer.{h,c}       # Lógica pura: FSM, V, Vavg, distancia, timeout y tramas
│       ├── cmd_parser.{h,c}        # Parser ASCII agnóstico al transporte (strtof)
│       ├── ble_transport.{h,c}     # Transporte HCI-over-SPI3 + cola FIFO de eventos
│       └── ble_service.{h,c}       # Servidor GATT NUS, Just Works y fragmentación <= 20 B
├── client/
│   ├── index.html                  # Web App PWA (gauge SVG, métricas, gráfica, ajustes, consola)
│   ├── manifest.json / icon.svg    # Instalación como app en Android Chrome
│   └── README.md                   # Guía de uso en GitHub Pages y localhost
├── docs/
│   ├── ESTRATEGIA_Y_REQUERIMIENTOS.md
│   ├── PRUEBAS_Y_VALIDACION.md
│   ├── MEMORIA_ENTREGA.md          # Este documento
│   └── PRESENTACION_5MIN.md        # Guion de defensa oral + banco de preguntas
├── scripts/
│   └── empaquetar_entrega.ps1      # Generador automático del ZIP para Aula Global
└── .vscode/                        # tasks.json (Build/Flash) y launch.json (ST-LINK Debug)
```

### 3.3 Relación entre Funciones, Interrupciones y Máquina de Estados
1. **Interrupciones hardware (`NVIC`)**:
   - **`EXTI15_10_IRQHandler`** (prioridad `5`): atiende `PD14` (`KY-003`) y `PC13` (`USER`), llama a `wheel_sensor_on_exti()`, filtra rebotes (`30 ms` / `120 ms`), calcula el periodo $\Delta t$ en milisegundos y marca el evento atómico.
   - **`USART1_IRQHandler`** (prioridad `6`): lee directamente `USART1->RDR` en `RXNE` (sin bloquear `huart1.Lock` compartido con `printf()`) y acumula comandos hasta `\n`.
   - **`SysTick_Handler`**: base de tiempos de `1 ms` (`HAL_GetTick()`).
2. **Bucle principal no bloqueante (`main.c`)**:
   - Ejecuta `ble_service_poll()` para drenar eventos HCI del `SPBTLE-RF` y reanudar *advertising* tras desconexión.
   - Procesa comandos procedentes tanto de **UART** como de **BLE NUS RX** mediante el mismo `cmd_parser_process()`.
   - Consume eventos de rueda (o del generador de calibración `SIM <rps>`), actualiza `LED1` y alimenta `speedometer_on_pulse()`.
   - Cada `1000 ms` lee el `HTS221`, llama a `speedometer_update()`, conmuta `LED2` y emite la trama **NUS** por UART y por notificaciones BLE.
3. **Máquina de estados (`speedometer.c`)**:
   - **`DISC`**: sin enlace; métricas inactivas.
   - **`IDLE`**: conectado; notifica temperatura cada `1 s` (`STATE=IDLE;TEMP=24.1`), descarta pulsos con aviso.
   - **`RUN`**: entrenamiento activo; notifica cada `1 s` (`STATE=RUN;V=18.4;AVG=15.2;DIST=1.25;TIME=00:01:23;TEMP=24.1`). Si pasan `> 3.5 s` sin pulsos, `V` cae a `0.0 km/h`.
4. **Perfil BLE GATT — Nordic UART Service (NUS)**:
   - Nombre anunciado: **`STM32-Velocimetro`** (con UUID 128-bit en el *Scan Response*).
   - `Service`: `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`
   - `RX` (`6E400002-...`, `WRITE` / `WRITE_WITHOUT_RESP`): comandos `START [cm]`, `STOP`, `DIAM <cm>`, `SIM <rps>`, `STATUS`, `HELP`.
   - `TX` (`6E400003-...`, `NOTIFY`): tramas fragmentadas automáticamente en bloques de **`≤ 20 bytes`** (ATT MTU 23 en BLE 4.1).

---

## 4. Mejoras sobre el TFG de Referencia y Resultados
- **Velocidad por periodo $\Delta t$ con media móvil (3 muestras)** en lugar de conteo de pulsos en ventana fija de 1 s (mayor resolución a bajas velocidades).
- **Zero cableado adicional** para temperatura (`HTS221` integrado) y **1 solo imán** necesario gracias al módulo digital `KY-003` (frente a 2 imanes para el sensor bipolar U18 del TFG).
- **Compatibilidad universal BLE NUS**: funciona sin APK con **Web Bluetooth PWA** (gráfica en vivo + gauge SVG) y con **Serial Bluetooth Terminal** como respaldo.
- **Modo de calibración `SIM <rps>`** integrado para verificar con exactitud teórica todo el rango `0.5..5.0 rps` (`D = 70.0 cm` y `D = 50.0 cm`).
- **Eficiencia de recursos**: `44.84 KB` Flash (`4.28 %`) y `4.35 KB` RAM (`4.43 %`) en perfil `Release` (`-O2`).
