#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "stm32l4xx_hal.h"

/* ========================================================================== */
/*  Configuración de Hardware — STM32 B-L475E-IOT01A1                         */
/* ========================================================================== */

/* LEDs integrados en placa */
#define LED1_GPIO_PORT          GPIOA
#define LED1_PIN                GPIO_PIN_5

#ifndef LED2_GPIO_PORT
#define LED2_GPIO_PORT          GPIOB
#endif
#ifndef LED2_PIN
#define LED2_PIN                GPIO_PIN_14
#endif

/* Botón azul USER integrado (activo a nivel bajo, pull-up externo en placa) */
#define USER_BTN_GPIO_PORT      GPIOC
#define USER_BTN_PIN            GPIO_PIN_13

/* ST-LINK Virtual COM Port (USART1: PB6=TX, PB7=RX) */
#define DEBUG_UART_INSTANCE     USART1
#define DEBUG_UART_BAUDRATE     115200U
#define DEBUG_UART_TX_PORT      GPIOB
#define DEBUG_UART_TX_PIN       GPIO_PIN_6
#define DEBUG_UART_RX_PORT      GPIOB
#define DEBUG_UART_RX_PIN       GPIO_PIN_7
#define DEBUG_UART_AF           GPIO_AF7_USART1

/* Sensor de efecto Hall externo KY-003 (Header Arduino D2 = PD14, 5V-tolerant FT) */
#define HALL_SENSOR_GPIO_PORT   GPIOD
#define HALL_SENSOR_PIN         GPIO_PIN_14

/* Módulo BLE integrado SPBTLE-RF (BlueNRG-MS en SPI3) */
#define BLE_SPI_INSTANCE        SPI3
#define BLE_SPI_SCK_PORT        GPIOC
#define BLE_SPI_SCK_PIN         GPIO_PIN_10
#define BLE_SPI_MISO_PORT       GPIOC
#define BLE_SPI_MISO_PIN        GPIO_PIN_11
#define BLE_SPI_MOSI_PORT       GPIOC
#define BLE_SPI_MOSI_PIN        GPIO_PIN_12
#define BLE_SPI_AF              GPIO_AF6_SPI3

#define BLE_CS_GPIO_PORT        GPIOD
#define BLE_CS_PIN              GPIO_PIN_13
#define BLE_RESET_GPIO_PORT     GPIOA
#define BLE_RESET_PIN           GPIO_PIN_8
#define BLE_IRQ_GPIO_PORT       GPIOE
#define BLE_IRQ_PIN             GPIO_PIN_6

#define BLE_NUS_MAX_CHUNK_LEN   20U     /* Payload máximo BLE 4.1 (ATT MTU=23 - 3) */

/* ========================================================================== */
/*  Parámetros del Velocímetro                                                */
/* ========================================================================== */
#define DEFAULT_WHEEL_DIAMETER_CM   70.0f
#define MAX_WHEEL_DIAMETER_CM       150.0f
#define MIN_WHEEL_DIAMETER_CM       10.0f

#define HALL_DEBOUNCE_MS            30U     /* Filtro anti-rebote para KY-003 */
#define BTN_DEBOUNCE_MS             120U    /* Filtro anti-rebote para botón USER */
#define PULSE_LED_DURATION_MS       60U     /* Destello de LED1 al detectar pulso */
#define SPEED_STOP_TIMEOUT_MS       3500U   /* Sin pulsos > 3.5 s => 0.0 km/h */
#define SPEED_MAX_VALID_KMH         200.0f  /* Velocidad máxima válida (anti-glitch) */
#define SPEED_MA_WINDOW_SIZE        3U      /* Ventana de media móvil para V instantánea */
#define TELEMETRY_PERIOD_MS         1000U   /* Periodo de envío por BLE / UART */
#define CMD_LINE_MAX_LEN            64U     /* Tamaño máximo de línea de comando */
#define SIM_MAX_RPS                 15.0f   /* Frecuencia máxima para calibración SIM */

/* ========================================================================== */
/*  Perfil BLE GATT — Nordic UART Service (NUS)                               */
/* ========================================================================== */
#define BLE_DEVICE_NAME         "STM32-Velocimetro"
#define BLE_NUS_SERVICE_UUID    "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_NUS_RX_CHAR_UUID    "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_NUS_TX_CHAR_UUID    "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

#endif /* APP_CONFIG_H */
