#pragma once
// Moottori.h — yksiääninen bassomoottori (ei JUCEa).
// malli (2x) -> suodin -> voimakkuus -> lika -> leveys; suotimen ulostulo palaa suotimeen (TAKAISIN).
// Sub on erillinen puhdas sini, joka ohittaa suotimen, lian ja leveyden.
#include <array>
#include <atomic>
#include <string>
#include <vector>
#include "Mallit.h"
#include "SafetyChain.h"
#include "Suotimet.h"

namespace ba
{
enum P { pMuoto = 0, pLiike, pLuonne, pRoso, pSub, pNapsu, pCut, pReso, pVerho, pTakaisin, pFdec, pAdec, pSus, pRel, pGlide, pAks, pDrive, pSavy, pLeveys, pVaisto, pTaso, pCount };
struct Maaritys { const char* id; const char* nimi; double lo, hi, def; };
inline const std::array<Maaritys, pCount>& maaritykset()
{
    static const std::array<Maaritys, pCount> m { {
        { "muoto", "Muoto", 0, 1, 0 }, { "liike", "Liike", 0, 1, 0 }, { "luonne", "Luonne", 0, 1, 0 }, { "roso", "Rosoisuus", 0, 1, 0 },
        { "sub", "Sub", 0, 1, .3 }, { "napsu", "Napsu", -1, 1, 0 },
        { "cut", "Cutoff", 0, 1, .5 }, { "reso", "Resonanssi", 0, 1, .2 }, { "verho", "Verhon määrä", 0, 1, .3 }, { "takaisin", "Takaisinkytkentä", 0, 1, 0 },
        { "fdec", "Suotimen decay", 0, 1, .5 }, { "adec", "Äänen decay", 0, 1, .6 }, { "sus", "Sustain", 0, 1, .6 }, { "rel", "Release", 0, 1, .4 },
        { "glide", "Glide", 0, 1, 0 }, { "aks", "Aksentti", 0, 1, .4 }, { "drive", "Drive", 0, 1, .15 }, { "savy", "Sävy", -1, 1, 0 },
        { "leveys", "Leveys", 0, 1, 0 }, { "vaisto", "Väistö", 0, 1, 0 }, { "taso", "Taso", -24, 18, 0 } } };
    return m;
}
constexpr int kSuotimet = 10;
inline int suodinTyyppi (int i)
{
    using S = kh::Suodin; static const int t[kSuotimet] = { S::tMoog, S::tIr3109, S::tSem, S::tMs20Ota, S::tPolivoks, S::tKumiankka, S::tMrgLpfA, S::tSteiner, S::tMuovi24, S::tKuikka };
    return t[std::clamp (i, 0, kSuotimet - 1)];
}
inline double decay (double v) { return 0.02 * std::pow (150.0, v); }        // 20 ms .. 3 s
inline double release (double v) { return 0.005 * std::pow (200.0, v); }     // 5 ms .. 1 s
inline double cutoffHz (double v) { return 40.0 * std::pow (300.0, v); }     // 40 Hz .. 12 kHz
inline double glideS (double v) { return v < 0.005 ? 0.0 : 0.012 * std::pow (40.0, v); }

struct Asetus { int malli = 0, suodin = 0; std::array<double, pCount> v {}; Asetus() { for (int i = 0; i < pCount; ++i) v[(size_t) i] = maaritykset()[(size_t) i].def; } };

// Tämä on basso: liian korkea nuotti taittuu oktaaveittain alas, liian matala ylös
constexpr int kAlin = 16, kYlin = 59;
inline int taita (int n) { while (n > kYlin) n -= 12; while (n < kAlin) n += 12; return n; }

// Aaltomuotoikkunan tieto: äänisäie kirjoittaa, käyttöliittymä lukee kaksi viimeistä kokonaista jaksoa
struct Nakyma
{
    static constexpr uint32_t N = 1u << 16; std::vector<std::atomic<float>> osc = std::vector<std::atomic<float>> (N), ulos = std::vector<std::atomic<float>> (N);
    std::atomic<uint32_t> alku { 0 }, pituus { 0 }, kello { 0 }; uint32_t w = 0, merkki = 0;
    void kirjoita (double o, double u, bool jakso)
    {
        if (jakso) { const uint32_t p = w - merkki; if (p > 8 && p < N / 2) { alku = merkki; pituus = p; ++kello; } merkki = w; }
        osc[w & (N - 1)].store ((float) o, std::memory_order_relaxed); ulos[w & (N - 1)].store ((float) u, std::memory_order_relaxed); ++w;
    }
    void lue (bool ulostulo, std::vector<float>& x, size_t n) const
    {
        const uint32_t a = alku, p = pituus; x.assign (n, 0.0f); if (p == 0) return; const auto& q = ulostulo ? ulos : osc;
        for (size_t i = 0; i < n; ++i) { const double t = (double) i * p / (double) n; const auto k = (uint32_t) t; const float f = (float) (t - k), y = q[(a + k) & (N - 1)], z = q[(a + k + 1) & (N - 1)]; x[i] = y + f * (z - y); }
    }
};

class Moottori
{
public:
    Nakyma nakyma;
    void prepare (double rate)
    {
        fs = rate; osk.prepare (2 * fs); suodin.prepare (fs, 77); suodin.setType (suodinTyyppi (a.suodin)); turva.prepare (fs); viive.assign (1 << 14, 0.0f); subViive.fill (0);
        alasD.reset(); likaD.reset(); pino.clear(); pino.reserve (64); env = fenv = 0; vaihe = kPois; tila = Tila(); for (int i = 0; i < pCount; ++i) s[(size_t) i] = a.v[(size_t) i]; alasin = -1; f = tf = 65.4; lask = 0; vapaa = 0;
    }
    void set (const Asetus& q) { a = q; }
    const Asetus& asetus() const { return a; }
    int nuotti() const { return pino.empty() ? -1 : taita (pino.back().n); }
    bool soi() const { return vaihe != kPois; }

