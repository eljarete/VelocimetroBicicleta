cmake_minimum_required(VERSION 3.22)

project(VelocimetroBicicleta LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# Localización del paquete STM32Cube_FW_L4 (HAL + CMSIS + BSP)
# ============================================================================
if(NOT DEFINED STM32CUBE_L4_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver")
        set(STM32CUBE_L4_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    else()
        file(TO_CMAKE_PATH "$ENV{USERPROFILE}/STM32Cube/Repository/STM32Cube_FW_L4_V1.18.2" _default_l4)
        if(EXISTS "${_default_l4}")
            set(STM32CUBE_L4_DIR "${_default_l4}")
        else()
            file(GLOB _l4_candidates "$ENV{USERPROFILE}/STM32Cube/Repository/STM32Cube_FW_L4_*")
            list(SORT _l4_candidates ORDER DESCENDING)
            list(GET _l4_candidates 0 STM32CUBE_L4_DIR)
        endif()
    endif()
endif()

if(NOT EXISTS "${STM32CUBE_L4_DIR}/Drivers/STM32L4xx_HAL_Driver")
    message(FATAL_ERROR "No se encontró STM32Cube_FW_L4 en '${STM32CUBE_L4_DIR}'. Pasa -DSTM32CUBE_L4_DIR=<ruta>.")
endif()

message(STATUS "Usando STM32Cube_FW_L4 en: ${STM32CUBE_L4_DIR}")

# ============================================================================
# Flags del MCU: STM32L475VGT6 (Cortex-M4F con FPU hardware)
# ============================================================================
set(MCU_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
)

set(HAL_DIR      "${STM32CUBE_L4_DIR}/Drivers/STM32L4xx_HAL_Driver")
set(CMSIS_DIR    "${STM32CUBE_L4_DIR}/Drivers/CMSIS")
set(BSP_DIR      "${STM32CUBE_L4_DIR}/Drivers/BSP")
set(BLE_CORE_DIR "${STM32CUBE_L4_DIR}/Projects/B-L475E-IOT01A/Applications/BLE/Common/ble_core")

# ============================================================================
# Fuentes del proyecto
# ============================================================================
set(BSP_SOURCES
    ${BSP_DIR}/B-L475E-IOT01/stm32l475e_iot01.c
    ${BSP_DIR}/B-L475E-IOT01/stm32l475e_iot01_tsensor.c
    ${BSP_DIR}/B-L475E-IOT01/stm32l475e_iot01_hsensor.c
    ${BSP_DIR}/Components/hts221/hts221.c
)

set_source_files_properties(${BSP_SOURCES} PROPERTIES
    COMPILE_OPTIONS "-Wno-unused-parameter"
)

set(BLE_CORE_SOURCES
    ${BLE_CORE_DIR}/bluenrg_hal_aci.c
    ${BLE_CORE_DIR}/bluenrg_gap_aci.c
    ${BLE_CORE_DIR}/bluenrg_gatt_aci.c
    ${BLE_CORE_DIR}/osal.c
)

set_source_files_properties(${BLE_CORE_SOURCES} PROPERTIES
    COMPILE_OPTIONS "-Wno-unused-parameter;-Wno-sign-compare;-Wno-missing-field-initializers"
)

set(PROJECT_SOURCES
    Core/Startup/startup_stm32l475vgtx.s
    Core/Src/main.c
    Core/Src/stm32l4xx_it.c
    Core/Src/stm32l4xx_hal_msp.c
    Core/Src/system_stm32l4xx.c
    Core/Src/syscalls.c
    Core/Src/sysmem.c

    # Módulos propios de la aplicación (Fases 1, 2 y 3)
    App/env_sensor.c
    App/wheel_sensor.c
    App/speedometer.c
    App/cmd_parser.c
    App/ble_transport.c
    App/ble_service.c

    # HAL mínimo para Fase 3 (GPIO, UART, I2C2, SPI3, EXTI)
    ${HAL_DIR}/Src/stm32l4xx_hal.c
    ${HAL_DIR}/Src/stm32l4xx_hal_cortex.c
    ${HAL_DIR}/Src/stm32l4xx_hal_rcc.c
    ${HAL_DIR}/Src/stm32l4xx_hal_rcc_ex.c
    ${HAL_DIR}/Src/stm32l4xx_hal_flash.c
    ${HAL_DIR}/Src/stm32l4xx_hal_flash_ex.c
    ${HAL_DIR}/Src/stm32l4xx_hal_flash_ramfunc.c
    ${HAL_DIR}/Src/stm32l4xx_hal_gpio.c
    ${HAL_DIR}/Src/stm32l4xx_hal_dma.c
    ${HAL_DIR}/Src/stm32l4xx_hal_dma_ex.c
    ${HAL_DIR}/Src/stm32l4xx_hal_pwr.c
    ${HAL_DIR}/Src/stm32l4xx_hal_pwr_ex.c
    ${HAL_DIR}/Src/stm32l4xx_hal_uart.c
    ${HAL_DIR}/Src/stm32l4xx_hal_uart_ex.c
    ${HAL_DIR}/Src/stm32l4xx_hal_i2c.c
    ${HAL_DIR}/Src/stm32l4xx_hal_i2c_ex.c
    ${HAL_DIR}/Src/stm32l4xx_hal_spi.c
    ${HAL_DIR}/Src/stm32l4xx_hal_spi_ex.c
    ${HAL_DIR}/Src/stm32l4xx_hal_exti.c

    # BSP oficial B-L475E-IOT01A y driver HTS221
    ${BSP_SOURCES}

    # Stack oficial BlueNRG-MS ACI/HCI
    ${BLE_CORE_SOURCES}
)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

set_target_properties(${PROJECT_NAME} PROPERTIES SUFFIX ".elf")

target_include_directories(${PROJECT_NAME} PRIVATE
    Core/Inc
    App
    ${HAL_DIR}/Inc
    ${HAL_DIR}/Inc/Legacy
    ${CMSIS_DIR}/Device/ST/STM32L4xx/Include
    ${CMSIS_DIR}/Include
    ${BSP_DIR}/B-L475E-IOT01
    ${BSP_DIR}/Components/Common
    ${BSP_DIR}/Components/hts221
    ${BLE_CORE_DIR}
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    USE_HAL_DRIVER
    STM32L475xx
    BLUENRG_MS=1
)

target_compile_options(${PROJECT_NAME} PRIVATE
    ${MCU_FLAGS}
    -Wall
    -Wextra
    -fdata-sections
    -ffunction-sections
    $<$<CONFIG:Debug>:-O0 -g3>
    $<$<CONFIG:Release>:-O2 -g0>
)

target_link_options(${PROJECT_NAME} PRIVATE
    ${MCU_FLAGS}
    -T${CMAKE_CURRENT_SOURCE_DIR}/STM32L475VGTX_FLASH.ld
    -specs=nano.specs
    -u _printf_float
    -Wl,--gc-sections
    -Wl,-Map=${PROJECT_NAME}.map
    -Wl,--print-memory-usage
)

target_link_libraries(${PROJECT_NAME} PRIVATE c m nosys)

# Generar .bin, .hex y resumen de tamaño tras compilar
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}>
    COMMENT "Generando binarios (.bin, .hex) y calculando tamaño en Flash/RAM"
)
