#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Motor estereo del delay, sin dependencias de JUCE.
class DelayEngine
{
public:
    struct Params
    {
        float timeL = 350.0f, timeR = 350.0f;  // ms
        float feedback = 0.35f;                // 0..0.95
        float mix = 0.3f;                      // 0..1
        float hipass = 20.0f, lopass = 20000.0f;
        float depth = 0.0f;                    // 0..1
        float rate = 1.0f;                     // Hz
        float outputGain = 1.0f;
        int analog = 0;                        // 0 = apagado, 1..4
        bool lofi = false, pingPong = false, invertL = false, invertR = false;
    };

    void prepare (double sampleRate, double maxSeconds)
    {
        sr = sampleRate;
        const auto size = static_cast<size_t> (std::ceil (sr * (maxSeconds + 0.01))) + 4;
        for (auto& c : channels)
            c.buffer.assign (size, 0.0f);
        timeCoeff = onePole (0.08);
        gainCoeff = onePole (0.02);
        reset();
    }

    void reset()
    {
        for (auto& c : channels)
        {
            std::fill (c.buffer.begin(), c.buffer.end(), 0.0f);
            c.hp = {};
            c.lp = {};
            c.held = 0.0f;
        }
        writePos = 0;
        phase = 0.0;
        holdCounter = 0.0;
        snap = true;
    }

    void setParameters (const Params& p)
    {
        params = p;
        const float maxDelay = static_cast<float> (channels[0].buffer.size() - 3) - static_cast<float> (0.006 * sr);
        channels[0].targetDelay = std::clamp (static_cast<float> (p.timeL * 0.001 * sr), 1.0f, maxDelay);
        channels[1].targetDelay = std::clamp (static_cast<float> (p.timeR * 0.001 * sr), 1.0f, maxDelay);
        target.feedback = std::clamp (p.feedback, 0.0f, 0.95f);
        target.mix = std::clamp (p.mix, 0.0f, 1.0f);
        target.depth = std::clamp (p.depth, 0.0f, 1.0f);
        target.gain = p.outputGain;
        target.signL = p.invertL ? -1.0f : 1.0f;
        target.signR = p.invertR ? -1.0f : 1.0f;
        useHp = p.hipass > 20.5f;
        useLp = p.lopass < 19999.0f;
        hpCoeffs.set (std::clamp (static_cast<double> (p.hipass), 20.0, sr * 0.45), sr);
        lpCoeffs.set (std::clamp (static_cast<double> (p.lopass), 20.0, sr * 0.45), sr);

        if (snap)
        {
            current = target;
            for (auto& c : channels)
                c.delay = c.targetDelay;
            snap = false;
        }
    }

    // right puede ser nullptr (mono)
    void process (float* left, float* right, int numSamples)
    {
        const bool stereo = right != nullptr;
        const double phaseStep = 6.283185307179586 * params.rate / sr;
        const double holdStep = 11025.0 / sr;
        static constexpr float drives[5] = { 0.0f, 0.5f, 1.0f, 2.0f, 4.0f };
        const float drive = drives[std::clamp (params.analog, 0, 4)];

        for (int i = 0; i < numSamples; ++i)
        {
            smooth (current.feedback, target.feedback);
            smooth (current.mix, target.mix);
            smooth (current.depth, target.depth);
            smooth (current.gain, target.gain);
            smooth (current.signL, target.signL);
            smooth (current.signR, target.signR);

            // Modulacion: hasta +/- 5 ms alrededor del tiempo elegido
            const float wobble = current.depth * static_cast<float> (0.005 * sr * std::sin (phase));
            phase += phaseStep;
            if (phase > 6.283185307179586) phase -= 6.283185307179586;

            holdCounter += holdStep;
            const bool sample = holdCounter >= 1.0;
            if (sample) holdCounter -= std::floor (holdCounter);

            const int used = stereo ? 2 : 1;
            float echo[2] = {};

            for (int ch = 0; ch < used; ++ch)
            {
                auto& c = channels[ch];
                c.delay += timeCoeff * (c.targetDelay - c.delay);
                float e = read (c, c.delay + wobble);

                if (useHp) e = c.hp.process (hpCoeffs, e, true);
                if (useLp) e = c.lp.process (lpCoeffs, e, false);

                if (params.lofi)
                {
                    // 8 bits y muestreo reducido; trunc para que la cola siempre muera
                    if (sample) c.held = std::trunc (e * 127.0f) / 127.0f;
                    e = c.held;
                }
                echo[ch] = e;
            }

            const float inL = left[i];
            const float inR = stereo ? right[i] : inL;
            float writeL, writeR = 0.0f;

            if (stereo && params.pingPong)
            {
                writeL = 0.5f * (inL + inR) + current.feedback * echo[1];
                writeR = current.feedback * echo[0];
            }
            else
            {
                writeL = inL + current.feedback * echo[0];
                if (stereo) writeR = inR + current.feedback * echo[1];
            }

            channels[0].buffer[writePos] = saturate (writeL, drive);
            channels[1].buffer[writePos] = saturate (writeR, drive);
            if (++writePos == channels[0].buffer.size()) writePos = 0;

            left[i] = current.gain * (inL + current.mix * (current.signL * echo[0] - inL));
            if (stereo)
                right[i] = current.gain * (inR + current.mix * (current.signR * echo[1] - inR));
        }
    }

private:
    // Filtro de 12 dB/oct (variable de estado)
    struct Coeffs
    {
        float a1 = 0, a2 = 0, a3 = 0, k = 1.41421356f;
        void set (double freq, double sampleRate)
        {
            const float g = static_cast<float> (std::tan (3.141592653589793 * freq / sampleRate));
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }
    };

    struct Filter
    {
        float s1 = 0.0f, s2 = 0.0f;
        float process (const Coeffs& c, float x, bool highpass)
        {
            const float v3 = x - s2;
            const float v1 = c.a1 * s1 + c.a2 * v3;
            const float v2 = s2 + c.a2 * s1 + c.a3 * v3;
            s1 = 2.0f * v1 - s1;
            s2 = 2.0f * v2 - s2;
            return highpass ? x - c.k * v1 - v2 : v2;
        }
    };

    struct Channel
    {
        std::vector<float> buffer;
        float delay = 1.0f, targetDelay = 1.0f, held = 0.0f;
        Filter hp, lp;
    };

    struct Smoothed { float feedback = 0, mix = 0, depth = 0, gain = 1, signL = 1, signR = 1; };

    float onePole (double seconds) const { return static_cast<float> (1.0 - std::exp (-1.0 / (seconds * sr))); }
    void smooth (float& value, float goal) const { value += gainCoeff * (goal - value); }

    static float saturate (float x, float drive)
    {
        return drive > 0.0f ? std::tanh (drive * x) / drive : x;
    }

    float read (const Channel& c, float delaySamples) const
    {
        const auto size = c.buffer.size();
        delaySamples = std::clamp (delaySamples, 1.0f, static_cast<float> (size - 3));
        const auto whole = static_cast<size_t> (delaySamples);
        const float frac = delaySamples - static_cast<float> (whole);
        const size_t a = (writePos + size - whole) % size;
        const size_t b = (a + size - 1) % size;
        return c.buffer[a] + frac * (c.buffer[b] - c.buffer[a]);
    }

    Channel channels[2];
    Params params;
    Smoothed current, target;
    Coeffs hpCoeffs, lpCoeffs;
    double sr = 44100.0, phase = 0.0, holdCounter = 0.0;
    size_t writePos = 0;
    float timeCoeff = 1.0f, gainCoeff = 1.0f;
    bool snap = true, useHp = false, useLp = false;
};
