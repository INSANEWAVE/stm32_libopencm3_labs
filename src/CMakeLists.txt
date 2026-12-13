message(CHECK_START "Sources")

# -------------------------------------------------
# Исходники основной программы
# -------------------------------------------------

set(APP_SOURCES
    main.cpp

    # Управление светодиодом
    board/led.cpp

    # Сетевые модули добавим позже:
    network/ethernet.cpp
    network/tcp_server.cpp
)

# -------------------------------------------------
# Создание исполняемого файла
# -------------------------------------------------

add_executable(${CMAKE_PROJECT_NAME}
    ${APP_SOURCES}
)

# -------------------------------------------------
# Пути к заголовочным файлам
# -------------------------------------------------

target_include_directories(${CMAKE_PROJECT_NAME}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# -------------------------------------------------
# Подключение libopencm3
# -------------------------------------------------

target_link_libraries(${CMAKE_PROJECT_NAME}
    PRIVATE
        libopencm3
        lwipcore
)

# -------------------------------------------------
# Стандарты языков
# -------------------------------------------------

set_target_properties(${CMAKE_PROJECT_NAME}
    PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO

        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
)

# -------------------------------------------------
# Копирование прошивки после сборки
# -------------------------------------------------

add_custom_command(TARGET ${CMAKE_PROJECT_NAME}
    POST_BUILD

    COMMAND ${CMAKE_COMMAND} -E copy
        "$<TARGET_FILE:${CMAKE_PROJECT_NAME}>"
        "${CMAKE_BINARY_DIR}/firmware"

    VERBATIM
)

message(CHECK_PASS "Done")