# Guía de Integración Física, Calibración y Pruebas (Fase 5)

**Proyecto**: Velocímetro de Bicicleta IoT — STM32 `B-L475E-IOT01A1`  
**Grupo B**: Jared Arroyo Martín, Sally Soledad Castro Martin, Sofía Perales Díez

---

## 1. Montaje físico y cableado del sensor Hall KY-003

El módulo **KY-003** integra un interruptor de efecto Hall unipolar **A3144/44E**, un LED indicador rojo y una resistencia *pull-up*. Se conecta directamente al header **Arduino V3** de la placa `B-L475E-IOT01A1`:

```text
  Módulo KY-003                     STM32 B-L475E-IOT01A1 (Header Arduino)
  ┌──────────────┐                  ┌────────────────────────────────────┐
  │  S  (OUT)  ──┼─────────────────►│ D2  (PD14, EXTI14, 5V-tolerant FT) │
  │  +  (VCC)  ──┼─────────────────►│ 3V3 (o 5V si requiere más alcance) │
  │  -  (GND)  ──┼─────────────────►│ GND                                │
  └──────────────┘                  └────────────────────────────────────┘
```

### Recomendaciones de montaje e imán
- **Alimentación**: probar primero a **`3.3 V`** (lógica nativa del STM32L475). Si necesitas mayor distancia de detección, puede alimentarse a **`5 V`** porque el pin **`PD14` (`D2`)** es **5V-tolerant (`FT`)**.
- **Polaridad del imán**: el A3144 es **unipolar** (solo reacciona al **polo sur** frente a la cara marcada/biselada del encapsulado). Para comprobar la cara correcta antes de fijarlo en los radios de la rueda, acerca el imán hasta que se encienda el **LED rojo integrado del KY-003**.
- **Distancia recomendada**: entre **`0.5 cm` y `2.0 cm`** entre el sensor (horquilla/vaina) y el imán (radio de la rueda), asegurando que no haya rozamiento.
- **Respaldo sin bicicleta**: el botón azul **`USER` (`PC13`, `EXTI13`)** y el generador software **`SIM <rps>`** permiten probar y calibrar en banco de laboratorio.

---

## 2. Guion rápido de pruebas en banco (5 pasos)

1. **Flashear el firmware** (`STM32: Flash (ST-LINK)` en VS Code) y abrir **Serial Monitor** a `115200 8N1` con `Line ending: LF`.
2. **Verificar el banner de arranque**:
   - `HTS221 (I2C2): OK | WHO_AM_I=0xBC`
   - `SPBTLE-RF: OK | FW=0x... | MAC=...`
3. **Conectar el cliente BLE**:
   - **Opción principal (Web App)**: abrir `https://eljarete.github.io/VelocimetroBicicleta/client/` en Chrome (Android o portátil) o `http://localhost:8000/client/`.
   - **Plan B**: **Serial Bluetooth Terminal** (Android → *Bluetooth LE* → `STM32-Velocimetro`).
4. **Calibración precisa con `SIM <rps>`**:
   - Pulsar **Empezar entrenamiento** (o enviar `START 70.0`).
   - En la consola BLE plegable de la Web App (o por Serial Monitor) enviar `SIM 1.0`, esperar 3–4 s (hasta llenar la media móvil de 3 muestras) y anotar el valor de `V` (esperado: **`7.9 km/h`**).
   - Repetir para los puntos de la tabla inferior y detener con `SIM 0` / `STOP`.
5. **Validación con sensor físico (`KY-003` + imán)**:
   - Enviar `START 70.0` (o `START 50.0`), pasar el imán frente al KY-003 a ritmo regular y confirmar el destello de **LED1 (`PA5`)**, las trazas `[PULSE] src=HALL` en Serial Monitor y la actualización de la gráfica y métricas en la Web App.

---

## 3. Tablas de validación de precisión de velocidad

Fórmulas implementadas en `firmware/App/speedometer.c`:
$$C\text{ (m)} = \pi \cdot \frac{D\text{ (cm)}}{100}, \qquad V\text{ (km/h)} = \frac{C\text{ (m)} \cdot 3600}{\Delta t\text{ (ms)}}$$

### 3.1 Rueda estándar 700c / 28" — $D = 70.0\text{ cm}$ ($C = 2.199\text{ m}$)

| Frecuencia (`SIM`) | Periodo $\Delta t$ (ms) | Teórica (m/s) | Teórica (km/h) | Medida STM32 (km/h) | Error (%) |
|---:|---:|---:|---:|---:|---:|
| `0.5 rps` | `2000` | `1.100` | **`4.0`** | *(rellenar)* | *(rellenar)* |
| `1.0 rps` | `1000` | `2.199` | **`7.9`** | *(rellenar)* | *(rellenar)* |
| `1.5 rps` | `667` | `3.299` | **`11.9`** | *(rellenar)* | *(rellenar)* |
| `2.0 rps` | `500` | `4.398` | **`15.8`** | *(rellenar)* | *(rellenar)* |
| `2.5 rps` | `400` | `5.498` | **`19.8`** | *(rellenar)* | *(rellenar)* |
| `3.0 rps` | `333` | `6.597` | **`23.8`** | *(rellenar)* | *(rellenar)* |
| `3.5 rps` | `286` | `7.697` | **`27.7`** | *(rellenar)* | *(rellenar)* |
| `4.0 rps` | `250` | `8.796` | **`31.7`** | *(rellenar)* | *(rellenar)* |
| `4.5 rps` | `222` | `9.896` | **`35.6`** | *(rellenar)* | *(rellenar)* |
| `5.0 rps` | `200` | `10.996` | **`39.6`** | *(rellenar)* | *(rellenar)* |

