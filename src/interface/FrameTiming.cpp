#include "interface/FrameTiming.h"

namespace vr21 {

void FrameTiming::Reset() noexcept {
    sampleCount = 0;
    sumMilliseconds = 0.0f;
    averageMilliseconds = 0.0f;
    minimumMilliseconds = 0.0f;
    maximumMilliseconds = 0.0f;
}

void FrameTiming::SampleFrame(float milliseconds) noexcept {
    if (milliseconds <= 0.0f) {
        return;
    }
    ++sampleCount;
    sumMilliseconds += milliseconds;
    averageMilliseconds = sumMilliseconds / static_cast<float>(sampleCount);
    if (sampleCount == 1) {
        minimumMilliseconds = milliseconds;
        maximumMilliseconds = milliseconds;
    } else {
        if (milliseconds < minimumMilliseconds) {
            minimumMilliseconds = milliseconds;
        }
        if (milliseconds > maximumMilliseconds) {
            maximumMilliseconds = milliseconds;
        }
    }
}

float FrameTiming::Fps() const noexcept {
    return averageMilliseconds > 0.0f ? 1000.0f / averageMilliseconds : 0.0f;
}

} // namespace vr21
