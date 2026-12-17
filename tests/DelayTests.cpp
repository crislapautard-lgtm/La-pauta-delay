#include "../Source/DelayLine.h"
#include <cstdio>

static int failures = 0;

static void check (bool ok, const char* name)
{
    std::printf ("%s  %s\n", ok ? "OK   " : "FALLA", name);
    if (! ok) ++failures;
}

static std::vector<float> impulse (double sr, float timeMs, float fb, float mix, int length)
{
    DelayLine d;
    d.prepare (sr, 2.0);
    d.setParameters (timeMs, fb, mix);
    std::vector<float> out;
    for (int i = 0; i < length; ++i)
        out.push_back (d.process (i == 0 ? 1.0f : 0.0f));
    return out;
}

static bool near (float a, float b) { return std::fabs (a - b) < 0.01f; }

int main()
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        const int n = static_cast<int> (std::lround (sr * 0.1));
        auto out = impulse (sr, 100.0f, 0.5f, 1.0f, n * 2 + 10);
        check (near (out[0], 0.0f) && near (out[n], 1.0f), "el primer eco llega a los 100 ms");
        check (near (out[n * 2], 0.5f), "el segundo eco respeta el feedback");
    }

    auto dry = impulse (48000.0, 100.0f, 0.5f, 0.0f, 10000);
    check (near (dry[0], 1.0f) && near (dry[4800], 0.0f), "Dry/Wet en 0 deja la senal intacta");

    auto longest = impulse (48000.0, 2000.0f, 0.0f, 1.0f, 96010);
    check (near (longest[96000], 1.0f), "tiempo maximo de 2000 ms");

    auto extreme = impulse (48000.0, 1.0f, 5.0f, 1.0f, 480000);
    bool stable = true;
    for (float s : extreme) stable = stable && std::isfinite (s) && std::fabs (s) <= 1.01f;
    check (stable && std::fabs (extreme.back()) < 0.001f, "el feedback nunca se descontrola");

    std::printf ("%d fallas\n", failures);
    return failures == 0 ? 0 : 1;
}
