# Guion de Presentación Oral (5 min) y Banco de Preguntas

**Reglas del examen oral** (*Sistemas Digitales y Aplicaciones*, Máster Universitario en IoT — UC3M):
- **Exposición**: **5 minutos exactos** incluyendo demostración en vivo (con vídeo de backup `< 1 min`).
- **Posterior**: preguntas individualizadas del tribunal a cada miembro del **Grupo B**.
- **Estructura obligatoria**: Portada → Diagrama de bloques → Estructura software → Demostración en vivo → Conclusiones y Mejoras.

---

## 1. Guion Diapositiva a Diapositiva (5:00 min)

### Diapositiva 1 — Portada (`0:00 – 0:20`, 20 s) — *Miembro 1*
- **Contenido visual**: Título (*Velocímetro de Bicicleta IoT sobre STM32 B-L475E-IOT01A1*), logo UC3M, nombres del **Grupo B** (Jared Arroyo Martín, Sally Soledad Castro Martin, Sofía Perales Díez), foto limpia de la placa + módulo KY-003.
- **Qué decir**: *"Somos el Grupo B y presentamos un velocímetro inteligente de bicicleta sobre la placa STM32 B-L475E-IOT01A1 con comunicación BLE hacia una aplicación web progresiva, tomando como base un TFG de la UC3M realizado originalmente en ESP32 y mejorándolo en hardware, precisión de cálculo y conectividad."*

### Diapositiva 2 — Diagrama de Bloques de la Solución (`0:20 – 1:15`, 55 s) — *Miembro 1*
- **Contenido visual**: Diagrama de bloques (copiar el Mermaid de `MEMORIA_ENTREGA.md`):
  - Entradas: **KY-003** (`D2 / PD14`, 1 imán, 5V-tolerant `FT`), botón **`USER`** (`PC13`, simulador) y **`HTS221`** integrado (`I2C2`).
  - Núcleo: **STM32L475VGT6** (80 MHz, Cortex-M4F con FPU hardware).
  - Comunicaciones: **SPBTLE-RF** (`SPI3` a 5 MHz, perfil **Nordic UART Service — NUS**) + `USART1` (depuración).
  - Clientes: **Web App PWA** (Web Bluetooth en Chrome) + *Serial Bluetooth Terminal* (plan B).
- **Qué decir**: Destacar la **adaptación respecto al TFG**: se elimina cableado externo usando el `HTS221` integrado, se usa un solo imán con el módulo digital `KY-003` (en lugar del sensor bipolar U18) y se adopta **NUS** en modo *Just Works* (sin PIN) para interoperar tanto con la Web App como con apps estándar de Android.

### Diapositiva 3 — Estructura Software de la Solución (`1:15 – 2:25`, 70 s) — *Miembro 2*
- **Contenido visual**: Esquema de capas (`Core/` + `App/` + `STM32Cube_FW_L4_V1.18.2`), tabla de interrupciones (`EXTI15_10` prio 5, `USART1` prio 6, `SysTick`), máquina de estados (`DISC → IDLE ↔ RUN`) y cifra clave de memoria (`44.8 KB` Flash / `4.35 KB` RAM en `-O2`).
- **Qué decir**:
  - Arquitectura modular desacoplada de la HAL en `speedometer.c` y `cmd_parser.c` (reutilizable entre UART y BLE).
  - **Mejora clave frente al TFG**: en lugar de contar pulsos por ventana de 1 s (resolución pobre a bajas velocidades), medimos el periodo $\Delta t$ entre pulsos en la ISR `EXTI` con anti-rebote (`30 ms`), media móvil de 3 muestras y timeout de parada (`3.5 s → 0.0 km/h`).
  - **Reto BLE resuelto**: el BlueNRG-MS (`BLUENRG_MS=1`) trabaja con MTU de 23 bytes (`20 B` de payload), por lo que fragmentamos las tramas NUS en `ble_service.c` y publicamos el UUID de 128 bits en el *Scan Response*.

