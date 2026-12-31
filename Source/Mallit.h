#pragma once
// Mallit.h — seitsemän bassomallia, neljä makroa jokaisessa (ei JUCEa, C++17).
// Ajetaan kaksinkertaisella näytetaajuudella. Makrot 0..1; e = suodinverho 0..1.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "WestCoast.h"

namespace ba
{
enum Malli { mKlassinen = 0, mFm, mTaittaja, mVaihe, mKieli, mVokaali, mReese, mCount };
inline const char* malliNimi (int m)
{
    static const char* n[mCount] = { "Klassinen", "FM", "Taittaja", "Vaihesärö", "Kieli", "Vokaali", "Reese" };
    return n[std::clamp (m, 0, mCount - 1)];
}
// Mitä makro k (0..3) tekee mallissa m: näkyy nupin alla
inline const char* makroNimi (int m, int k)
{
    static const char* n[mCount][4] = {
        { "saha - pulssi", "viritysero", "synkka", "murina" },
        { "FM-määrä", "vaimeneminen", "suhde", "takaisinkytkentä" },
        { "taitto", "verho taittaa", "epäsymmetria", "toinen taitto" },
        { "resonanssi", "pyyhkäisy", "ikkuna", "rasahdus" },
        { "näppäilykohta", "sointi", "löysyys", "räminä" },
        { "vokaali", "suun liike", "kurkun koko", "karjunta" },
        { "saha - pulssi", "huojunta", "oktaavi", "puristus" } };
    return n[std::clamp (m, 0, mCount - 1)][std::clamp (k, 0, 3)];
}
constexpr double kFmSuhteet[7] = { 0.5, 1, 2, 3, 4, 5, 7 };
inline int fmSuhde (double v) { return std::clamp ((int) (v * 7.0), 0, 6); }
inline double huojuntaHz (double v) { return 0.08 * std::pow (100.0, v); }     // 0,08..8 Hz

struct Kohina { uint32_t s = 0x1234567; double operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (double) (int32_t) s * (1.0 / 2147483648.0); } };

// Saha polyBLEP-korjauksella (yhden näytteen viive), tukee synkkaa
struct Saha
{
    double ph = 0, y1 = 0;
    void nollaa (double p = 0) { ph = p; y1 = 2 * p - 1; }
    double tick (double inc, double sync = -1)       // sync = näytteitä isännän pyörähdyksestä
    {
        double ed = 0, ny = 0; auto hyppy = [&] (double h, double d) { ny -= h * 0.5 * (1 - d) * (1 - d); ed += h * 0.5 * d * d; };
        if (sync >= 0)
        {
            double p = ph + inc * (1 - sync); if (p >= 1) { p -= 1; hyppy (-2, std::min (1.0, sync + p / inc)); }
            hyppy (-2 * p, sync); ph = inc * sync;
        }
        else { ph += inc; if (ph >= 1) { ph -= 1; hyppy (-2, ph / inc); } }
        const double out = y1 + ed; y1 = 2 * ph - 1 + ny; return out;
    }
};

struct Formantti      // TPT-kaistanpäästö, huippu 1
{
    double a = 0, b = 0, g = 0, k = 1, h = 1;
    void aseta (double f, double q, double fs) { g = std::tan (3.14159265 * std::min (0.45, f / fs)); k = 1 / q; h = 1 / (1 + g * (g + k)); }
    double tick (double x) { const double v1 = h * (a + g * (x - b)), v2 = b + g * v1; a = 2 * v1 - a; b = 2 * v2 - b; return k * v1; }
};

class Oskillaattori
{
public:
    void prepare (double rate)
    {
        fs = rate; kieli.assign ((size_t) 1 << 15, 0.0f); double p = 0.13; for (auto& s : pino) { s.nollaa (p); p = std::fmod (p + 0.381966, 1.0); }
        kw = 0; ph = mph = 0; fb1 = fb2 = lp = kohinaLp = 0; heraa = 0;
    }
    // Uusi isku: vaihe aina samasta kohdasta, joten jokainen isku on samanlainen. Reese juoksee vapaana.
    void isku (double f, const double* m, const Oskillaattori* edellinen = nullptr)
    {
        if (edellinen != nullptr && edellinen != this) for (int i = 0; i < 7; ++i) pino[i] = edellinen->pino[i];
        std::fill (kieli.begin(), kieli.end(), 0.0f); lp = kohinaLp = ed = taso = dc = ala = 0; laskuri = 0; for (auto& q : fo) q.a = q.b = 0;
        ph = mph = 0; alakierros = false; fb1 = fb2 = 0; arpa = 1; a.nollaa (0.5); b.nollaa (0.5); orja.nollaa (0.5); rng.s = 0x1234567;
        heraa = heraaN = std::max (8, (int) (fs / f)); paikka = 0.03 + 0.47 * m[0];
    }
    double vaihe() const { return ph; }
    double tick (int malli, double f, const double* m, double e)
    {
        const double inc = std::min (0.2, f / fs); ph += inc; bool kierros = false; if (ph >= 1) { ph -= 1; kierros = true; alakierros = ! alakierros; }
        switch (malli)
        {
            case mFm:        return fm (inc, m, e);
            case mTaittaja:  return taittaja (m, e);
            case mVaihe:     return vaihesaro (kierros, m, e);
            case mKieli:     return jousi (f, m);
            case mVokaali:   return vokaali (inc, m, e);
            case mReese:     return reese (f, m);
            default:         return klassinen (inc, kierros, m, e);
        }
    }

private:
    static constexpr double kDc = 3.0;       // kielen tasavirran esto (Hz); sen vaihe-ennakko on laskettu viritykseen
    static double S (double x) { return kfx::sinPh (x); }
    // joka toinen kierros vaimenee: alaoktaavi alkaa murista
    double murina (double r) { ala += (( alakierros ? 1.0 : 0.0) - ala) * std::min (1.0, 6000.0 / fs); return 1 - 0.85 * r * ala; }

