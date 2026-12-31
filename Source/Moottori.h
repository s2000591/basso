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

// Yksi nuotti alusta loppuun. Moottorilla on näitä muutama vain siksi, että vanha nuotti saa häipyä uuden alla.
class Aani
{
public:
    enum Vaihe { kPois = 0, kAlku, kLasku, kLoppu };
    Asetus a; double f = 65.4, tf = 65.4, taivutus = 1; Vaihe vaihe = kPois; Nakyma* nakyma = nullptr;
    struct Ulos { double y, sub; };

    void prepare (double rate) { fs = rate; osk.prepare (2 * fs); suodin.prepare (fs, 77); suodin.setType (0); vaihe = kPois; }
    bool vapaa() const { return vaihe == kPois; }
    double voimakkuus() const { return vaihe == kPois ? 0 : env * haivytys; }
    // sama = jatka edellisen verhoa (bassotyyppi vaihtui kesken nuotin)
    void aloita (const Asetus& q, double hz, double alku, double vel, const Aani* ed, bool sama)
    {
        a = q; s = a.v; tf = hz; f = alku; tila = Tila(); subViive.fill (0); alasD.reset(); likaD.reset(); tyyppi = suodinTyyppi (a.suodin); suodin.setType (tyyppi); suodin.reset(); if (ed) taivutus = ed->taivutus;
        aks = std::clamp ((vel - 0.55) / 0.4, 0.0, 1.0) * a.v[pAks]; voima = 0.55 + 0.45 * vel; osk.isku (hz, s.data(), ed ? &ed->osk : nullptr); rng.s = 0x1234567;
        env = 0; fenv = 1; napsu = 1; subPh = 0; jaksoja = 0; lask = 0; haivytys = 1; havi = 0; nousu = 1; nousuK = 0; vaihe = kAlku;
        if (sama && ed) { env = ed->env; fenv = ed->fenv; napsu = 0; voima = ed->voima; aks = ed->aks; vaihe = ed->vaihe; f = ed->f; nousu = 0; nousuK = 1.0 / (0.008 * fs); }
    }
    void havita() { if (havi == 0) havi = 1.0 / (0.008 * fs); nakyma = nullptr; }
    void irti() { if (vaihe != kPois) vaihe = kLoppu; }

