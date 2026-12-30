
#ifndef TEMPERATURE_SENSOR_HPP
#define TEMPERATURE_SENSOR_HPP

#include "ITemperatureSensor.hpp"
#include "II2cBus.hpp"

class TemperatureSensor final : public ITemperatureSensor
{
public:
    explicit TemperatureSensor(II2cBus& bus);

    /**
     * @brief Reads the temperature in Celsius.
     *
     * @param[out] temperatureCelsius Temperature value on success.
     * @return Status of the sensor operation.
     *
     * @note On failure, temperatureCelsius remains unchanged.
     */
    SensorStatus readTemperature(
        float& temperatureCelsius) noexcept override;

    TemperatureSensor(const TemperatureSensor&) = delete;
    TemperatureSensor& operator=(const TemperatureSensor&) = delete;

    TemperatureSensor(TemperatureSensor&&) = delete;
    TemperatureSensor& operator=(TemperatureSensor&&) = delete;

private:
    II2cBus& bus_;
};

#endif // TEMPERATURE_SENSOR_HPP