    double klassinen (double inc, bool kierros, const double* m, double e)
    {
        const double pw = m[0] < 0.5 ? 0.5 : 0.5 - 0.42 * (m[0] - 0.5) * 2, pm = std::min (1.0, m[0] * 2);
        const double s = 1 + 5 * m[2] * (0.35 + 0.65 * e), dm = kierros ? ph / inc : -1;
        double x;
        if (m[2] > 0.004) { x = orja.tick (std::min (0.4, inc * s), dm); x = x * (1 - 0.35 * pm) + 0.7 * pm * (x > 0 ? 1.0 : -1.0) * std::abs (x); a.tick (inc); }
        else
        {
            x = a.tick (inc) * (1 - pm); if (pm > 0) x += pm * pulssi (inc, pw);
        }
        const double det = 1 + 0.0004 + 0.012 * m[1] * m[1], y = b.tick (inc * det), w = std::min (1.0, m[1] * 4);
        x = (x + 0.8 * w * y) / (1 + 0.35 * w); const double r = m[3];
        return 0.62 * x * murina (r) * (1 + 0.25 * r * rng());
    }
    // pulssi kahden saman vaiheen sahan erotuksena; pw muuttuu portaatta
    double pulssi (double inc, double pw)
    {
        auto blep = [inc] (double t) { if (t < inc) { t /= inc; return t + t - t * t - 1; } if (t > 1 - inc) { t = (t - 1) / inc; return t * t + t + t + 1; } return 0.0; };
        double q = ph - pw; if (q < 0) q += 1; return ((ph < pw ? 1.0 : -1.0) + blep (ph) - blep (q)) - (2 * pw - 1);
    }
    double fm (double inc, const double* m, double e)
    {
        const double r = kFmSuhteet[fmSuhde (m[2])]; mph += inc * r; mph -= std::floor (mph);
        const double i = 1.5 * m[0] * (0.25 + m[0]) * (1 - m[1] + m[1] * 1.6 * e * e);
        const double mod = S (mph + 0.22 * m[3] * (fb1 + fb2) * 0.5 * (0.4 + 1.6 * m[3])); fb2 = fb1; fb1 = mod;
        return 0.8 * S (ph + i * mod);
    }
    double taittaja (const double* m, double e)
    {
        const double t = 0.75 * m[0] * (1 - 0.75 * m[1]) + 0.65 * m[1] * e * (0.3 + m[0]);
        double x = kfx::sinFold (S (ph), t, 1.6 * m[2]); if (m[3] > 0.003) x = x * (1 - 0.6 * m[3]) + 0.75 * m[3] * kfx::sinFold (std::clamp (x + 0.35 * S (ph), -1.3, 1.3), 0.12 + 0.5 * m[3], 0.5 * m[2]);
        return 0.75 * x;
    }
    double vaihesaro (bool kierros, const double* m, double e)
    {
        if (kierros) arpa = 1 + 0.45 * m[3] * rng();
        const double r = 1 + (14 * m[0] * m[0] + 11 * m[1] * e) * arpa;
        const double saha = 1 - ph, kolmio = 1 - std::abs (2 * ph - 1), trap = std::min (1.0, 2 * (1 - ph)), l = m[2] * 2;
        const double w = l < 1 ? saha + l * (trap - saha) : trap + (l - 1) * (kolmio - trap);
        // CZ-tyyli: resonanssi alkaa joka kierroksella nollasta, joten siinä ei ole hyppyä
        return 0.85 * w * S (ph * r) + 0.45 * S (ph) + 0.25 * m[3] * w * S (ph * r * 2.01);
    }
    double jousi (double f, const double* m)
    {
        const size_t M = kieli.size() - 1; double x = 0;
        // löysä kieli: sävel lähtee ylhäältä ja valahtaa kohdalleen heilahduksen pienetessä
        taso += (std::abs (ed) - taso) * std::min (1.0, 25.0 / fs * 4); const double g0 = f * (1 + 0.09 * m[2] * m[2] * std::min (1.0, taso * 2.2));
        const double kirkas = 0.25 + 0.6 * m[1], ap = std::exp (-2 * 3.14159265 * (900 + 9000 * kirkas * kirkas) / fs), P = fs / g0, viive = std::clamp (P - ap / (1 - ap) + P * std::atan (kDc / g0) / (2 * 3.14159265), 4.0, (double) M - 8);
        auto lue = [&] (double v) { const double q = (double) kw - v; const double k = std::floor (q), t = q - k; const auto i = (size_t) ((int64_t) k + (int64_t) (M + 1) * 4); auto z = [&] (size_t j) { return (double) kieli[(i + j) & M]; };
            const double y0 = z (M), y1 = z (0), y2 = z (1), y3 = z (2); return y1 + 0.5 * t * (y2 - y0 + t * (2 * y0 - 5 * y1 + 4 * y2 - y3 + t * (3 * (y1 - y2) + y3 - y0))); };
        if (heraa > 0) { kohinaLp += (rng() - kohinaLp) * std::min (1.0, 2 * 3.14159265 * (500 + 5000 * kirkas) / fs); const double u = 1 - heraa / (double) heraaN; x = (u < paikka ? u / paikka : (1 - u) / (1 - paikka)) - 0.5; x = 0.9 * x + 0.9 * kohinaLp; --heraa; }
        double y = lue (viive); lp = (1 - ap) * y + ap * lp; const double T = 0.25 * std::pow (28.0, m[1]); y = lp * std::pow (10.0, -3.0 / (g0 * T));
        if (m[3] > 0.003) { const double raja = 0.55 * std::pow (0.04, m[3]); if (y > raja) y = raja + (y - raja) * (1 - 0.35 * m[3]); }      // kieli osuu tallaan
        dc += (y - dc) * 2 * 3.14159265 * kDc / fs; y -= dc; kieli[kw & M] = (float) std::clamp (y + x, -2.0, 2.0); ++kw; ed = y + x;
        const double tulos = ed + (m[3] > 0.003 ? 1.4 * m[3] * (ed - std::tanh (6 * ed) * 0.12) * std::abs (ed) : 0.0); return 1.25 * tulos;
    }
    double vokaali (double inc, const double* m, double e)
    {
        // U O A Ä E I  (suomen vokaalien keskiarvoja)
        static const double F[6][3] = { { 320, 640, 2300 }, { 480, 860, 2400 }, { 690, 1120, 2450 }, { 680, 1680, 2500 }, { 460, 2050, 2650 }, { 290, 2350, 3050 } };
        if (--laskuri <= 0)
        {
            laskuri = 16; const double q = std::clamp (m[0] + m[1] * (e - 0.12) * (m[0] > 0.55 ? -1.0 : 1.0), 0.0, 1.0) * 5; const int i = std::min (4, (int) q); const double t = q - i, koko = std::pow (2.0, 0.7 * (0.5 - m[2]));
            for (int k = 0; k < 3; ++k) fo[k].aseta (F[i][k] * std::pow (F[i + 1][k] / F[i][k], t) * koko, k == 0 ? 6.0 : k == 1 ? 9.0 : 11.0, fs);
        }
        const double s = a.tick (inc) * murina (m[3]) * (1 + 0.5 * m[3] * rng());
        const double x = 2.6 * fo[0].tick (s) + 2.8 * fo[1].tick (s) + 1.7 * fo[2].tick (s) + 0.38 * S (ph);
        return 0.8 * (m[3] > 0.003 ? std::tanh (x * (1 + 2 * m[3])) / (1 + 0.5 * m[3]) : x);
    }
    double reese (double f, const double* m)
    {
        static const double o[5] = { -1, -0.37, 0.05, 0.41, 1 }; const double hz = huojuntaHz (m[1]); double x = 0;
        for (int i = 0; i < 5; ++i)
        {
            const double inc = std::clamp ((f + 0.5 * hz * o[i]) / fs, 1e-6, 0.2); auto& s = pino[(size_t) i]; const double y = s.tick (inc);
            x += (i == 2 ? 0.7 : 1.0) * (m[0] > 0.003 ? y * (1 - 0.6 * m[0]) + m[0] * 0.75 * std::tanh (y * 14 + 2.5) : y);
        }
        if (m[2] > 0.003) for (int i = 5; i < 7; ++i) x += 1.5 * m[2] * pino[(size_t) i].tick (std::min (0.2, (2 * f + hz * (i == 5 ? -0.7 : 0.8)) / fs));
        x *= 0.33 / (1 + 0.4 * m[2]); return m[3] > 0.003 ? std::tanh (x * (1 + 7 * m[3])) / (1 + 0.55 * m[3]) : x;
    }

    double fs = 96000, ph = 0, mph = 0, fb1 = 0, fb2 = 0, ala = 0, arpa = 1; bool alakierros = false;
    Saha a, b, orja, pino[7]; Formantti fo[3]; int laskuri = 0; Kohina rng;
    std::vector<float> kieli; size_t kw = 0; int heraa = 0, heraaN = 1; double paikka = 0.2, lp = 0, kohinaLp = 0, ed = 0, taso = 0, dc = 0;
};
} // namespace ba
