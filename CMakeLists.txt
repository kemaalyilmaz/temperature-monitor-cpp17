cmake_minimum_required(VERSION 3.16)

project(temperature_driver LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Production driver library
add_library(temperature_driver STATIC
    src/TemperatureSensor.cpp
    src/II2cBus.cpp
    src/LinuxI2cBus.cpp
    src/TemperatureAlarm.cpp
    src/TemperatureMonitor.cpp
)

target_include_directories(temperature_driver
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Demo application
add_executable(temperature_demo
    main.cpp
    tests/MockI2cBus.cpp
)

target_include_directories(temperature_demo
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/tests
)

target_link_libraries(temperature_demo
    PRIVATE
        temperature_driver
)

# Automated tests
include(CTest)

if(BUILD_TESTING)
    add_executable(temperature_tests
        tests/TemperatureSensorTests.cpp
        tests/MockI2cBus.cpp
    )

    target_include_directories(temperature_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/tests
    )

    target_link_libraries(temperature_tests
        PRIVATE
            temperature_driver
    )

    add_test(
        NAME temperature_sensor_tests
        COMMAND temperature_tests
    )

    add_executable(linux_i2c_tests
        tests/LinuxI2cBusTests.cpp
    )

    target_link_libraries(linux_i2c_tests
        PRIVATE
            temperature_driver
    )

    add_test(
        NAME linux_i2c_tests
        COMMAND linux_i2c_tests
    )

    add_executable(temperature_alarm_tests
        tests/TemperatureAlarmTests.cpp
    )

    target_link_libraries(temperature_alarm_tests
        PRIVATE temperature_driver
    )

    add_test(
        NAME TemperatureAlarmTests
        COMMAND temperature_alarm_tests
    )


    add_executable(temperature_monitor_tests
        tests/TemperatureMonitorTests.cpp
    )

    target_link_libraries(temperature_monitor_tests
        PRIVATE temperature_driver
    )

    add_test(
        NAME TemperatureMonitorTests
        COMMAND temperature_monitor_tests
    )

    add_test(NAME temperature_demo_smoke COMMAND temperature_demo)

endif()
