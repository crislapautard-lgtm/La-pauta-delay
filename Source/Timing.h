#pragma once
#include <algorithm>

// Figuras musicales y Tap tempo (sin JUCE, para probarlo aparte). Compas de 4/4.
namespace timing
{
    constexpr int numNotes = 19;
    inline constexpr const char* noteNames[numNotes] = {
        "1/64T", "1/64", "1/32T", "1/32", "1/32D", "1/16T", "1/16", "1/16D", "1/8T", "1/8",
        "1/8D", "1/4T", "1/4", "1/4D", "1/2T", "1/2", "1/2D", "1 Bar", "2 Bar" };

    // duracion en negras
    inline constexpr double noteBeats[numNotes] = {
        1.0 / 24, 1.0 / 16, 1.0 / 12, 1.0 / 8, 3.0 / 16, 1.0 / 6, 1.0 / 4, 3.0 / 8, 1.0 / 3, 1.0 / 2,
        3.0 / 4, 2.0 / 3, 1.0, 3.0 / 2, 4.0 / 3, 2.0, 3.0, 4.0, 8.0 };

    constexpr double maxSeconds = 12.0;

    // Si la figura no cabe en el buffer, se parte a la mitad (sigue a tempo)
    inline double noteToMs (int note, double bpm)
    {
        note = std::clamp (note, 0, numNotes - 1);
        double ms = noteBeats[note] * 60000.0 / std::clamp (bpm, 20.0, 999.0);
        while (ms > maxSeconds * 1000.0)
            ms *= 0.5;
        return ms;
    }

    class TapTempo
    {
    public:
        // Devuelve el intervalo medio en ms, o 0 si todavia falta otro toque
        double tap (double nowMs)
        {
            const double gap = nowMs - last;
            last = nowMs;

            if (count == 0 || gap > 2500.0 || gap <= 0.0)
            {
                count = 1;
                used = 0;
                return 0.0;
            }

            gaps[(count - 1) % 4] = gap;
            ++count;
            used = std::min (used + 1, 4);

            double sum = 0.0;
            for (int i = 0; i < used; ++i)
                sum += gaps[i];
            return sum / used;
        }

    private:
        double gaps[4] = {}, last = 0.0;
        int count = 0, used = 0;
    };
}
