set(CMAKE_SYSTEM_NAME               Generic)
set(CMAKE_SYSTEM_PROCESSOR          arm)

set(CMAKE_C_COMPILER_FORCED         TRUE)
set(CMAKE_CXX_COMPILER_FORCED       TRUE)
set(CMAKE_C_COMPILER_ID             GNU)
set(CMAKE_CXX_COMPILER_ID           GNU)

# Buscar arm-none-eabi-gcc en PATH o en rutas estándar de STM32CubeIDE / CLT
set(TOOLCHAIN_PREFIX arm-none-eabi-)

file(GLOB _st_gcc_candidates
    "C:/ST/STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin"
    "C:/ST/STM32CubeCLT_*/GNU-tools-for-STM32/bin"
    "$ENV{LOCALAPPDATA}/stm32cube/bundles/gnu-tools-for-stm32/*/bin"
)

find_program(ARM_GCC_EXECUTABLE
    NAMES ${TOOLCHAIN_PREFIX}gcc ${TOOLCHAIN_PREFIX}gcc.exe
    HINTS ${_st_gcc_candidates}
)

if(NOT ARM_GCC_EXECUTABLE)
    message(FATAL_ERROR "No se encontró arm-none-eabi-gcc. Añádelo al PATH o instala STM32CubeCLT / STM32CubeIDE.")
endif()

get_filename_component(TOOLCHAIN_BIN_DIR "${ARM_GCC_EXECUTABLE}" DIRECTORY)

if(CMAKE_HOST_WIN32)
    set(_HOST_EXE ".exe")
else()
    set(_HOST_EXE "")
endif()

set(CMAKE_C_COMPILER    "${TOOLCHAIN_BIN_DIR}/${TOOLCHAIN_PREFIX}gcc${_HOST_EXE}")
set(CMAKE_ASM_COMPILER  "${CMAKE_C_COMPILER}")
set(CMAKE_CXX_COMPILER  "${TOOLCHAIN_BIN_DIR}/${TOOLCHAIN_PREFIX}g++${_HOST_EXE}")
set(CMAKE_OBJCOPY       "${TOOLCHAIN_BIN_DIR}/${TOOLCHAIN_PREFIX}objcopy${_HOST_EXE}")
set(CMAKE_SIZE          "${TOOLCHAIN_BIN_DIR}/${TOOLCHAIN_PREFIX}size${_HOST_EXE}")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