    void noteOn (int n, double vel)
    {
        const bool sidottu = ! pino.empty(); poista (n);
        if (pino.size() >= 32) pino.erase (pino.begin());
        pino.push_back ({ n, vel }); tf = hz (n);
        if (a.v[pGlide] < 0.005 || vaihe == kPois) f = tf;
        if (sidottu && vaihe != kPois && vaihe != kLoppu) return;      // sidottu nuotti liukuu ilman uutta iskua
        aks = std::clamp ((vel - 0.55) / 0.4, 0.0, 1.0) * a.v[pAks]; voima = 0.55 + 0.45 * vel;
        if (vaihe == kPois) { for (int i = 0; i < pCount; ++i) s[(size_t) i] = a.v[(size_t) i]; if (! kello) vapaa = 0; }
        osk.isku (tf, s.data()); subPh = 0; jaksoja = 0; napsu = 1; fenv = 1; vaihe = kAlku; env = 0; paikkaa = true;
    }
    void noteOff (int n)
    {
        const bool ylin = ! pino.empty() && pino.back().n == n;
        poista (n); if (pino.empty()) { if (vaihe != kPois) vaihe = kLoppu; } else if (ylin) { tf = hz (pino.back().n); if (a.v[pGlide] < 0.005) f = tf; }
    }
    void kaikkiPois() { pino.clear(); if (vaihe != kPois) vaihe = kLoppu; }
    void bend (double puoli) { taivutus = std::pow (2.0, puoli / 12.0); }

    void process (float* L, float* R, int n, double bpm, bool soitto, double ppq)
    {
        kello = soitto; if (alasin != suodinTyyppi (a.suodin)) { alasin = suodinTyyppi (a.suodin); suodin.setType (alasin); lask = 0; }
        const double isku = std::max (20.0, bpm) / 60.0 / fs;
        for (int i = 0; i < n; ++i)
        {
            const double b = soitto ? ppq + i * isku : (vapaa += isku); double m = 0, l = 0, r = 0;
            if (vaihe != kPois) { const auto y = nayte(); m = y.keski; l = m + y.sivu; r = m - y.sivu; }
            // väistö: painuu alas joka neljäsosalla ja nousee takaisin
            const double p = b - std::floor (b), k = std::min (1.0, p / 0.72), v = 1 - s[pVaisto] * (1 - k * k * (3 - 2 * k)) * std::min (1.0, p / 0.012 + (p > 0.9 ? 1 : 0)); vg += (v - vg) * std::min (1.0, 900.0 / fs);
            const double g = vg * tasoG; L[i] = (float) (l * g); R[i] = (float) (r * g);
        }
        turva.process (L, R, n);
    }

private:
    enum { kPois = 0, kAlku, kLasku, kLoppu };
    struct Nuotti { int n; double v; }; struct Ulos { double keski, sivu; };
    struct Tila { double fb = 0, fbDc = 0, y = 0, dcx = 0, dcy = 0, h1 = 0, h2 = 0, t1 = 0, l1 = 0, l2 = 0, w1 = 0, w2 = 0, px = 0, paikka = 0, ed = 0, edSivu = 0, paikkaS = 0, oe = 0, op = 0, se = 0, sp = 0; };
    void poista (int n) { for (size_t i = 0; i < pino.size(); ++i) if (pino[i].n == n) { pino.erase (pino.begin() + (long) i); break; } }
    static double hz (int n) { return 440.0 * std::pow (2.0, (taita (n) - 69) / 12.0); }
    static double lika (double x, double g, double as) { return std::tanh (g * x + as) - std::tanh (as); }

