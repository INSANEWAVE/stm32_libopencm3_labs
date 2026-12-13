
message(CHECK_START "Sources")

set(APP_SOURCES
    main.cpp

    # Board
    board/led.cpp

    # Ethernet / lwIP
    network/ethernet.cpp
    network/tcp_server.cpp
    network/sys_now.cpp
)

add_executable(${CMAKE_PROJECT_NAME}
    ${APP_SOURCES}
)

# Заголовочные файлы
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/network
    ${CMAKE_SOURCE_DIR}/libs/lwip/src/include
)

# Библиотеки
target_link_libraries(${CMAKE_PROJECT_NAME}
    PRIVATE
        libopencm3
        lwipcore
)

# Стандарты языков
set_target_properties(${CMAKE_PROJECT_NAME}
    PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO

        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
)

# Копирование ELF
add_custom_command(TARGET ${CMAKE_PROJECT_NAME}
    POST_BUILD

    COMMAND ${CMAKE_COMMAND} -E copy
        "$<TARGET_FILE:${CMAKE_PROJECT_NAME}>"
        "${CMAKE_BINARY_DIR}/firmware"

    VERBATIM
)

message(CHECK_PASS "Done")
