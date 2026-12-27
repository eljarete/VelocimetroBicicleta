# Análisis de Requisitos y Estrategia de Implementación

**Proyecto**: Velocímetro de Bicicleta sobre STM32 `B-L475E-IOT01A1`  
**Asignatura**: Sistemas Digitales y Aplicaciones — Máster Universitario en IoT (UC3M)  
**Grupo B**: Jared Arroyo Martín, Sally Soledad Castro Martin, Sofía Perales Díez

---

## 1. Requisitos del Proyecto

### 1.1 Requisitos Funcionales (alineados con el TFG de referencia)
1. **Detección de revoluciones de rueda**:
   - Captura de pulsos mediante **sensor de efecto Hall** (interrupción externa `EXTI` en GPIO).
   - Modo de simulación/respaldo en laboratorio mediante el botón `USER` (`PC13`) o el magnetómetro integrado (`LIS3MDL`) para pruebas sin bicicleta.
2. **Cálculo de métricas en el microcontrolador**:
   - **Velocidad actual** ($km/h$).
   - **Distancia total recorrida** ($km$).
   - **Velocidad media** ($km/h$) desde el inicio del entrenamiento.
   - **Temperatura ambiente** ($^\circ\text{C}$), enviada periódicamente mientras haya conexión BLE.
   - **Diámetro de rueda configurable** desde la aplicación cliente (por defecto p. ej. `70.0 cm` o `50.0 cm`), enviado al iniciar entrenamiento.
3. **Máquina de estados y Modo Entrenamiento**:
   - `DESCONECTADO`: BLE anunciándose (*advertising*), sin envío de medidas, contadores a cero.
   - `CONECTADO (Idle)`: BLE conectado; se notifica temperatura cada 1 s; esperando orden de inicio.
   - `EN_ENTRENAMIENTO`: BLE conectado; se miden y notifican velocidad actual, velocidad media, distancia total y temperatura cada 1 s.
   - Transiciones controladas por conexión/desconexión BLE y comandos `START` (con diámetro) / `STOP`.
4. **Comunicación inalámbrica BLE (GATT)**:
   - El STM32 actúa como **GATT Server (Peripheral)** usando el módulo integrado **SPBTLE-RF** (BlueNRG-MS).
   - La aplicación actúa como **GATT Client (Central)**: escanea, conecta, se suscribe a notificaciones y envía comandos de escritura.
5. **Aplicación cliente**:
   - Mostrar estado de conexión, escaneo de dispositivos, tarjetas de métricas (velocidad destacada, velocidad media, distancia, temperatura, tiempo de entrenamiento), ajuste de diámetro de rueda y botón `Empezar / Terminar entrenamiento`.

### 1.2 Requisitos de Entrega y Evaluación (50% de la nota final)
- **Entrega (ZIP en Aula Global)** — límite: día natural anterior al examen oral a las 22:00:
  1. **Documento técnico breve**:
     - Plataforma y versión exacta (VS Code, extensión STM32Cube, STM32CubeCLT, STM32CubeMX, paquete STM32L4).
     - Guía de instalación reproducible por el profesor (placa, conexiones/esquemático, parámetros del compilador/entorno).
     - Descripción de la solución y organización del código (ficheros, librerías, relación entre funciones/tareas).
  2. **Código fuente y ejecutable** (proyecto completo + binario `.elf`/`.bin`).
  3. **Evidencias de ejecución**: vídeo corto (< 1 minuto).
  4. **Presentación** para examen oral.
- **Examen oral**:
  - **5 minutos** de exposición con **demostración en vivo** + vídeo de backup (< 1 min).
  - **Preguntas individualizadas** del tribunal a cada miembro del grupo.
  - Guion obligatorio: Portada → Diagrama de bloques → Estructura software → Demostración en vivo → Conclusiones y Mejoras.

---

## 2. Análisis de Hardware: Adaptación del TFG (ESP32) a STM32 B-L475E-IOT01A1

| Componente | TFG de Referencia (ESP32) | Nuestra Placa (`B-L475E-IOT01A1`) | Ventaja / Consideración |
|---|---|---|---|
| **MCU** | ESP32-WROOM-32 | **STM32L475VGT6** (Cortex-M4F @ 80 MHz, 1 MB Flash, 128 KB SRAM) | Ultra bajo consumo, FPU hardware para cálculos en coma flotante, timers de 32 bits. |
| **BLE** | Integrado en ESP32 (Arduino BLE)
 | **SPBTLE-RF** (BlueNRG-MS por `SPI3` + `PE6` IRQ + `PA8` RST + `PD13` CS) | Requiere stack **X-CUBE-BLE1** (BlueNRG-MS) de ST en STM32CubeMX. |