    void ohjaus()       // joka 8. näyte
    {
        const double c = 1 - std::exp (-8.0 / (0.008 * fs)); for (int i = 0; i < pCount; ++i) s[(size_t) i] += (a.v[(size_t) i] - s[(size_t) i]) * c;
        const double gs = glideS (s[pGlide]); gk = gs <= 0 ? 1.0 : 1 - std::exp (-1.0 / (gs * 0.35 * fs));
        adK = std::exp (-6.9 / (decay (s[pAdec]) * fs)); rK = std::exp (-6.9 / (release (s[pRel]) * fs)); fdK = std::exp (-5.0 / (decay (s[pFdec]) * (1 - 0.45 * aks) * fs));
        const double nk = std::min (0.0, s[pNapsu]); aK = 1.0 / (std::max (0.0012, 0.09 * nk * nk) * fs);
        nK = std::exp (-1.0 / (0.0045 * fs)); tasoG = std::pow (10.0, s[pTaso] / 20.0);
        const double oct = 5.5 * s[pVerho] * fenv + 1.6 * aks * fenv, cut = cutoffHz (s[pCut]) * std::pow (f / 65.4, 0.45) * std::pow (2.0, oct);
        suodin.set (std::clamp (cut, 25.0, std::min (16000.0, 0.42 * fs)), std::min (1.0, s[pReso] + 0.15 * aks * fenv), 0.25, alasin == kh::Suodin::tKuikka ? 0.4 : 0.0, 0.3);
        dg = std::pow (10.0, 1.7 * s[pDrive]) ; dm = 1.0 / std::pow (dg, 0.62); dw = std::min (1.0, s[pDrive] * 8);
        const double g = std::tan (3.14159265 * std::min (0.4, 1.05 * f / fs)); hg = g; hh = 1 / (1 + g * (g + 1.4142)); tk = 1 - std::exp (-2 * 3.14159265 * 650.0 / fs); wk = 1 - std::exp (-2 * 3.14159265 * 170.0 / fs);
        tlo = std::pow (10.0, -9.0 * s[pSavy] / 20); thi = std::pow (10.0, 12.0 * s[pSavy] / 20);
    }
    Ulos nayte()
    {
        if (--lask < 0) { ohjaus(); lask = 7; }
        // verhot
        if (vaihe == kAlku) { env += aK; if (env >= 1) { env = 1; vaihe = kLasku; } } else if (vaihe == kLasku) env = s[pSus] + (env - s[pSus]) * adK; else { env *= rK; if (env < 2e-5) { vaihe = kPois; tila = Tila(); suodin.reset(); return { 0, 0 }; } }
        fenv *= fdK; napsu *= nK; f += (tf - f) * gk;
        const double isk = std::max (0.0, s[pNapsu]), fn = f * taivutus, fo = fn * (1 + 3.0 * isk * isk * napsu);
        const double o1 = osk.tick (a.malli, fo, s.data(), fenv), o2 = osk.tick (a.malli, fo, s.data(), fenv); double x = alasD.down (o1, o2); auto& t = tila;
        t.dcy = x - t.dcx + (1 - 30.0 / fs) * t.dcy; t.dcx = x; x = t.dcy;
        // uusi isku soivan päälle: hypyt häivytetään millisekunneissa ennen suotimen viivettä, subissa ja lopussa
        const double pk = std::exp (-1.0 / (0.0015 * fs)); if (paikkaa) t.op = t.oe - x; x += t.op; t.op *= pk; t.oe = x; const double osc = x;
        x += 0.35 * isk * napsu * rng();
        // takaisinkytkentä: äänen verhon jälkeen, kuten Minimoogin kuulokelähdöstä sisään
        t.fbDc += (t.fb - t.fbDc) * 0.002; const double fb = s[pTakaisin]; x = x * (1 - 0.25 * fb) + 1.5 * fb * std::tanh (1.8 * (t.fb - t.fbDc));
        double y = suodin.process ((float) x); if (! std::isfinite (y)) { suodin.reset(); y = 0; } const double vol = env * env * (3 - 2 * env) * voima * (1 + 0.35 * aks); y *= vol; t.fb = y;
        // lika 2x
        if (dw > 0.001) { const double mid = 0.5 * (y + t.px), d = likaD.down (lika (mid, dg, 0.25 * dw), lika (y, dg, 0.25 * dw)); t.px = y; y += dw * (d * dm - y); } else { likaD.down (0, 0); t.px = y; }
        t.t1 += (y - t.t1) * tk; y = t.t1 * tlo + (y - t.t1) * thi;
        // pää väistyy subin tieltä perustaajuudella
        const double v1 = hh * (t.h1 + hg * (y - t.h2)), v2 = t.h2 + hg * v1; t.h1 = 2 * v1 - t.h1; t.h2 = 2 * v2 - t.h2; const double sw = std::min (1.0, s[pSub] * 1.6), hp = y - 1.4142 * v1 - v2; y += sw * (hp - y);
        subPh += fn / fs; bool jakso = false; if (subPh >= 1) { subPh -= 1; if ((++jaksoja & 1) == 0) jakso = true; }
        double su = 0.75 * s[pSub] * kfx::sinPh (subPh) * vol; if (paikkaa) t.sp = t.se - su; su += t.sp; t.sp *= pk; t.se = su; subViive[(size_t) (sv & 255)] = (float) su; const double sub = subViive[(size_t) ((sv - std::min (200, suodin.latency())) & 255)]; ++sv;
        double m = y + sub;
        // leveys: vain yläpää, vastakkaiset puolet, joten monona se katoaa kokonaan
        t.w1 += (y - t.w1) * wk; t.w2 += (y - t.w1 - t.w2) * wk; viive[(size_t) (dw2 & 16383)] = (float) (y - t.w1 - t.w2); lfo += 0.31 / fs; lfo -= std::floor (lfo);
        const double dt = (0.0065 + 0.0022 * kfx::sinPh (lfo)) * fs; const int di = (int) dt; const double df = dt - di, q0 = viive[(size_t) ((dw2 - di) & 16383)], q1 = viive[(size_t) ((dw2 - di - 1) & 16383)]; ++dw2; double sivu = 0.9 * s[pLeveys] * (q0 + df * (q1 - q0));
        if (paikkaa) { t.paikka = t.ed - m; t.paikkaS = t.edSivu - sivu; paikkaa = false; } m += t.paikka; sivu += t.paikkaS; t.paikka *= pk; t.paikkaS *= pk; t.ed = m; t.edSivu = sivu;
        nakyma.kirjoita (osc, m, jakso); return { m, sivu };
    }

