#include "MockI2cBus.hpp"
#include "TemperatureAlarm.hpp"
#include "TemperatureMonitor.hpp"
#include "TemperatureSensor.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>

namespace
{
    using namespace std::chrono_literals;

    struct Sample
    {
        std::chrono::milliseconds elapsed;
        const char* label;
        std::uint8_t msb; // Integral Celsius values encoded as TMP101 bytes.
        I2cStatus busStatus;
        AlarmState state;
        AlarmEvent alarmEvent;
        SensorFaultEvent faultEvent;
        MeasurementFreshness freshness;
    };

    const char* name(AlarmState value)
    {
        return value == AlarmState::Active ? "ACTIVE" : "INACTIVE";
    }

    const char* name(AlarmEvent value)
    {
        switch (value)
        {
            case AlarmEvent::Activated: return "ACTIVATED";
            case AlarmEvent::Cleared: return "CLEARED";
            case AlarmEvent::None: return "-";
        }
        return "?";
    }

    const char* name(SensorFaultEvent value)
    {
        switch (value)
        {
            case SensorFaultEvent::Activated: return "FAULT";
            case SensorFaultEvent::Cleared: return "RECOVERED";
            case SensorFaultEvent::None: return "-";
        }
        return "?";
    }

    const char* name(MeasurementFreshness value)
    {
        switch (value)
        {
            case MeasurementFreshness::Fresh: return "FRESH";
            case MeasurementFreshness::Stale: return "STALE";
            case MeasurementFreshness::NeverMeasured: return "NEVER_MEASURED";
            case MeasurementFreshness::NotConfigured: return "NOT_CONFIGURED";
            case MeasurementFreshness::InvalidTime: return "INVALID_TIME";
        }
        return "?";
    }
}

int main()
{
    // The demo exercises the real TMP101 decoder through a simulated I2C bus.
    // No physical sensor, sleep, or wall-clock dependency is required.
    MockI2cBus bus;
    TemperatureSensor sensor(bus);
    TemperatureAlarm alarm;

    if (alarm.configure(70.0f, 65.0f) != AlarmStatus::Ok)
    {
        std::cerr << "Alarm configuration failed\n";
        return 1;
    }

    TemperatureMonitor monitor(sensor, alarm, 1000ms);
    using A = AlarmState;
    using E = AlarmEvent;
    using F = SensorFaultEvent;
    using M = MeasurementFreshness;

    const std::array<Sample, 7> samples{{
        {0ms,    "68 C",    68U, I2cStatus::Ok,      A::Inactive, E::None,      F::None,      M::Fresh},
        {100ms,  "70 C",    70U, I2cStatus::Ok,      A::Active,   E::Activated, F::None,      M::Fresh},
        {200ms,  "67 C",    67U, I2cStatus::Ok,      A::Active,   E::None,      F::None,      M::Fresh},
        {300ms,  "timeout",  0U, I2cStatus::Timeout, A::Active,   E::None,      F::Activated, M::Fresh},
        {1300ms, "timeout",  0U, I2cStatus::Timeout, A::Active,   E::None,      F::None,      M::Stale},
        {1400ms, "65 C",    65U, I2cStatus::Ok,      A::Inactive, E::Cleared,   F::Cleared,   M::Fresh},
        {1500ms, "72 C",    72U, I2cStatus::Ok,      A::Active,   E::Activated, F::None,      M::Fresh},
    }};

    bool passed = true;
    const TemperatureMonitor::TimePoint origin{};
    std::cout << "Time(ms) | Input | Alarm | Alarm event | Sensor event | Freshness\n";
    for (const Sample& sample : samples)
    {
        bus.setReadResponse(sample.msb, 0U, sample.busStatus);
        const MonitorResult result = monitor.process(origin + sample.elapsed);
        std::cout << sample.elapsed.count() << " | " << sample.label
                  << " | " << name(alarm.state())
                  << " | " << name(result.alarmEvent)
                  << " | " << name(result.sensorFaultEvent)
                  << " | " << name(result.freshness) << '\n';

        const MonitorStatus expectedStatus = sample.busStatus == I2cStatus::Ok
            ? MonitorStatus::Ok : MonitorStatus::SensorError;
        passed = passed && result.status == expectedStatus
            && alarm.state() == sample.state
            && result.alarmEvent == sample.alarmEvent
            && result.sensorFaultEvent == sample.faultEvent
            && result.freshness == sample.freshness;
    }

    std::cout << "Demo verification: " << (passed ? "PASS" : "FAIL") << '\n';
    return passed ? 0 : 1;
}