### Diapositiva 4 — Demostración en Vivo (`2:25 – 4:10`, 105 s) — *Miembro 3*
- **Preparación previa antes de entrar al examen**: placa conectada por USB con firmware flasheado, imán a mano junto al KY-003, pestaña Chrome con `https://eljarete.github.io/VelocimetroBicicleta/client/` abierta y *Serial Bluetooth Terminal* listo por si hiciera falta.
- **Secuencia exacta en vivo**:
  1. Pulsar **Conectar** → seleccionar **`STM32-Velocimetro`** (sin PIN) → mostrar estado `IDLE` y **temperatura real** del `HTS221` (sube al acercar el dedo).
  2. Pulsar **Empezar entrenamiento** (`D = 70.0 cm`) → la interfaz cambia a azul activo (`RUN`).
  3. Pasar el imán frente al **KY-003** varias veces → se ve el LED rojo del módulo, `LED1` en la placa, y cómo suben **velocidad**, **media**, **distancia**, **tiempo** y la **gráfica en vivo**.
  4. *(Calibración rápida, opcional 10 s)* Abrir consola BLE → pulsar **`SIM 2.5`** → señalar `V = 19.8 km/h` exactos → **`SIM 0`** → esperar `3.5 s` y comprobar caída a `0.0 km/h`.
  5. Pulsar **Detener entrenamiento** (`STOP`).
- **Plan B**: si hubiera interferencia RF en el aula, reproducir el **vídeo de backup (< 1 min)** y mostrar la consola `USART1`.

### Diapositiva 5 — Conclusiones y Mejoras (`4:10 – 5:00`, 50 s) — *Miembro 1 / todos*
- **Conclusiones**:
  - Sistema completo, modular y validado de extremo a extremo (sensores → cálculo cinemático → BLE NUS → Web App PWA).
  - Uso mínimo de recursos: **`4.28 %` Flash (`44.8 KB`)** y **`4.43 %` RAM (`4.35 KB`)** en `Release` (`-O2`), con desarrollo colaborativo en Git por ramas (`fase1`..`fase6`).
- **Mejoras futuras**:
  - Autonomía real con batería LiPo y modos **Low Power** del STM32L4 (`STOP2` entre pulsos).
  - Carcasa estanca IP54 impresa en 3D y sonda externa de temperatura para evitar autocalentamiento del PCB.
  - Almacenamiento de historial de rutas en memoria **QSPI Flash** integrada o exportación GPX/CSV desde la PWA.
  - Fusión con sensores ya integrados en la placa: **acelerómetro/giroscopio (`LSM6DSL`)** y **barómetro (`LPS22HB`)** para pendiente y altitud.

---

## 2. Guion para Grabar el Vídeo de Backup (< 1 minuto)

Grabar en horizontal (`1080p`, sin cortes o con un solo corte rápido) mostrando en el mismo plano la **placa + KY-003 + imán + pantalla de la Web App**:
- **`0:00 – 0:08`**: Placa encendida con `LED2` parpadeando y Web App desconectada. Pulsar **Conectar → `STM32-Velocimetro`**.
- **`0:08 – 0:15`**: Mostrar estado `IDLE` con temperatura ambiente del `HTS221`. Pulsar **Empezar entrenamiento**.
- **`0:15 – 0:32`**: Pasar el imán frente al **KY-003** a ritmo constante (se aprecian el LED rojo del KY-003, `LED1` en la placa, y la subida de velocidad, distancia y gráfica en vivo).
- **`0:32 – 0:42`**: Pulsar `SIM 2.5` en la consola plegable → mostrar `V = 19.8 km/h` exactos y luego `SIM 0` → caída a `0.0 km/h`.
- **`0:42 – 0:50`**: Pulsar **Detener entrenamiento** (`STOP`) y mostrar resumen final.

Guardar el archivo como `docs/entregables/demo_backup.mp4` para que el script de empaquetado lo incluya automáticamente en el ZIP.

---

## 3. Banco de 12 Preguntas Probables del Tribunal

1. **¿Por qué no usáis un fichero `.ioc` de STM32CubeMX?**  
   *Respuesta*: El `.ioc` solo es la entrada de un generador gráfico y nunca se compila. Partimos de las plantillas oficiales (`startup`, `linker script`, `system`, `HAL`, `BSP`) de `STM32Cube_FW_L4_V1.18.2` y activamos únicamente los periféricos necesarios (*clock gating* explícito), logrando código auditable sin bloques `USER CODE` y merges limpios en Git.
2. **¿Cómo evitáis rebotes y falsas revoluciones del sensor Hall?**  
   *Respuesta*: El `KY-003` entrega salida digital limpia y en la ISR `EXTI14` aplicamos un filtro anti-rebote software de `30 ms` (equivalente a `> 260 km/h` en rueda de 70 cm), además de un descarte en `speedometer.c` para velocidades `> 200 km/h`.
3. **¿Se puede alimentar el KY-003 a 5 V sin dañar el STM32?**  
   *Respuesta*: Sí, porque el pin `PD14` (Arduino `D2`) es *5V-tolerant* (`FT`) según el *datasheet* del STM32L475. Aun así recomendamos probarlo primero a `3.3 V`, que es la lógica nativa del MCU.