    Ulos nayte()
    {
        if (--lask < 0) { ohjaus(); lask = 7; }
        if (vaihe == kAlku) { env += aK; if (env >= 1) { env = 1; vaihe = kLasku; } } else if (vaihe == kLasku) env = s[pSus] + (env - s[pSus]) * adK; else { env *= rK; if (env < 2e-5) { vaihe = kPois; return { 0, 0 }; } }
        haivytys -= havi; if (haivytys <= 0) { vaihe = kPois; return { 0, 0 }; } nousu = std::min (1.0, nousu + nousuK);
        fenv *= fdK; napsu *= nK; f += (tf - f) * gk;
        const double isk = std::max (0.0, s[pNapsu]), fn = f * taivutus, fo = fn * (1 + 3.0 * isk * isk * napsu);
        const double o1 = osk.tick (a.malli, fo, s.data(), fenv), o2 = osk.tick (a.malli, fo, s.data(), fenv); double x = alasD.down (o1, o2); auto& t = tila;
        t.dcy = x - t.dcx + (1 - 30.0 / fs) * t.dcy; t.dcx = x; x = t.dcy; const double osc = x;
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
        subViive[(size_t) (sv & 255)] = (float) (0.75 * s[pSub] * kfx::sinPh (subPh) * vol); double sub = subViive[(size_t) ((sv - std::min (200, suodin.latency())) & 255)]; ++sv;
        // pehmeä häivytys kosinilla, ei kulmia
        const double h = haivytys * haivytys * (3 - 2 * haivytys) * nousu * nousu * (3 - 2 * nousu); y *= h; sub *= h;
        if (nakyma) nakyma->kirjoita (osc, y + sub, jakso); return { y, sub };
    }

private:
    struct Tila { double fb = 0, fbDc = 0, dcx = 0, dcy = 0, h1 = 0, h2 = 0, t1 = 0, px = 0; };
    static double lika (double x, double g, double as) { return std::tanh (g * x + as) - std::tanh (as); }
    void ohjaus()       // joka 8. näyte
    {
        const double c = 1 - std::exp (-8.0 / (0.008 * fs)); for (int i = 0; i < pCount; ++i) s[(size_t) i] += (a.v[(size_t) i] - s[(size_t) i]) * c;
        const double gs = glideS (s[pGlide]); gk = gs <= 0 ? 1.0 : 1 - std::exp (-1.0 / (gs * 0.35 * fs));
        adK = std::exp (-6.9 / (decay (s[pAdec]) * fs)); rK = std::exp (-6.9 / (release (s[pRel]) * fs)); fdK = std::exp (-5.0 / (decay (s[pFdec]) * (1 - 0.45 * aks) * fs));
        // aluke: vasemmalla jopa 90 ms, keskellä 3 ms, oikealla 1 ms
        const double nk = s[pNapsu]; aK = 1.0 / ((nk < 0 ? 0.003 + 0.087 * nk * nk : 0.003 - 0.002 * std::min (1.0, nk * 3)) * fs);
        nK = std::exp (-1.0 / (0.0045 * fs));
        const double oct = 5.5 * s[pVerho] * fenv + 1.6 * aks * fenv, cut = cutoffHz (s[pCut]) * std::pow (f / 65.4, 0.45) * std::pow (2.0, oct);
        suodin.set (std::clamp (cut, 25.0, std::min (16000.0, 0.42 * fs)), std::min (1.0, s[pReso] + 0.15 * aks * fenv), 0.25, tyyppi == kh::Suodin::tKuikka ? 0.4 : 0.0, 0.3);
        dg = std::pow (10.0, 1.7 * s[pDrive]); dm = 1.0 / std::pow (dg, 0.62); dw = std::min (1.0, s[pDrive] * 8);
        const double g = std::tan (3.14159265 * std::min (0.4, 1.05 * f / fs)); hg = g; hh = 1 / (1 + g * (g + 1.4142)); tk = 1 - std::exp (-2 * 3.14159265 * 650.0 / fs);
        tlo = std::pow (10.0, -9.0 * s[pSavy] / 20); thi = std::pow (10.0, 12.0 * s[pSavy] / 20);
    }
    double fs = 48000; std::array<double, pCount> s {}; Oskillaattori osk; kh::Suodin suodin; kfx::Decim2 alasD, likaD; Tila tila; Kohina rng; std::array<float, 256> subViive {};
    int lask = 0, tyyppi = 0, sv = 0; unsigned jaksoja = 0; double env = 0, fenv = 0, napsu = 0, voima = 1, aks = 0, subPh = 0, haivytys = 1, havi = 0, nousu = 1, nousuK = 0;
    double gk = 1, adK = 0, rK = 0, fdK = 0, aK = 1, nK = 0, dg = 1, dm = 1, dw = 0, hg = 0, hh = 1, tk = 0, tlo = 1, thi = 1;
};

class Moottori
{
public:
    Nakyma nakyma;
    void prepare (double rate)
    {
        fs = rate; for (auto& q : aanet) q.prepare (fs); turva.prepare (fs); viive.assign (1 << 14, 0.0f); pino.clear(); pino.reserve (64); nyt = 0; w1 = w2 = lfo = vapaa = 0; vg = 1; lev = a.v[pLeveys]; vai = a.v[pVaisto]; tasoG = std::pow (10.0, a.v[pTaso] / 20);
    }
    void set (const Asetus& q) { a = q; }
    int nuotti() const { return pino.empty() ? -1 : taita (pino.back().n); }
    bool soi() const { return ! aanet[(size_t) nyt].vapaa(); }

    void noteOn (int n, double vel)
    {
        const bool sidottu = ! pino.empty(); poista (n);
        if (pino.size() >= 32) pino.erase (pino.begin());
        pino.push_back ({ n, vel }); auto& v = aanet[(size_t) nyt]; const double t = hz (n);
        if (sidottu && ! v.vapaa() && v.vaihe != Aani::kLoppu) { v.tf = t; if (a.v[pGlide] < 0.005) v.f = t; return; }      // sidottu nuotti liukuu ilman uutta iskua
        if (! kello && ! soi()) vapaa = 0;
        uusi (t, a.v[pGlide] < 0.005 || v.vapaa() ? t : v.f, vel, false);
    }
    void noteOff (int n)
    {
        const bool ylin = ! pino.empty() && pino.back().n == n; auto& v = aanet[(size_t) nyt];
        poista (n); if (pino.empty()) v.irti(); else if (ylin) { v.tf = hz (pino.back().n); if (a.v[pGlide] < 0.005) v.f = v.tf; }
    }
    void kaikkiPois() { pino.clear(); aanet[(size_t) nyt].irti(); }
    void bend (double puoli) { taivutus = std::pow (2.0, puoli / 12.0); for (auto& q : aanet) q.taivutus = taivutus; }

