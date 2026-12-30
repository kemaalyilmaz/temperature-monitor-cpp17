
#include "TemperatureMonitor.hpp"

#include <iostream>
#include <limits>
#include <type_traits>
#include <utility>

static_assert(
    !std::is_copy_constructible<TemperatureMonitor>::value,
    "Monitor copy must be disabled");

static_assert(
    !std::is_move_constructible<TemperatureMonitor>::value,
    "Monitor move must be disabled");

static_assert(
    !std::is_copy_constructible<TemperatureAlarm>::value,
    "Alarm copy must be disabled");

static_assert(
    !std::is_move_constructible<TemperatureAlarm>::value,
    "Alarm move must be disabled");

static_assert(
    noexcept(
        std::declval<ITemperatureSensor&>()
            .readTemperature(std::declval<float&>())),
    "Sensor interface must be noexcept");

static_assert(
    noexcept(std::declval<TemperatureMonitor&>().process()),
    "Monitor process must be noexcept");

static_assert(
    noexcept(std::declval<TemperatureMonitor&>().process(
        std::declval<TemperatureMonitor::TimePoint>())),
    "Timed process must be noexcept");

namespace
{
    using TimePoint = TemperatureMonitor::TimePoint;
    using std::chrono::milliseconds;

    constexpr milliseconds kTimeout{1000};
    const TimePoint kStart{};

    int failures = 0;

