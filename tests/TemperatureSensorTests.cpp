
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <type_traits>
#include <utility>

#include "TemperatureSensor.hpp"
#include "MockI2cBus.hpp"

static_assert(
    noexcept(std::declval<II2cBus&>().write(
        std::uint8_t{}, std::declval<const std::uint8_t*>(),
        std::size_t{})),
    "Public write interface must be noexcept");

static_assert(
    noexcept(std::declval<II2cBus&>().writeRead(
        std::uint8_t{}, std::declval<const std::uint8_t*>(),
        std::size_t{}, std::declval<std::uint8_t*>(),
        std::size_t{})),
    "Public writeRead interface must be noexcept");

namespace
{
    struct TemperatureTestCase
    {
        const char* name;
        std::uint8_t msb;
        std::uint8_t lsb;
        float expectedCelsius;
    };

    bool testTemperature(const TemperatureTestCase& testCase)
    {
        MockI2cBus mockBus;
        mockBus.setReadResponse(
            testCase.msb, testCase.lsb, I2cStatus::Ok);

        TemperatureSensor sensor(mockBus);

        float temperatureCelsius = 999.0f;

        const SensorStatus status =
            sensor.readTemperature(temperatureCelsius);

        constexpr float kTolerance = 0.0001f;

        const bool passed =
            (status == SensorStatus::Ok) &&
            (std::fabs(temperatureCelsius - testCase.expectedCelsius) < kTolerance);

        std::cout << testCase.name
                  << ": " << (passed ? "PASS" : "FAIL") << '\n';

        return passed;
    }

    bool testCommunicationError()
    {
        MockI2cBus mockBus;
        mockBus.setReadResponse(0x00U, 0x00U, I2cStatus::Timeout);

        TemperatureSensor sensor(mockBus);

        float temperatureCelsius = 42.0f;

        const SensorStatus status =
            sensor.readTemperature(temperatureCelsius);

        const bool passed =
            (status == SensorStatus::CommunicationError) &&
            (temperatureCelsius == 42.0f);

        std::cout << "I2C timeout: "
                  << (passed ? "PASS" : "FAIL") << '\n';

        return passed;
    }
}

int main()
{
    constexpr std::array<TemperatureTestCase, 5> kTestCases{{
        {"25 C",   0x19U, 0x00U,  25.0f},
        {"-25 C",  0xE7U, 0x00U, -25.0f},
        {"0 C",    0x00U, 0x00U,   0.0f},
        {"0.5 C",  0x00U, 0x80U,   0.5f},
        {"-0.5 C", 0xFFU, 0x80U,  -0.5f}
    }};

    bool allPassed = true;

    for (const TemperatureTestCase& testCase : kTestCases)
    {
        if (!testTemperature(testCase))
        {
            allPassed = false;
        }
    }

    if (!testCommunicationError())
    {
        allPassed = false;
    }

    return allPassed ? 0 : 1;
}
