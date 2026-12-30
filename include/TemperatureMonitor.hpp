#ifndef TEMPERATURE_MONITOR_HPP
#define TEMPERATURE_MONITOR_HPP

#include "ITemperatureSensor.hpp"
#include "TemperatureAlarm.hpp"

#include <chrono>
#include <cstdint>
#include <optional>

enum class MonitorStatus : std::uint8_t
{
    Ok,
    SensorError,
    AlarmError,
    InvalidConfiguration,
    InvalidTime
};

enum class MeasurementFreshness : std::uint8_t
{
    NotConfigured,
    NeverMeasured,
    Fresh,
    Stale,
    InvalidTime
};

enum class SensorHealth : std::uint8_t
{
    Unknown,
    Healthy,
    Fault
};

enum class SensorFaultEvent : std::uint8_t
{
    None,
    Activated,
    Cleared
};

struct MonitorResult
{
    MonitorStatus status;
    std::optional<SensorStatus> sensorStatus;
    std::optional<AlarmStatus> alarmStatus;
    AlarmEvent alarmEvent;
    MeasurementFreshness freshness;
    SensorHealth sensorHealth;
    SensorFaultEvent sensorFaultEvent;
};

class TemperatureMonitor final
{
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    TemperatureMonitor(
        ITemperatureSensor& sensor,
        TemperatureAlarm& alarm,
        std::chrono::milliseconds freshnessTimeout) noexcept;

    TemperatureMonitor(const TemperatureMonitor&) = delete;
    TemperatureMonitor& operator=(const TemperatureMonitor&) = delete;

    TemperatureMonitor(TemperatureMonitor&&) = delete;
    TemperatureMonitor& operator=(TemperatureMonitor&&) = delete;

    MonitorResult process() noexcept;
    MonitorResult process(TimePoint now) noexcept;

    MeasurementFreshness freshnessAt(
        TimePoint now) const noexcept;

    SensorHealth sensorHealth() const noexcept;

private:
    SensorFaultEvent updateSensorHealth(
        bool validMeasurement) noexcept;

    ITemperatureSensor& sensor_;
    TemperatureAlarm& alarm_;

    std::chrono::milliseconds freshnessTimeout_;

    std::optional<TimePoint> lastProcessTime_{};
    std::optional<TimePoint> lastValidMeasurementTime_{};

    SensorHealth sensorHealth_{SensorHealth::Unknown};
};

#endif // TEMPERATURE_MONITOR_HPP
