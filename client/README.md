# Cliente Web Bluetooth — STM32 Velocímetro

Interfaz gráfica ligera y autocontenida (HTML/CSS/JS sin dependencias externas) compatible con el perfil **Nordic UART Service (NUS)** expuesto por el firmware de la placa **STM32 B-L475E-IOT01A1**.

## Características
- Indicador circular animado de **velocidad instantánea (`km/h`)**.
- Tarjetas de **velocidad media (`km/h`)**, **distancia total (`km`)**, **temperatura ambiente (`°C`)** y **tiempo de entrenamiento (`hh:mm:ss`)**.
- **Gráfica en vivo** con el histórico de velocidad de los últimos 60 segundos.
- Ajuste del **diámetro de rueda** (`10.0 – 150.0 cm`, persistente en `localStorage`) con accesos rápidos (`26"`, `27.5"`, `700c/28"`, `29"`, `50 cm`).
- Reensamblado automático de notificaciones BLE fragmentadas en bloques de ≤ 20 bytes.
- Consola BLE NUS plegable para depuración y envío manual de comandos (`HELP`, `STATUS`, `START`, `STOP`, `DIAM`).

## Requisitos
**Web Bluetooth API** requiere un contexto seguro (**HTTPS** o **`localhost`**) y un navegador basado en Chromium:
- **Android**: Google Chrome (recomendado).
- **PC (Windows / Linux / macOS)**: Google Chrome o Microsoft Edge.
- **iOS**: Safari no soporta Web Bluetooth de forma nativa; se puede usar **Bluefy** o recurrir al plan B en Android (**Serial Bluetooth Terminal**).

## Opción 1 — Usar en el móvil Android (GitHub Pages, sin instalar APK)
1. En el repositorio de GitHub, ve a **Settings → Pages**.
2. En **Build and deployment**, selecciona:
   - Source: **Deploy from a branch**
   - Branch: **`main`** · Folder: **`/ (root)`** → **Save**.
3. Tras ~1 minuto, abre en Chrome del móvil:
   ```text
   https://eljarete.github.io/VelocimetroBicicleta/client/
   ```
4. *(Opcional)* En el menú de Chrome (`⋮`) pulsa **Añadir a pantalla de inicio** / **Instalar aplicación** para abrirla a pantalla completa como una app nativa (PWA).
5. Pulsa **Conectar**, selecciona **`STM32-Velocimetro`** (no requiere PIN ni emparejamiento previo en Ajustes).

## Opción 2 — Probar en local desde el PC
Desde la raíz del repositorio:
```powershell
python -m http.server 8000
```
Y abre en Google Chrome / Edge:
```text
http://localhost:8000/client/
```

## Perfil BLE NUS utilizado
- **Dispositivo**: `STM32-Velocimetro`
- **Service UUID**: `6e400001-b5a3-f393-e0a9-e50e24dcca9e`
- **RX (Write)**: `6e400002-b5a3-f393-e0a9-e50e24dcca9e`
- **TX (Notify)**: `6e400003-b5a3-f393-e0a9-e50e24dcca9e`
