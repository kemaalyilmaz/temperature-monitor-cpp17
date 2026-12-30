
#include "TemperatureAlarm.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace
{
    constexpr float kHighThreshold = 70.0f;
    constexpr float kLowThreshold = 65.0f;

    int failures = 0;

    void check(bool condition, const char* description)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << description << '\n';
            ++failures;
        }
    }

    void checkResult(const AlarmResult& result,
                    AlarmStatus expectedStatus,
                    AlarmEvent expectedEvent,
                    const char* description)
    {
        check((result.status == expectedStatus) &&
            (result.event == expectedEvent),
            description);
    }

    void testActivationAndHysteresis()
    {
        TemperatureAlarm alarm;

        check(alarm.configure(kHighThreshold,
                            kLowThreshold) == AlarmStatus::Ok,
            "Valid configuration");

        checkResult(alarm.update(69.9f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Below high threshold");

        checkResult(alarm.update(70.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Activated,
                    "Activate at exact high threshold");

        check(alarm.state() == AlarmState::Active,
            "State is active");

        checkResult(alarm.update(70.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "No duplicate activation");

        checkResult(alarm.update(75.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Remain active above threshold");

        checkResult(alarm.update(67.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Remain active in hysteresis band");

        checkResult(alarm.update(65.1f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Remain active above clear threshold");

        checkResult(alarm.update(65.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Cleared,
                    "Clear at exact low threshold");

        check(alarm.state() == AlarmState::Inactive,
            "State is inactive");

        checkResult(alarm.update(65.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "No duplicate clear");

        checkResult(alarm.update(67.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Remain inactive in hysteresis band");

        checkResult(alarm.update(70.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Activated,
                    "Reactivate after clearing");
    }

    void testConfiguration()
    {
        TemperatureAlarm alarm;

        check(alarm.state() == AlarmState::Inactive,
            "Initial state is inactive");

        checkResult(alarm.update(80.0f),
                    AlarmStatus::NotConfigured,
                    AlarmEvent::None,
                    "Update before configuration");

        check(alarm.configure(65.0f, 70.0f) ==
                AlarmStatus::InvalidConfiguration,
            "Reversed thresholds rejected");

        check(alarm.configure(70.0f, 70.0f) ==
                AlarmStatus::InvalidConfiguration,
            "Equal thresholds rejected");

        check(alarm.configure(
                std::numeric_limits<float>::infinity(),
                65.0f) ==
                AlarmStatus::InvalidConfiguration,
            "Infinite threshold rejected");

        check(alarm.configure(
                std::numeric_limits<float>::quiet_NaN(),
                65.0f) ==
                AlarmStatus::InvalidConfiguration,
            "NaN threshold rejected");

        checkResult(alarm.update(80.0f),
                    AlarmStatus::NotConfigured,
                    AlarmEvent::None,
                    "Invalid configuration not accepted");
    }

    void testInvalidMeasurement()
    {
        TemperatureAlarm alarm;

        check(alarm.configure(70.0f, 65.0f) ==
                AlarmStatus::Ok,
            "Configure for invalid measurement test");

        checkResult(alarm.update(75.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Activated,
                    "Activate before invalid measurement");

        checkResult(
            alarm.update(
                std::numeric_limits<float>::quiet_NaN()),
            AlarmStatus::InvalidMeasurement,
            AlarmEvent::None,
            "NaN measurement rejected");

        check(alarm.state() == AlarmState::Active,
            "NaN does not change alarm state");

        checkResult(
            alarm.update(
                std::numeric_limits<float>::infinity()),
            AlarmStatus::InvalidMeasurement,
            AlarmEvent::None,
            "Infinite measurement rejected");

        check(alarm.state() == AlarmState::Active,
            "Infinity does not change alarm state");

        checkResult(alarm.update(65.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Cleared,
                    "Alarm clears after valid measurement");
    }

    void testNegativeTemperature()
    {
        TemperatureAlarm alarm;

        check(alarm.configure(-10.0f, -15.0f) ==
                AlarmStatus::Ok,
            "Negative thresholds accepted");

        checkResult(alarm.update(-12.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Negative temperature below high threshold");

        checkResult(alarm.update(-10.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Activated,
                    "Negative high threshold activates");

        checkResult(alarm.update(-15.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Cleared,
                    "Negative low threshold clears");
    }

    void testReconfiguration()
    {
        TemperatureAlarm alarm;

        // Initial configuration.
        check(alarm.configure(70.0f, 65.0f) ==
                  AlarmStatus::Ok,
              "Initial configuration accepted");

        // Invalid reconfiguration while inactive.
        check(alarm.configure(60.0f, 75.0f) ==
                  AlarmStatus::InvalidConfiguration,
              "Invalid reconfiguration rejected");

        // Original thresholds must remain unchanged.
        checkResult(alarm.update(69.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Original high threshold preserved");

        checkResult(alarm.update(70.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Activated,
                    "Original threshold activates alarm");

        // Invalid configuration while active.
        check(alarm.configure(60.0f, 75.0f) ==
                  AlarmStatus::InvalidConfiguration,
              "Invalid configuration rejected while active");

        // Valid configuration is also rejected while active.
        check(alarm.configure(80.0f, 75.0f) ==
                  AlarmStatus::ActiveAlarm,
              "Active alarm reconfiguration rejected");

        check(alarm.state() == AlarmState::Active,
              "Active state preserved");

        checkResult(alarm.update(67.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Original hysteresis preserved");

        checkResult(alarm.update(65.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Cleared,
                    "Alarm cleared at original low threshold");

        // Valid reconfiguration while inactive.
        check(alarm.configure(80.0f, 75.0f) ==
                  AlarmStatus::Ok,
              "Reconfiguration accepted while inactive");

        check(alarm.state() == AlarmState::Inactive,
              "Reconfiguration keeps inactive state");

        checkResult(alarm.update(79.9f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Below new high threshold");

        checkResult(alarm.update(80.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Activated,
                    "Activate at new high threshold");

        checkResult(alarm.update(75.1f),
                    AlarmStatus::Ok,
                    AlarmEvent::None,
                    "Remain active above new clear threshold");

        checkResult(alarm.update(75.0f),
                    AlarmStatus::Ok,
                    AlarmEvent::Cleared,
                    "Clear at new low threshold");
    }
} // namespace

int main()
{
    testActivationAndHysteresis();
    testConfiguration();
    testInvalidMeasurement();
    testNegativeTemperature();
    testReconfiguration();

    if (failures != 0)
    {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All TemperatureAlarm tests passed\n";
    return 0;
}