    void check(bool condition, const char* description)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << description << '\n';
            ++failures;
        }
    }

    class FakeTemperatureSensor final
        : public ITemperatureSensor
    {
    public:
        void setMeasurement(
            float temperature,
            SensorStatus status) noexcept
        {
            temperature_ = temperature;
            status_ = status;
        }

        SensorStatus readTemperature(
            float& output) noexcept override
        {
            ++calls_;

            if (status_ == SensorStatus::Ok)
            {
                output = temperature_;
            }

            return status_;
        }

        int calls() const noexcept
        {
            return calls_;
        }

    private:
        float temperature_{0.0f};
        SensorStatus status_{SensorStatus::Ok};
        int calls_{0};
    };

    void testSensorErrorsAndStaleness()
    {
        FakeTemperatureSensor sensor;
        TemperatureAlarm alarm;

        check(alarm.configure(70.0f, 65.0f) ==
                  AlarmStatus::Ok,
              "Initial alarm configuration");

        TemperatureMonitor monitor(sensor, alarm, kTimeout);

        check(monitor.freshnessAt(kStart) ==
                  MeasurementFreshness::NeverMeasured,
              "No initial measurement");

        sensor.setMeasurement(
            0.0f, SensorStatus::CommunicationError);

        auto result = monitor.process(kStart);

        check(result.status == MonitorStatus::SensorError,
              "Initial sensor error");

        check(result.freshness ==
                  MeasurementFreshness::NeverMeasured,
              "Failure does not create valid measurement");

        check(!result.alarmStatus.has_value(),
              "Alarm not evaluated on sensor failure");

        sensor.setMeasurement(75.0f, SensorStatus::Ok);

        result = monitor.process(
            kStart + milliseconds{100});

        check(result.status == MonitorStatus::Ok,
              "Successful measurement");

        check(result.alarmEvent == AlarmEvent::Activated,
              "Alarm activated");

        check(result.freshness ==
                  MeasurementFreshness::Fresh,
              "Measurement is fresh");

        sensor.setMeasurement(
            0.0f, SensorStatus::CommunicationError);

        result = monitor.process(
            kStart + milliseconds{200});

        check(result.status == MonitorStatus::SensorError,
              "Communication error reported");

        check(result.alarmEvent == AlarmEvent::None,
              "Communication error produces no alarm event");

        check(alarm.state() == AlarmState::Active,
              "Alarm remains active");

        sensor.setMeasurement(
            0.0f, SensorStatus::InvalidData);

        result = monitor.process(
            kStart + milliseconds{1099});

        check(result.freshness ==
                  MeasurementFreshness::Fresh,
              "Still fresh before timeout");

        check(result.sensorStatus ==
                  SensorStatus::InvalidData,
              "InvalidData status preserved");

        result = monitor.process(
            kStart + milliseconds{1100});

        check(result.freshness ==
                  MeasurementFreshness::Stale,
              "Stale at exact timeout");

        check(alarm.state() == AlarmState::Active,
              "Stale data does not clear alarm");

        check(monitor.freshnessAt(
                  kStart + milliseconds{5000}) ==
                  MeasurementFreshness::Stale,
              "Staleness detected without another read");

        sensor.setMeasurement(65.0f, SensorStatus::Ok);

        result = monitor.process(
            kStart + milliseconds{5000});

        check(result.status == MonitorStatus::Ok,
              "Sensor recovered");

        check(result.freshness ==
                  MeasurementFreshness::Fresh,
              "Valid reading restores freshness");

        check(result.alarmEvent == AlarmEvent::Cleared,
              "Valid recovery reading clears alarm");
    }

    void testInvalidMeasurements()
    {
        FakeTemperatureSensor sensor;
        TemperatureAlarm alarm;

        check(alarm.configure(70.0f, 65.0f) ==
                  AlarmStatus::Ok,
              "Configure invalid measurement test");

        TemperatureMonitor monitor(sensor, alarm, kTimeout);

        sensor.setMeasurement(75.0f, SensorStatus::Ok);

        auto result = monitor.process(kStart);

        check(result.alarmEvent == AlarmEvent::Activated,
              "Initial activation");

        sensor.setMeasurement(
            std::numeric_limits<float>::quiet_NaN(),
            SensorStatus::Ok);

        result = monitor.process(
            kStart + milliseconds{1000});

        check(result.status == MonitorStatus::AlarmError,
              "NaN reported as alarm evaluation error");

        check(result.alarmStatus ==
                  AlarmStatus::InvalidMeasurement,
              "Invalid measurement status preserved");

        check(result.freshness ==
                  MeasurementFreshness::Stale,
              "NaN does not refresh measurement");

        check(alarm.state() == AlarmState::Active,
              "NaN preserves alarm state");

        sensor.setMeasurement(
            std::numeric_limits<float>::infinity(),
            SensorStatus::Ok);

        result = monitor.process(
            kStart + milliseconds{1001});

        check(result.alarmStatus ==
                  AlarmStatus::InvalidMeasurement,
              "Infinity rejected");

        check(result.freshness ==
                  MeasurementFreshness::Stale,
              "Infinity does not refresh measurement");

        sensor.setMeasurement(70.0f, SensorStatus::Ok);

        result = monitor.process(
            kStart + milliseconds{1002});

        check(result.status == MonitorStatus::Ok,
              "Valid reading after invalid values");

        check(result.freshness ==
                  MeasurementFreshness::Fresh,
              "Freshness recovered");

        check(result.alarmEvent == AlarmEvent::None,
              "No duplicate activation");
    }

    void testAlarmConfigurationAndClock()
    {
        FakeTemperatureSensor sensor;
        TemperatureAlarm alarm;

        TemperatureMonitor monitor(sensor, alarm, kTimeout);

        sensor.setMeasurement(75.0f, SensorStatus::Ok);

        auto result = monitor.process(kStart);

        check(result.status == MonitorStatus::AlarmError,
              "Unconfigured alarm reported");

        check(result.alarmStatus ==
                  AlarmStatus::NotConfigured,
              "Detailed alarm configuration error");

        check(result.freshness ==
                  MeasurementFreshness::Fresh,
              "Valid sensor data recorded");

        check(alarm.state() == AlarmState::Inactive,
              "Unconfigured alarm remains inactive");

        check(alarm.configure(70.0f, 65.0f) ==
                  AlarmStatus::Ok,
              "Alarm configured");

        result = monitor.process(
            kStart + milliseconds{100});

        check(result.alarmEvent == AlarmEvent::Activated,
              "Alarm activated after configuration");

        const int callsBefore = sensor.calls();

        result = monitor.process(
            kStart + milliseconds{99});

        check(result.status == MonitorStatus::InvalidTime,
              "Backward time rejected");

        check(!result.sensorStatus.has_value(),
              "Sensor not read on invalid time");

        check(!result.alarmStatus.has_value(),
              "Alarm not evaluated on invalid time");

        check(result.alarmEvent == AlarmEvent::None,
              "No event on invalid time");

        check(result.freshness ==
                  MeasurementFreshness::InvalidTime,
              "Invalid time explicitly reported");

        check(sensor.calls() == callsBefore,
              "Invalid time prevents sensor access");

        check(alarm.state() == AlarmState::Active,
              "Invalid time preserves alarm state");

        check(monitor.freshnessAt(kStart) ==
                  MeasurementFreshness::InvalidTime,
              "Backdated freshness query rejected");

        result = monitor.process(
            kStart + milliseconds{100});

        check(result.status == MonitorStatus::Ok,
              "Same timestamp accepted");

        check(result.alarmEvent == AlarmEvent::None,
              "No repeated activation");
    }

    void testInvalidTimeout()
    {
        FakeTemperatureSensor sensor;
        TemperatureAlarm alarm;

        check(alarm.configure(70.0f, 65.0f) ==
                  AlarmStatus::Ok,
              "Configure timeout test alarm");

        TemperatureMonitor zeroTimeout(
            sensor, alarm, milliseconds::zero());

        auto result = zeroTimeout.process(kStart);

        check(result.status ==
                  MonitorStatus::InvalidConfiguration,
              "Zero timeout rejected");

        check(!result.sensorStatus.has_value(),
              "No sensor read with invalid timeout");

        check(result.freshness ==
                  MeasurementFreshness::NotConfigured,
              "Invalid freshness configuration reported");

        check(sensor.calls() == 0,
              "Sensor not accessed");

        TemperatureMonitor negativeTimeout(
            sensor, alarm, milliseconds{-1});

        result = negativeTimeout.process(kStart);

        check(result.status ==
                  MonitorStatus::InvalidConfiguration,
              "Negative timeout rejected");

        check(!result.sensorStatus.has_value(),
              "Negative timeout prevents reading");
    }


    void testFaultActivationAndRecovery()
    {
        FakeTemperatureSensor sensor;
        TemperatureAlarm alarm;

        check(alarm.configure(70.0f, 65.0f) ==
                  AlarmStatus::Ok,
              "Alarm configured for fault test");

        TemperatureMonitor monitor(sensor, alarm, kTimeout);

        check(monitor.sensorHealth() == SensorHealth::Unknown,
              "Initial sensor health is unknown");

        sensor.setMeasurement(
            0.0f, SensorStatus::CommunicationError);

        auto result = monitor.process(kStart);

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::Activated,
              "First failure activates sensor fault");

        check(result.sensorHealth == SensorHealth::Fault,
              "Sensor health becomes fault");

        check(!result.alarmStatus.has_value(),
              "Alarm not evaluated on communication error");

        result = monitor.process(kStart + milliseconds{1});

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::None,
              "Repeated failure produces no duplicate event");

        sensor.setMeasurement(75.0f, SensorStatus::Ok);

        result = monitor.process(kStart + milliseconds{2});

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::Cleared,
              "First valid measurement clears sensor fault");

        check(result.alarmEvent == AlarmEvent::Activated,
              "Temperature alarm activates independently");

        check(result.sensorHealth == SensorHealth::Healthy,
              "Sensor becomes healthy");

        result = monitor.process(kStart + milliseconds{3});

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::None,
              "No repeated fault cleared event");

        check(result.alarmEvent == AlarmEvent::None,
              "No repeated temperature activation");

        sensor.setMeasurement(
            0.0f, SensorStatus::InvalidData);

        result = monitor.process(kStart + milliseconds{4});

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::Activated,
              "InvalidData activates sensor fault");

        check(alarm.state() == AlarmState::Active,
              "InvalidData preserves temperature alarm");

        sensor.setMeasurement(65.0f, SensorStatus::Ok);

        result = monitor.process(kStart + milliseconds{5});

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::Cleared,
              "Sensor fault cleared after recovery");

        check(result.alarmEvent == AlarmEvent::Cleared,
              "Temperature alarm cleared independently");
    }

    void testNonFiniteFaultAndFreshness()
    {
        FakeTemperatureSensor sensor;
        TemperatureAlarm alarm;

        check(alarm.configure(70.0f, 65.0f) ==
                  AlarmStatus::Ok,
              "Configure nonfinite data test");

        TemperatureMonitor monitor(sensor, alarm, kTimeout);

        sensor.setMeasurement(75.0f, SensorStatus::Ok);

        auto result = monitor.process(kStart);

        check(result.sensorHealth == SensorHealth::Healthy,
              "First valid measurement establishes healthy state");

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::None,
              "Initial healthy state produces no clear event");

        sensor.setMeasurement(
            std::numeric_limits<float>::quiet_NaN(),
            SensorStatus::Ok);

        result = monitor.process(
            kStart + milliseconds{100});

        check(result.status == MonitorStatus::AlarmError,
              "NaN reported as alarm validation error");

        check(result.alarmStatus ==
                  AlarmStatus::InvalidMeasurement,
              "NaN error detail preserved");

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::Activated,
              "NaN activates sensor fault");

        check(alarm.state() == AlarmState::Active,
              "NaN preserves active alarm");

        sensor.setMeasurement(
            std::numeric_limits<float>::infinity(),
            SensorStatus::Ok);

        result = monitor.process(
            kStart + milliseconds{200});

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::None,
              "Infinity does not duplicate fault event");

        check(monitor.freshnessAt(
                  kStart + milliseconds{999}) ==
                  MeasurementFreshness::Fresh,
              "Measurement fresh before timeout");

        check(monitor.freshnessAt(
                  kStart + milliseconds{1000}) ==
                  MeasurementFreshness::Stale,
              "Measurement stale at exact timeout");

        check(monitor.sensorHealth() == SensorHealth::Fault,
              "Freshness query does not modify sensor health");

        sensor.setMeasurement(65.0f, SensorStatus::Ok);

        result = monitor.process(
            kStart + milliseconds{1000});

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::Cleared,
              "Valid reading clears measurement fault");

        check(result.freshness == MeasurementFreshness::Fresh,
              "Valid reading restores freshness");

        check(result.alarmEvent == AlarmEvent::Cleared,
              "Temperature alarm clears after recovery");
    }

    void testFaultOnAlarmErrorAndInvalidTime()
    {
        FakeTemperatureSensor sensor;
        TemperatureAlarm alarm;

        TemperatureMonitor monitor(sensor, alarm, kTimeout);

        sensor.setMeasurement(75.0f, SensorStatus::Ok);

        auto result = monitor.process(
            kStart + milliseconds{100});

        check(result.status == MonitorStatus::AlarmError,
              "Unconfigured alarm reported");

        check(result.alarmStatus == AlarmStatus::NotConfigured,
              "NotConfigured detail preserved");

        check(result.sensorHealth == SensorHealth::Healthy,
              "Valid sensor data is healthy");

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::None,
              "Alarm configuration error is not sensor fault");

        const int callsBefore = sensor.calls();

        result = monitor.process(
            kStart + milliseconds{99});

        check(result.status == MonitorStatus::InvalidTime,
              "Backwards process time rejected");

        check(result.sensorFaultEvent ==
                  SensorFaultEvent::None,
              "Rejected timestamp produces no event");

        check(!result.sensorStatus.has_value(),
              "Sensor not evaluated for invalid time");

        check(sensor.calls() == callsBefore,
              "Rejected timestamp prevents sensor access");

        check(monitor.sensorHealth() == SensorHealth::Healthy,
              "Rejected timestamp preserves health");

        check(monitor.freshnessAt(
                  kStart + milliseconds{99}) ==
                  MeasurementFreshness::InvalidTime,
              "Backdated freshness query rejected");
    }

    // A recovery event must remain available even when alarm evaluation
    // fails because the temperature alarm is not configured.
    void testRecoveryEventWithAlarmError()
    {
        FakeTemperatureSensor sensor;
        TemperatureAlarm alarm;
        TemperatureMonitor monitor(sensor, alarm, kTimeout);

        sensor.setMeasurement(0.0f, SensorStatus::CommunicationError);
        const auto first = monitor.process(kStart);

        check(first.sensorFaultEvent == SensorFaultEvent::Activated,
              "Initial read failure raises sensor fault");

        sensor.setMeasurement(75.0f, SensorStatus::Ok);
        const auto recovered = monitor.process(kStart + milliseconds{1});

        check(recovered.status == MonitorStatus::AlarmError,
              "Unconfigured alarm still reports an alarm error");
        check(recovered.sensorFaultEvent == SensorFaultEvent::Cleared,
              "Sensor recovery event survives alarm error");
        check(recovered.sensorHealth == SensorHealth::Healthy,
              "Healthy sensor is independent of alarm configuration");
        check(recovered.alarmStatus == AlarmStatus::NotConfigured,
              "Detailed alarm error remains available");
    }

    // Regression: an unsigned difference covers the full TimePoint range
    // without overflowing Clock::duration::rep.
    void testExtremeTimePointFreshness()
    {
        FakeTemperatureSensor sensor;
        TemperatureAlarm alarm;
        check(alarm.configure(70.0f, 65.0f) == AlarmStatus::Ok,
              "Extreme timestamp alarm configured");

        TemperatureMonitor monitor(sensor, alarm, kTimeout);
        sensor.setMeasurement(25.0f, SensorStatus::Ok);
        const auto initial = monitor.process(TimePoint::min());
        check(initial.status == MonitorStatus::Ok,
              "Extreme minimum time point is accepted");

        check(monitor.freshnessAt(TimePoint::max()) ==
                  MeasurementFreshness::Stale,
              "Extreme maximum time point is safely stale");

        // A very large timeout can still exceed the entire timestamp range.
        // Do not blindly classify all oversized differences as stale.
        TemperatureAlarm secondAlarm;
        check(secondAlarm.configure(70.0f, 65.0f) == AlarmStatus::Ok,
              "Large-timeout alarm configured");
        TemperatureMonitor hugeTimeout(
            sensor, secondAlarm, milliseconds::max());
        const auto initialHuge = hugeTimeout.process(TimePoint::min());
        check(initialHuge.status == MonitorStatus::Ok,
              "Large timeout can process a valid measurement");
        check(hugeTimeout.freshnessAt(TimePoint::max()) ==
                  MeasurementFreshness::Fresh,
              "Large timeout does not cause false stale result");

        TemperatureAlarm thirdAlarm;
        check(thirdAlarm.configure(70.0f, 65.0f) == AlarmStatus::Ok,
              "Sub-millisecond alarm configured");
        TemperatureMonitor precisionMonitor(sensor, thirdAlarm, kTimeout);
        precisionMonitor.process(kStart);
        check(precisionMonitor.freshnessAt(
                  kStart + std::chrono::microseconds{999999}) ==
                  MeasurementFreshness::Fresh,
              "One microsecond before timeout remains fresh");
        check(precisionMonitor.freshnessAt(kStart + milliseconds{1000}) ==
                  MeasurementFreshness::Stale,
              "Exact timeout boundary remains stale");
    }
} // namespace

int main()
{
    testSensorErrorsAndStaleness();
    testInvalidMeasurements();
    testAlarmConfigurationAndClock();
    testInvalidTimeout();
    testFaultActivationAndRecovery();
    testNonFiniteFaultAndFreshness();
    testFaultOnAlarmErrorAndInvalidTime();
    testRecoveryEventWithAlarmError();
    testExtremeTimePointFreshness();


    if (failures != 0)
    {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All TemperatureMonitor tests passed\n";
    return 0;
}
