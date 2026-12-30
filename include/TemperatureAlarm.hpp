
#ifndef TEMPERATURE_ALARM_HPP
#define TEMPERATURE_ALARM_HPP

#include <cstdint>

enum class AlarmState : std::uint8_t
{
    Inactive,
    Active
};

enum class AlarmEvent : std::uint8_t
{
    None,
    Activated,
    Cleared
};

enum class AlarmStatus : std::uint8_t
{
    Ok,
    InvalidConfiguration,
    NotConfigured,
    InvalidMeasurement,
    ActiveAlarm
};

struct AlarmResult
{
    AlarmStatus status;
    AlarmEvent event;
};

class TemperatureAlarm final
{
public:
    TemperatureAlarm() noexcept = default;

    AlarmStatus configure(float highThresholdCelsius,
                          float lowThresholdCelsius) noexcept;

    AlarmResult update(float temperatureCelsius) noexcept;

    AlarmState state() const noexcept;


    TemperatureAlarm(const TemperatureAlarm&) = delete;
    TemperatureAlarm& operator=(const TemperatureAlarm&) = delete;

    TemperatureAlarm(TemperatureAlarm&&) = delete;
    TemperatureAlarm& operator=(TemperatureAlarm&&) = delete;


private:
    float highThresholdCelsius_{0.0f};
    float lowThresholdCelsius_{0.0f};

    AlarmState state_{AlarmState::Inactive};
    bool configured_{false};
};

#endif // TEMPERATURE_ALARM_HPP
