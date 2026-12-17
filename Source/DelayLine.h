#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Delay de un canal, sin dependencias de JUCE para poder probarlo aparte.
class DelayLine
{
public:
    void prepare (double sampleRate, double maxSeconds)
    {
        sr = sampleRate;
        buffer.assign (static_cast<size_t> (std::ceil (sr * maxSeconds)) + 4, 0.0f);
        // Suavizado: evita clics al mover las perillas
        timeCoeff = static_cast<float> (1.0 - std::exp (-1.0 / (0.08 * sr)));
        gainCoeff = static_cast<float> (1.0 - std::exp (-1.0 / (0.02 * sr)));
        reset();
    }

    void reset()
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writePos = 0;
        snap = true;
    }

    // feedback: 0..0.95   mix: 0 (seco) .. 1 (solo eco)
    void setParameters (float timeMs, float feedback, float mix)
    {
        const float maxDelay = static_cast<float> (buffer.size() - 3);
        targetDelay = std::clamp (static_cast<float> (timeMs * 0.001 * sr), 1.0f, maxDelay);
        targetFeedback = std::clamp (feedback, 0.0f, 0.95f);
        targetMix = std::clamp (mix, 0.0f, 1.0f);

        if (snap)
        {
            delay = targetDelay;
            fb = targetFeedback;
            wet = targetMix;
            snap = false;
        }
    }

    float process (float input)
    {
        delay += timeCoeff * (targetDelay - delay);
        fb += gainCoeff * (targetFeedback - fb);
        wet += gainCoeff * (targetMix - wet);

        const int size = static_cast<int> (buffer.size());
        const int whole = static_cast<int> (delay);
        const float frac = delay - static_cast<float> (whole);

        int a = writePos - whole;
        if (a < 0) a += size;
        int b = a - 1;
        if (b < 0) b += size;

        const float echo = buffer[static_cast<size_t> (a)]
                         + frac * (buffer[static_cast<size_t> (b)] - buffer[static_cast<size_t> (a)]);

        buffer[static_cast<size_t> (writePos)] = input + echo * fb;
        if (++writePos == size) writePos = 0;

        return input + wet * (echo - input);
    }

private:
    std::vector<float> buffer;
    double sr = 44100.0;
    int writePos = 0;
    bool snap = true;
    float delay = 1.0f, targetDelay = 1.0f, timeCoeff = 1.0f, gainCoeff = 1.0f;
    float fb = 0.0f, targetFeedback = 0.0f, wet = 0.0f, targetMix = 0.0f;
};
