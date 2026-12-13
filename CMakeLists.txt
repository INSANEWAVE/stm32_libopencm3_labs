# Минимальная версия CMake
cmake_minimum_required(VERSION 3.25)

# Компилятор ARM GCC.
# Важно: указать до команды project().
set(CMAKE_TOOLCHAIN_FILE
    "${CMAKE_CURRENT_LIST_DIR}/cmake/arm-none-eabi-gcc.cmake"
)

# Название проекта и используемые языки
project(mk_sw LANGUAGES C CXX ASM)

# Микроконтроллер
set(DEVICE stm32f407ve)

# Генерация compile_commands.json для VS Code
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Подключаем библиотеки
add_subdirectory(libs/libopencm3)

# Подключаем основную программу
add_subdirectory(src)

# Подключаем конфигурацию прошивки и отладки
add_subdirectory(flash_n_debug)