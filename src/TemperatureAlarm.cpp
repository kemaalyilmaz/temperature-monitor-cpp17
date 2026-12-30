
#include "TemperatureAlarm.hpp"

#include <cmath>

AlarmStatus TemperatureAlarm::configure(
    float highThresholdCelsius,
    float lowThresholdCelsius) noexcept
{
    if ((!std::isfinite(highThresholdCelsius)) ||
        (!std::isfinite(lowThresholdCelsius)) ||
        (lowThresholdCelsius >= highThresholdCelsius))
    {
        return AlarmStatus::InvalidConfiguration;
    }

    if (state_ == AlarmState::Active)
    {
        return AlarmStatus::ActiveAlarm;
    }

    highThresholdCelsius_ = highThresholdCelsius;
    lowThresholdCelsius_ = lowThresholdCelsius;

    configured_ = true;

    return AlarmStatus::Ok;
}


AlarmResult TemperatureAlarm::update(
    float temperatureCelsius) noexcept
{
    if (!configured_)
    {
        return {AlarmStatus::NotConfigured,
                AlarmEvent::None};
    }

    if (!std::isfinite(temperatureCelsius))
    {
        return {AlarmStatus::InvalidMeasurement,
                AlarmEvent::None};
    }

    if (state_ == AlarmState::Inactive)
    {
        if (temperatureCelsius >= highThresholdCelsius_)
        {
            state_ = AlarmState::Active;

            return {AlarmStatus::Ok,
                    AlarmEvent::Activated};
        }
    }
    else
    {
        if (temperatureCelsius <= lowThresholdCelsius_)
        {
            state_ = AlarmState::Inactive;

            return {AlarmStatus::Ok,
                    AlarmEvent::Cleared};
        }
    }

    return {AlarmStatus::Ok, AlarmEvent::None};
}

AlarmState TemperatureAlarm::state() const noexcept
{
    return state_;
}
