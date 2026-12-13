#pragma once

namespace vr21 {

class FrameTiming {
public:
    void Reset() noexcept;
    void SampleFrame(float milliseconds) noexcept;

    float AverageMilliseconds() const noexcept { return averageMilliseconds; }
    float Fps() const noexcept;
    float MinimumMilliseconds() const noexcept { return minimumMilliseconds; }
    float MaximumMilliseconds() const noexcept { return maximumMilliseconds; }
    unsigned long SampleCount() const noexcept { return sampleCount; }

private:
    unsigned long sampleCount = 0;
    float sumMilliseconds = 0.0f;
    float averageMilliseconds = 0.0f;
    float minimumMilliseconds = 0.0f;
    float maximumMilliseconds = 0.0f;
};

} // namespace vr21