| **Temperatura** | DS18B20 externo (1-Wire + R 4.7 kΩ) | **HTS221** integrado en placa (`I2C2`: `PB10`/`PB11`) | Cero cableado extra para temperatura (y además da humedad relativa). *Opcionalmente ampliable a DS18B20.* |
| **Sensor de Rueda** | Hall bipolar U18 + R pull-up 10 kΩ (GPIO 32) | **Módulo KY-003** (Hall digital unipolar A3144/44E) en `D2` (`PD14`, `EXTI`, flanco de bajada) | Salida digital limpia con 1 solo imán y pull-up integrado; `PD14` es 5V-tolerant (`FT`), apto para alimentar KY-003 a 3.3 V o 5 V. *KY-035 (analógico) queda como repuesto.* |
| **Simulador / Respaldo** | — | Botón `USER` (`PC13`, `EXTI13`) y/o magnetómetro `LIS3MDL` (`I2C2`) | Permite depurar y hacer demo en vivo incluso sin bicicleta física. |
| **Depuración** | UART USB CP2102 | **ST-LINK/V2-1** integrado + Virtual COM Port (`USART1`: `PB6`/`PB7`) | Depuración paso a paso por SWD + trazas por consola serie sin hardware adicional. |

---

## 3. Mejoras Técnicas Propuestas sobre el TFG

1. **Cálculo de velocidad por periodo entre pulsos (Timer hardware)**:
   - En el TFG se contaban pulsos cada 1 s y se promediaba con el segundo anterior (resolución pobre a bajas velocidades: 0 o 1 pulso/s).
   - En STM32 usaremos un **Timer hardware de 32 bits (`TIM2` a 1 MHz o 1 kHz)** o `HAL_GetTick()` en la ISR del sensor Hall para medir el tiempo exacto $\Delta t$ entre revoluciones consecutivas, aplicando:
     - **Filtro anti-rebote (debounce)** por software (p.ej. ignorar pulsos con $\Delta t < 30\text{ ms}$, equivalente a > 250 km/h en rueda estándar).
     - **Timeout de parada**: si pasan > 3.5 s sin pulso, la velocidad instantánea cae suavemente a `0.0 km/h`.
     - **Media móvil ligera** (2–3 muestras) para suavizar pequeñas variaciones sin perder respuesta.
2. **Corrección de la fórmula de distancia**:
   - $C\text{ (km)} = \frac{\pi \cdot D\text{ (cm)}}{100000}$, $S_{tot}\text{ (km)} = N_{rev} \cdot C\text{ (km)}$, $V_{avg}\text{ (km/h)} = \frac{S_{tot}\text{ (km)}}{t_{entrenamiento}\text{ (ms)} / 3600000}$.
3. **Arquitectura modular limpia en C (HAL + capas desacopladas)**:
   - Separación estricta entre drivers BSP/HAL, lógica de negocio del velocímetro y capa de comunicaciones BLE, facilitando el reparto entre 3 personas y la defensa oral.

---

## 4. Arquitectura Software

### 4.1 Módulos del Firmware (`firmware/`)
```text
firmware/
├── Core/
│   ├── Inc/
│   └── Src/
│       └── main.c                  # Inicialización HAL/Periféricos y bucle principal (superloop o FreeRTOS)
├── Drivers/                        # STM32L4xx HAL + CMSIS + BSP B-L475E-IOT01A (HTS221, etc.)
├── Middlewares/                    # ST BlueNRG-MS (X-CUBE-BLE1)
└── App/                            # Código propio modular del equipo
    ├── app_config.h                # Constantes, UUIDs GATT, parámetros de debounce/timeout
    ├── wheel_sensor.c / .h         # Gestión EXTI del sensor Hall (y modo simulación botón PC13)
    ├── speedometer.c / .h          # Máquina de estados y cálculos (V, Vavg, S_tot, diámetro)
    ├── env_sensor.c / .h           # Lectura de temperatura (HTS221 por I2C2)
    ├── ble_service.c / .h          # Inicialización SPBTLE-RF, servicio GATT, callbacks Rx/Tx
    └── debug_uart.c / .h           # Logs estructurados por USART1 (ST-LINK VCP)
```

### 4.2 Perfil BLE GATT — Nordic UART Service (NUS)
Para lograr compatibilidad inmediata con **Serial Bluetooth Terminal** (Android), **nRF Connect / ST BLE Toolbox** y una interfaz web ligera por **Web Bluetooth**, se utiliza el servicio estándar de facto **Nordic UART Service (NUS)**:

- **Nombre anunciado**: `STM32-Velocimetro`
- **Service UUID**: `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`
- **Características**:
  1. `RX` (`6E400002-B5A3-F393-E0A9-E50E24DCCA9E`, `WRITE` / `WRITE_NO_RESP`): Recibe comandos ASCII terminados en `\n` desde el móvil/PC:
     - `START <diametro_cm>` (ej. `START 70.0` o simplemente `START` usando el último diámetro): fija el diámetro, reinicia contadores y pasa a `EN_ENTRENAMIENTO`.
     - `STOP`: detiene el entrenamiento y pasa a `CONECTADO`.
     - `DIAM <diametro_cm>`: actualiza el diámetro de rueda sin reiniciar.
     - `STATUS`: solicita un resumen inmediato del estado actual.
  2. `TX` (`6E400003-B5A3-F393-E0A9-E50E24DCCA9E`, `NOTIFY`): Envía cada 1 s una trama ASCII compacta y legible:
     - En `CONECTADO (Idle)`: `STATE=IDLE;TEMP=24.1\r\n`
     - En `EN_ENTRENAMIENTO`: `STATE=RUN;V=18.4;AVG=15.2;DIST=1.25;TEMP=24.1\r\n`

> **Ventaja**: Las tramas son directamente legibles en *Serial Bluetooth Terminal* y triviales de parsear en la interfaz gráfica Web Bluetooth.

### 4.3 Aplicación Cliente (`client/`) — Estrategia Híbrida
- **Nivel 1 (Garantizado / Plan B en examen)**: **Serial Bluetooth Terminal** (Android, modo BLE NUS) con botones macro (`START 70.0`, `STOP`, `STATUS`). Cero tiempo de desarrollo y máxima fiabilidad.
- **Nivel 2 (Interfaz gráfica para la demo en vivo)**: **Web App ligera (`client/index.html`) con Web Bluetooth API** (HTML/CSS/JS puro, sin Android Studio ni APK). Se abre en Chrome en Android o portátil, se conecta al servicio NUS del STM32 y muestra el velocímetro visual (velocidad, media, distancia, temperatura, cronómetro, diámetro y botón Start/Stop).

---

## 5. Estrategia de Implementación por Fases

| Fase | Objetivo | Entregable / Verificación |
|---|---|---|
| **Fase 0** | Setup del entorno y repositorio Git | Proyecto STM32Cube CMake compilando en VS Code, LED parpadeando y `printf` por ST-LINK VCP. |
| **Fase 1** | Sensores en local (sin BLE) | Interrupción `EXTI` en sensor Hall (y botón `PC13`) + lectura de temperatura `HTS221` verificados por consola serie. |
| **Fase 2** | Motor de cálculo del velocímetro | Módulo `speedometer.c` con máquina de estados, debounce, timeout y cálculos validados con pulsos conocidos. |
| **Fase 3** | Comunicación BLE (SPBTLE-RF) | Integración de `X-CUBE-BLE1`, servicio GATT con las 5 características probado con **nRF Connect** / **ST BLE Toolbox**. |
| **Fase 4** | Aplicación Cliente | Interfaz gráfica conectada por BLE mostrando las 5 métricas, ajuste de diámetro y botón Start/Stop. |
| **Fase 5** | Integración física y pruebas | Pruebas con sensor Hall + imanes (en rueda o maqueta), tabla de precisión de velocidad y temperatura. |
| **Fase 6** | Documentación, vídeo y defensa | Memoria de entrega, vídeo de respaldo (< 1 min), diapositivas (5 min) y ensayo de preguntas. |

---

## 6. Propuesta de Reparto de Trabajo (Grupo B — 3 personas)

- **Persona 1 — Sensores y Lógica Embebida**: Configuración CubeMX (`GPIO/EXTI`, `TIM2`, `I2C2`, `USART1`), driver `wheel_sensor`, lectura `HTS221` y motor `speedometer`.
- **Persona 2 — Conectividad BLE (SPBTLE-RF)**: Integración `X-CUBE-BLE1` en `SPI3`, definición del servidor GATT, notificaciones periódicas y parsing de comandos `WRITE`.
- **Persona 3 — Aplicación Cliente, Integración y Pruebas**: Desarrollo de la app cliente BLE (Web Bluetooth o Flutter), montaje físico de prueba (Hall + imanes), validación de medidas y vídeo de evidencia.
- **Conjunto (los 3)**: Revisión cruzada de código en Git (ramas `feature/*` + Pull Requests), redacción del documento de entrega y preparación de la defensa oral de 5 minutos.
