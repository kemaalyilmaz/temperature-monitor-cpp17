
#include "TemperatureSensor.hpp"

namespace
{
    constexpr std::uint8_t kDeviceAddress = 0x48U;

    constexpr std::uint16_t kSignBitMask = 0x0800U;
    constexpr std::int16_t kTwosComplementRange = 4096;
    constexpr float kCelsiusPerCount = 0.0625f;

    enum class Tmp101Register : std::uint8_t
    {
        Temperature = 0x00U,
        Configuration = 0x01U,
        LowLimit = 0x02U,
        HighLimit = 0x03U
    };
}

TemperatureSensor::TemperatureSensor(II2cBus& bus)
    : bus_(bus)
{
}

SensorStatus TemperatureSensor::readTemperature(float& temperatureCelsius) noexcept
{
    constexpr std::uint8_t registerAddress =
        static_cast<std::uint8_t>(Tmp101Register::Temperature);

    std::uint8_t rawData[2] = {0U, 0U};

    const I2cStatus status = bus_.writeRead(
        kDeviceAddress, &registerAddress, 1U,
        rawData, sizeof(rawData));

    if (status != I2cStatus::Ok)
    {
        return SensorStatus::CommunicationError;
    }

    const std::uint16_t raw12 = static_cast<std::uint16_t>(
        (static_cast<std::uint32_t>(rawData[0]) << 4U) |
        (static_cast<std::uint32_t>(rawData[1]) >> 4U));

    std::int16_t signedRaw = static_cast<std::int16_t>(raw12);

    if ((raw12 & kSignBitMask) != 0U)
    {
        signedRaw = static_cast<std::int16_t>(
            signedRaw - kTwosComplementRange);
    }

    temperatureCelsius =
        static_cast<float>(signedRaw) * kCelsiusPerCount;

    return SensorStatus::Ok;
}
