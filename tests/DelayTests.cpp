#include "../Source/DelayEngine.h"
#include "../Source/Timing.h"
#include <cstdio>

static int failures = 0;

static void check (bool ok, const char* name)
{
    std::printf ("%s  %s\n", ok ? "OK   " : "FALLA", name);
    if (! ok) ++failures;
}

static bool near (double a, double b, double tol = 0.01) { return std::fabs (a - b) < tol; }

struct Out { std::vector<float> l, r; };

static DelayEngine::Params base()
{
    DelayEngine::Params p;
    p.timeL = p.timeR = 100.0f;
    p.feedback = 0.5f;
    p.mix = 1.0f;
    return p;
}

// Impulso solo en los canales indicados
static Out run (const DelayEngine::Params& p, int length, float inL = 1.0f, float inR = 1.0f, double sr = 48000.0)
{
    DelayEngine d;
    d.prepare (sr, timing::maxSeconds);
    d.setParameters (p);
    Out o { std::vector<float> (length, 0.0f), std::vector<float> (length, 0.0f) };
    o.l[0] = inL;
    o.r[0] = inR;
    d.process (o.l.data(), o.r.data(), length);
    return o;
}

static double energy (const std::vector<float>& v, int from = 0)
{
    double e = 0;
    for (size_t i = from; i < v.size(); ++i) e += static_cast<double> (v[i]) * v[i];
    return e;
}

static bool finiteAndBounded (const std::vector<float>& v)
{
    for (float s : v)
        if (! std::isfinite (s) || std::fabs (s) > 2.0f) return false;
    return true;
}

int main()
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        const int n = static_cast<int> (std::lround (sr * 0.1));
        auto o = run (base(), n * 2 + 10, 1.0f, 1.0f, sr);
        check (near (o.l[n], 1.0) && near (o.l[n * 2], 0.5), "eco a 100 ms y feedback correcto");
    }
    {
        auto p = base(); p.mix = 0.0f;
        auto o = run (p, 10000);
        check (near (o.l[0], 1.0) && near (o.l[4800], 0.0), "Dry/Wet en 0 deja la senal intacta");
    }
    {
        auto p = base(); p.timeR = 200.0f;
        auto o = run (p, 10000);
        check (near (o.l[4800], 1.0) && near (o.r[9600], 1.0) && near (o.r[4800], 0.0), "Dual: tiempos distintos L y R");
    }
    {
        auto p = base(); p.pingPong = true;
        auto o = run (p, 15000, 1.0f, 0.0f);
        check (near (o.l[4800], 0.5) && near (o.r[4800], 0.0) && near (o.r[9600], 0.25) && near (o.l[9600], 0.0),
               "Ping Pong alterna izquierda y derecha");
    }
    {
        auto p = base(); p.invertL = true;
        auto o = run (p, 5000);
        check (near (o.l[4800], -1.0) && near (o.r[4800], 1.0), "inversion de fase");
    }
    {
        auto p = base(); p.outputGain = 0.5f;
        auto o = run (p, 5000);
        check (near (o.l[4800], 0.5), "ganancia de salida");
    }
    {
        const auto flat = energy (run (base(), 30000).l);
        auto p = base(); p.lopass = 500.0f;
        const auto lo = energy (run (p, 30000).l);
        p = base(); p.hipass = 5000.0f;
        const auto hi = energy (run (p, 30000).l);
        check (lo < flat * 0.2 && hi < flat * 0.9 && lo > 0.0 && hi > 0.0, "filtros HiPass y LoPass");
    }
    {
        auto p = base(); p.depth = 1.0f; p.rate = 3.0f;
        auto o = run (p, 30000);
        check (finiteAndBounded (o.l) && energy (o.l, 4500) > 0.1 && ! near (o.l[4800], 1.0), "modulacion mueve el eco");
    }
    for (int mode = 1; mode <= 4; ++mode)
    {
        auto p = base(); p.analog = mode;
        auto o = run (p, 10000);
        check (o.l[4800] < 0.95f && o.l[4800] > 0.2f, "color analogico satura sin subir nivel");
    }
    {
        auto p = base(); p.lofi = true;
        auto o = run (p, 480000);
        check (finiteAndBounded (o.l) && energy (o.l, 400000) == 0.0, "LoFi: la cola muere");
    }
    {
        DelayEngine::Params p;
        p.timeL = 1.0f; p.timeR = 2.0f; p.feedback = 9.0f; p.mix = 1.0f; p.depth = 1.0f;
        p.rate = 20.0f; p.pingPong = true; p.hipass = 200.0f; p.lopass = 8000.0f; p.analog = 4; p.lofi = true;
        auto o = run (p, 480000);
        check (finiteAndBounded (o.l) && finiteAndBounded (o.r) && energy (o.l, 400000) < 0.01, "todo al maximo sigue estable");
    }
    {
        DelayEngine d;
        d.prepare (48000.0, timing::maxSeconds);
        d.setParameters (base());
        std::vector<float> mono (5000, 0.0f);
        mono[0] = 1.0f;
        d.process (mono.data(), nullptr, 5000);
        check (near (mono[4800], 1.0), "funciona en mono");
    }

    check (near (timing::noteToMs (12, 120.0), 500.0), "1/4 a 120 BPM = 500 ms");
    check (near (timing::noteToMs (10, 120.0), 375.0), "1/8D a 120 BPM = 375 ms");
    check (near (timing::noteToMs (18, 120.0), 4000.0), "2 compases a 120 BPM = 4 s");
    check (near (timing::noteToMs (18, 20.0), 12000.0), "figura demasiado larga se parte a la mitad");

    timing::TapTempo tap;
    check (tap.tap (1000.0) == 0.0, "Tap: un toque no cambia nada");
    check (near (tap.tap (1500.0), 500.0) && near (tap.tap (2000.0), 500.0), "Tap: promedia los toques");
    check (tap.tap (9000.0) == 0.0 && near (tap.tap (9400.0), 400.0), "Tap: se reinicia tras una pausa");

    std::printf ("%d fallas\n", failures);
    return failures == 0 ? 0 : 1;
}