### 3.2 Rueda de prueba (referencia TFG) — $D = 50.0\text{ cm}$ ($C = 1.571\text{ m}$)

| Frecuencia (`SIM`) | Periodo $\Delta t$ (ms) | Teórica (m/s) | Teórica (km/h) | Medida STM32 (km/h) | Error (%) |
|---:|---:|---:|---:|---:|---:|
| `0.5 rps` | `2000` | `0.785` | **`2.8`** | *(rellenar)* | *(rellenar)* |
| `1.0 rps` | `1000` | `1.571` | **`5.7`** | *(rellenar)* | *(rellenar)* |
| `1.5 rps` | `667` | `2.356` | **`8.5`** | *(rellenar)* | *(rellenar)* |
| `2.0 rps` | `500` | `3.142` | **`11.3`** | *(rellenar)* | *(rellenar)* |
| `2.5 rps` | `400` | `3.927` | **`14.1`** | *(rellenar)* | *(rellenar)* |
| `3.0 rps` | `333` | `4.712` | **`17.0`** | *(rellenar)* | *(rellenar)* |
| `3.5 rps` | `286` | `5.498` | **`19.8`** | *(rellenar)* | *(rellenar)* |
| `4.0 rps` | `250` | `6.283` | **`22.6`** | *(rellenar)* | *(rellenar)* |
| `4.5 rps` | `222` | `7.069` | **`25.4`** | *(rellenar)* | *(rellenar)* |
| `5.0 rps` | `200` | `7.854` | **`28.3`** | *(rellenar)* | *(rellenar)* |

---

## 4. Validación del sensor de temperatura (`HTS221`)

1. Dejar la placa **B-L475E-IOT01A1** y un termómetro digital de referencia en la misma habitación durante **10 minutos**.
2. Anotar ambas lecturas:

| Condición | Termómetro ref. (°C) | `HTS221` STM32 (°C) | Diferencia (°C) |
|---|---:|---:|---:|
| Reposo (10 min) | *(rellenar)* | *(rellenar)* | *(rellenar)* |
| Acercando dedo / aire caliente | *(rellenar)* | *(rellenar)* | *(rellenar)* |

> **Nota para la defensa oral**: el `HTS221` está soldado en el propio PCB de la Discovery Kit, por lo que puede presentar una ligera desviación positiva (**+0.5 a +2.0 °C**) respecto a un termómetro aislado debido al autocalentamiento del microcontrolador y del regulador de alimentación USB. En un producto final se recomienda aislar térmicamente el sensor o usar una sonda externa (como el `DS18B20` del TFG).

---

## 5. Matriz de pruebas de robustez y casos límite

| # | Prueba | Procedimiento | Resultado esperado | Estado |
|---|---|---|---|---|
| 1 | Anti-rebote Hall | Mover el imán muy rápido / oscilar frente al KY-003 (`< 30 ms`) | Pulsos espúreos descartados; sin picos irreales (`> 200 km/h`) | `[ ]` |
| 2 | Timeout de parada | En `RUN`, detener `SIM 0` o dejar de pasar el imán | Tras **`3.5 s`** sin pulsos, `V` cae a `0.0 km/h`; `DIST` y `TIME` continúan | `[ ]` |
| 3 | Reinicio tras parada | Tras el timeout de parada, volver a generar pulsos | `DIST` suma la vuelta y `V` se recupera sin arrastrar el `dt` largo | `[ ]` |
| 4 | Validación de rango | Enviar `DIAM 5` o `DIAM 200` / `SIM 20` | Respuesta `ERR DIAM RANGE [10.0..150.0]` / `ERR SIM RANGE [0.0..15.0]` | `[ ]` |
| 5 | Pulso en estado `IDLE` | Pulsar `USER` o activar `KY-003` sin haber enviado `START` | Se enciende `LED1`, traza `[PULSE] IGNORED (IDLE)` | `[ ]` |
| 6 | Desconexión BLE en `RUN` | Apagar BT del móvil o cerrar pestaña durante entrenamiento | Firmware detiene entrenamiento y `SIM`, reanuda *advertising* automáticamente | `[ ]` |
| 7 | Reconexión sin reset | Volver a pulsar **Conectar** en Web App o *Serial BT Terminal* | Reconecta directo (sin PIN) y reanuda tramas `STATE=IDLE;TEMP=...` | `[ ]` |
| 8 | Prueba Android PWA | Abrir `https://eljarete.github.io/VelocimetroBicicleta/client/` en Chrome Android | Conexión, métricas, gráfica y cambio de diámetro funcionando en móvil | `[ ]` |
| 9 | Plan B móvil | Conectar con *Serial Bluetooth Terminal* (BLE) | Tramas legibles cada 1 s y macros `START`/`STOP` operativas | `[ ]` |
