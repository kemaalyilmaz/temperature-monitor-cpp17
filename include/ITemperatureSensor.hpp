
#ifndef I_TEMPERATURE_SENSOR_HPP
#define I_TEMPERATURE_SENSOR_HPP

#include <cstdint>

enum class SensorStatus : std::uint8_t
{
    Ok,
    CommunicationError,
    InvalidData
};

class ITemperatureSensor
{
public:
    virtual ~ITemperatureSensor() = default;

    virtual SensorStatus readTemperature(
        float& temperatureCelsius) noexcept = 0;
};

#endif // I_TEMPERATURE_SENSOR_HPP