    double fs = 48000; Asetus a; std::array<double, pCount> s {}; Oskillaattori osk; kh::Suodin suodin; kh::SafetyChain turva; kfx::Decim2 alasD, likaD; Tila tila; Kohina rng;
    std::vector<Nuotti> pino; int vaihe = kPois, lask = 0, alasin = -1; bool kello = false, paikkaa = false; unsigned jaksoja = 0; int sv = 0, dw2 = 0;
    double f = 65.4, tf = 65.4, env = 0, fenv = 0, napsu = 0, voima = 1, aks = 0, taivutus = 1, subPh = 0, lfo = 0, vapaa = 0, vg = 1, tasoG = 1;
    double gk = 1, adK = 0, rK = 0, fdK = 0, aK = 1, nK = 0, dg = 1, dm = 1, dw = 0, hg = 0, hh = 1, tk = 0, wk = 0, tlo = 1, thi = 1;
    std::vector<float> viive; std::array<float, 256> subViive {};
};

// Taso, jolla soundi kuuluu yhtä kovaa kuin muut (dB). Kevyt ylipäästö jäljittelee korvaa: pelkkä sub ei saa voittaa.
inline double tasausDb (Asetus q)
{
    const double fs = 48000; Moottori m; q.v[pTaso] = -12; q.v[pVaisto] = 0; m.set (q); m.prepare (fs); std::vector<float> L (256), R (256); double lp = 0, e = 0, pk = 1e-6; int n = 0;
    for (int isku = 0; isku < 4; ++isku) { const int nuotti = 33 + (isku == 2 ? 3 : 0); m.noteOn (nuotti, 0.8); for (int b = 0; b < 47; ++b) { if (b == 38) m.noteOff (nuotti); m.process (L.data(), R.data(), 256, 120, false, 0); for (float x : L) { lp += (x - lp) * 0.0157; const double h = x - 0.8 * lp; e += h * h; pk = std::max (pk, (double) std::abs (x)); ++n; } } }
    return std::clamp (-12 + std::min (-21.0 - 10 * std::log10 (e / n + 1e-12), -3.0 - 20 * std::log10 (pk)), -24.0, 18.0);
}
} // namespace ba