4. **¿Qué ventaja tiene calcular la velocidad con $\Delta t$ entre pulsos frente a contar pulsos cada segundo?**  
   *Respuesta*: A baja velocidad, contar pulsos enteros por segundo provoca saltos bruscos (ej. alternar entre `0` y `7.9 km/h` en `D = 70 cm`). Medir $\Delta t$ entre flancos consecutivos da resolución de milisegundos desde la primera vuelta, y la media móvil de 3 muestras suaviza pequeñas variaciones sin perder respuesta.
5. **¿Qué pasa si la bicicleta se detiene? ¿Cómo vuelve la velocidad a cero?**  
   *Respuesta*: En `speedometer_update()` comprobamos si han pasado más de `SPEED_STOP_TIMEOUT_MS = 3500 ms` desde el último pulso. Si es así, forzamos `V = 0.0 km/h` y vaciamos la ventana móvil; en el siguiente arranque se suma la revolución a la distancia pero se ignora ese $\Delta t$ largo.
6. **¿Por qué leéis `USART1->RDR` directamente en la ISR en vez de usar `HAL_UART_Receive_IT()`?**  
   *Respuesta*: Porque `printf()` usa `HAL_UART_Transmit()` bloqueante sobre el mismo `huart1` y ambos comparten `huart1.Lock`. Si llega un carácter mientras transmite, `HAL_UART_Receive_IT` puede devolver `HAL_BUSY` y desactivar la recepción. Leer `RDR` por `RXNE` elimina esa condición de carrera.
7. **¿Por qué usáis `strtof()` en `cmd_parser.c` en lugar de `sscanf("%f")`?**  
   *Respuesta*: Porque enlazamos con `-specs=nano.specs` (*newlib-nano*), que no incluye soporte para `%f` en `scanf` salvo que se añada `-u _scanf_float` (engrosando innecesariamente la Flash). `strtof()` además permite validar exactamente si sobran caracteres inválidos tras el número.
8. **¿Por qué el bus `SPI3` del `SPBTLE-RF` está configurado a `5.0 MHz`?**  
   *Respuesta*: Nuestro `PCLK1` va a `80 MHz` y el chip BlueNRG-MS admite como máximo `8 MHz` en SPI. Con prescaler `16` obtenemos `5.0 MHz`, con margen de integridad de señal. Además definimos `BLUENRG_MS=1` porque algunas estructuras ACI/eventos (como `evt_gatt_attr_modified`) cambian respecto al BlueNRG clásico.
9. **¿Por qué fragmentáis los mensajes BLE en bloques de `20 bytes`?**  
   *Respuesta*: El MTU por defecto en BLE 4.1 es `23 bytes` (3 bytes de cabecera ATT + `20 bytes` de carga útil). Como nuestras tramas `STATE=RUN;...` ocupan ~60 bytes, `ble_service_send()` las trocea en fragmentos ≤ 20 bytes con reintentos ante `BLE_STATUS_INSUFFICIENT_RESOURCES`, y el cliente reensambla hasta `\n`.
10. **¿Por qué el UUID del servicio NUS va en el *Scan Response* y no en el *Advertising*?**  
    *Respuesta*: El paquete principal de *Advertising* está limitado a `31 bytes`. El nombre completo `"STM32-Velocimetro"` (`19 bytes` con cabecera) y el UUID de 128 bits (`18 bytes` con cabecera) no caben juntos, así que enviamos el nombre en el *Advertising* y el UUID NUS en el *Scan Response*.
11. **¿Por qué la temperatura del `HTS221` puede leer ~1 °C por encima de un termómetro externo?**  
    *Respuesta*: Por el autocalentamiento del PCB de la placa (microcontrolador, depurador ST-LINK y regulador USB) junto al sensor SMD. En un diseño industrial se separaría el sensor en una sonda externa o se aislaría térmicamente.
12. **¿Por qué elegisteis una Web App con Web Bluetooth en vez de una app nativa en Flutter?**  
    *Respuesta*: En el TFG la app Flutter requirió 68 horas. Con una PWA autocontenida en HTML/JS sobre **GitHub Pages (HTTPS)** logramos una interfaz visual en tiempo real en Chrome (Android y PC) sin compilar APKs, manteniendo compatibilidad total con *Serial Bluetooth Terminal* gracias al estándar NUS y centrando el esfuerzo en el firmware STM32.
