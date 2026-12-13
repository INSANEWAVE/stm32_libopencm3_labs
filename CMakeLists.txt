
# Минимальная версия CMake
cmake_minimum_required(VERSION 3.25)

# ARM Toolchain
set(CMAKE_TOOLCHAIN_FILE
    "${CMAKE_CURRENT_LIST_DIR}/cmake/arm-none-eabi-gcc.cmake"
)

project(mk_sw LANGUAGES C CXX ASM)

# Микроконтроллер
set(DEVICE stm32f407ve)

# Генерация compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# -------------------------------------------------
# libopencm3
# -------------------------------------------------

add_subdirectory(libs/libopencm3)

# -------------------------------------------------
# lwIP
# -------------------------------------------------

set(LWIP_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/lwip"
)

set(LWIP_INCLUDE_DIRS
    "${LWIP_DIR}/src/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/network"
)

set(LWIP_COMPILER_FLAGS "")
set(LWIP_DEFINITIONS "")

# Не используем SLIP-интерфейс
set(LWIP_EXCLUDE_SLIPIF ON)

# Подключаем официальные списки исходников lwIP
include("${LWIP_DIR}/src/Filelists.cmake")

# -------------------------------------------------
# Основная программа
# -------------------------------------------------

add_subdirectory(src)

# -------------------------------------------------
# Прошивка и отладка
# -------------------------------------------------

add_subdirectory(flash_n_debug)
