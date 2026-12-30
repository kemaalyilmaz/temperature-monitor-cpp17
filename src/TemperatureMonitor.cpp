
#include "TemperatureMonitor.hpp"

#include <cmath>
#include <type_traits>

TemperatureMonitor::TemperatureMonitor(
    ITemperatureSensor& sensor,
    TemperatureAlarm& alarm,
    std::chrono::milliseconds freshnessTimeout) noexcept
    : sensor_(sensor),
      alarm_(alarm),
      freshnessTimeout_(freshnessTimeout)
{
}

MonitorResult TemperatureMonitor::process() noexcept
{
    return process(Clock::now());
}

MonitorResult TemperatureMonitor::process(
    TimePoint now) noexcept
{
    if (freshnessTimeout_ <=
        std::chrono::milliseconds::zero())
    {
        return {
            MonitorStatus::InvalidConfiguration,
            std::nullopt,
            std::nullopt,
            AlarmEvent::None,
            MeasurementFreshness::NotConfigured,
            sensorHealth_,
            SensorFaultEvent::None
        };
    }

    if (lastProcessTime_.has_value() &&
        now < *lastProcessTime_)
    {
        return {
            MonitorStatus::InvalidTime,
            std::nullopt,
            std::nullopt,
            AlarmEvent::None,
            MeasurementFreshness::InvalidTime,
            sensorHealth_,
            SensorFaultEvent::None
        };
    }

    lastProcessTime_ = now;

    float temperatureCelsius = 0.0f;

    const SensorStatus sensorStatus =
        sensor_.readTemperature(temperatureCelsius);

    if (sensorStatus != SensorStatus::Ok)
    {
        const SensorFaultEvent faultEvent =
            updateSensorHealth(false);

        return {
            MonitorStatus::SensorError,
            sensorStatus,
            std::nullopt,
            AlarmEvent::None,
            freshnessAt(now),
            sensorHealth_,
            faultEvent
        };
    }

    const bool validMeasurement =
        std::isfinite(temperatureCelsius);

    if (validMeasurement)
    {
        lastValidMeasurementTime_ = now;
    }

    const SensorFaultEvent faultEvent =
        updateSensorHealth(validMeasurement);

    const AlarmResult alarmResult =
        alarm_.update(temperatureCelsius);

    if (alarmResult.status != AlarmStatus::Ok)
    {
        return {
            MonitorStatus::AlarmError,
            sensorStatus,
            alarmResult.status,
            AlarmEvent::None,
            freshnessAt(now),
            sensorHealth_,
            faultEvent
        };
    }

    return {
        MonitorStatus::Ok,
        sensorStatus,
        alarmResult.status,
        alarmResult.event,
        freshnessAt(now),
        sensorHealth_,
        faultEvent
    };
}

SensorFaultEvent TemperatureMonitor::updateSensorHealth(
    bool validMeasurement) noexcept
{
    if (validMeasurement)
    {
        const bool recovering =
            (sensorHealth_ == SensorHealth::Fault);

        sensorHealth_ = SensorHealth::Healthy;

        return recovering
            ? SensorFaultEvent::Cleared
            : SensorFaultEvent::None;
    }

    const bool activating =
        (sensorHealth_ != SensorHealth::Fault);

    sensorHealth_ = SensorHealth::Fault;

    return activating
        ? SensorFaultEvent::Activated
        : SensorFaultEvent::None;
}

SensorHealth TemperatureMonitor::sensorHealth() const noexcept
{
    return sensorHealth_;
}

MeasurementFreshness TemperatureMonitor::freshnessAt(
    TimePoint now) const noexcept
{
    if (freshnessTimeout_ <=
        std::chrono::milliseconds::zero())
    {
        return MeasurementFreshness::NotConfigured;
    }

    if (lastProcessTime_.has_value() &&
        now < *lastProcessTime_)
    {
        return MeasurementFreshness::InvalidTime;
    }

    if (!lastValidMeasurementTime_.has_value())
    {
        return MeasurementFreshness::NeverMeasured;
    }

    if (now < *lastValidMeasurementTime_)
    {
        return MeasurementFreshness::InvalidTime;
    }

    // Subtracting two extreme TimePoints can overflow a signed clock
    // duration, even if now is chronologically after the last reading.
    // Calculate the nonnegative tick difference with unsigned arithmetic.
    using Duration = Clock::duration;
    using Rep = Duration::rep;
    using UnsignedRep = std::make_unsigned_t<Rep>;

    static_assert(std::is_integral<Rep>::value &&
                      std::is_signed<Rep>::value,
                  "Steady-clock duration must have a signed integral representation");

    constexpr auto kTicksPerMillisecond =
        std::chrono::duration_cast<Duration>(
            std::chrono::milliseconds{1}).count();

    static_assert(kTicksPerMillisecond > 0 &&
                      std::chrono::duration_cast<std::chrono::milliseconds>(
                          Duration{kTicksPerMillisecond}) ==
                          std::chrono::milliseconds{1},
                  "Clock must represent milliseconds exactly");

    const auto nowTicks =
        static_cast<UnsignedRep>(now.time_since_epoch().count());
    const auto lastTicks = static_cast<UnsignedRep>(
        lastValidMeasurementTime_->time_since_epoch().count());

    const UnsignedRep elapsedTicks = nowTicks - lastTicks;
    const UnsignedRep elapsedMs = elapsedTicks /
        static_cast<UnsignedRep>(kTicksPerMillisecond);

    if (elapsedMs >=
        static_cast<UnsignedRep>(freshnessTimeout_.count()))
    {
        return MeasurementFreshness::Stale;
    }

    return MeasurementFreshness::Fresh;
}
