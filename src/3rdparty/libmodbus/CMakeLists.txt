cmake_minimum_required(VERSION 3.16)

project(modbus LANGUAGES C)

set(MODBUS_SOURCES
    modbus.c
    modbus-rtu.c
    modbus-tcp.c
    modbus-data.c

    modbus.h
    modbus-private.h
    modbus-rtu.h
    modbus-rtu-private.h
    modbus-tcp.h
    modbus-tcp-private.h
    modbus-version.h
    config.h
)

add_library(modbus SHARED ${MODBUS_SOURCES})

target_include_directories(modbus PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(WIN32)
    target_compile_definitions(modbus PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(modbus PRIVATE ws2_32)
else()
    target_link_libraries(modbus PRIVATE m pthread)
endif()