    void process (float* L, float* R, int n, double bpm, bool soitto, double ppq)
    {
        kello = soitto; { auto& v = aanet[(size_t) nyt]; if (! v.vapaa() && (v.a.malli != a.malli || v.a.suodin != a.suodin)) uusi (v.tf, v.f, 0.8, true); aanet[(size_t) nyt].a = a; }
        const double isku = std::max (20.0, bpm) / 60.0 / fs, c = 1 - std::exp (-1.0 / (0.008 * fs)), wk = 1 - std::exp (-2 * 3.14159265 * 170.0 / fs), tg = std::pow (10.0, a.v[pTaso] / 20.0);
        for (int i = 0; i < n; ++i)
        {
            const double b = soitto ? ppq + i * isku : (vapaa += isku); double y = 0, sub = 0; for (auto& q : aanet) if (! q.vapaa()) { const auto u = q.nayte(); y += u.y; sub += u.sub; }
            lev += (a.v[pLeveys] - lev) * c; vai += (a.v[pVaisto] - vai) * c; tasoG += (tg - tasoG) * c;
            // leveys: vain yläpää, vastakkaiset puolet, joten monona se katoaa kokonaan
            w1 += (y - w1) * wk; w2 += (y - w1 - w2) * wk; viive[(size_t) (dw & 16383)] = (float) (y - w1 - w2); lfo += 0.31 / fs; lfo -= std::floor (lfo);
            const double dt = (0.0065 + 0.0022 * kfx::sinPh (lfo)) * fs; const int di = (int) dt; const double df = dt - di, q0 = viive[(size_t) ((dw - di) & 16383)], q1 = viive[(size_t) ((dw - di - 1) & 16383)]; ++dw; const double m = y + sub, sivu = 0.9 * lev * (q0 + df * (q1 - q0));
            // väistö: painuu alas joka neljäsosalla ja nousee takaisin
            const double p = b - std::floor (b), k = std::min (1.0, p / 0.72), v = 1 - vai * (1 - k * k * (3 - 2 * k)) * std::min (1.0, p / 0.012 + (p > 0.9 ? 1 : 0)); vg += (v - vg) * std::min (1.0, 900.0 / fs);
            const double g = vg * tasoG; L[i] = (float) ((m + sivu) * g); R[i] = (float) ((m - sivu) * g);
        }
        turva.process (L, R, n);
    }

private:
    struct Nuotti { int n; double v; };
    static double hz (int n) { return 440.0 * std::pow (2.0, (taita (n) - 69) / 12.0); }
    void poista (int n) { for (size_t i = 0; i < pino.size(); ++i) if (pino[i].n == n) { pino.erase (pino.begin() + (long) i); break; } }
    void uusi (double t, double alku, double vel, bool sama)
    {
        const int ed = nyt; int k = -1; for (int i = 0; i < kAania; ++i) if (i != ed && (k < 0 || aanet[(size_t) i].voimakkuus() < aanet[(size_t) k].voimakkuus())) k = i;
        auto &v = aanet[(size_t) k], &e = aanet[(size_t) ed]; v.aloita (a, t, alku, vel, &e, sama); v.taivutus = taivutus; v.nakyma = &nakyma; nyt = k; e.havita();
    }
    static constexpr int kAania = 4; std::array<Aani, kAania> aanet; int nyt = 0, dw = 0; double fs = 48000; Asetus a; kh::SafetyChain turva; std::vector<Nuotti> pino; std::vector<float> viive; bool kello = false;
    double w1 = 0, w2 = 0, lfo = 0, vapaa = 0, vg = 1, lev = 0, vai = 0, tasoG = 1, taivutus = 1;
};

// Taso, jolla soundi kuuluu yhtä kovaa kuin muut (dB). Kevyt ylipäästö jäljittelee korvaa: pelkkä sub ei saa voittaa.
inline double tasausDb (Asetus q)
{
    const double fs = 48000; Moottori m; q.v[pTaso] = -12; q.v[pVaisto] = 0; m.set (q); m.prepare (fs); std::vector<float> L (256), R (256); double lp = 0, e = 0, pk = 1e-6; int n = 0;
    for (int isku = 0; isku < 4; ++isku) { const int nuotti = 33 + (isku == 2 ? 3 : 0); m.noteOn (nuotti, 0.8); for (int b = 0; b < 47; ++b) { if (b == 38) m.noteOff (nuotti); m.process (L.data(), R.data(), 256, 120, false, 0); for (float x : L) { lp += (x - lp) * 0.0157; const double h = x - 0.8 * lp; e += h * h; pk = std::max (pk, (double) std::abs (x)); ++n; } } }
    return std::clamp (-12 + std::min (-21.0 - 10 * std::log10 (e / n + 1e-12), -3.0 - 20 * std::log10 (pk)), -24.0, 18.0);
}
} // namespace ba
