// Moottorin testit ja demot ilman JUCEa:  MoottoriTest [kansio]   |   MoottoriTest tasot
#include <chrono>
#include <cstdio>
#include <cstring>
#include "Presetit.h"
using namespace ba; using V = std::vector<float>;
static int virheita = 0; static void check (bool ok, const std::string& w) { std::printf ("%s %s\n", ok ? "  ok  " : "VIRHE ", w.c_str()); if (! ok) ++virheita; }
struct Nuotti { double ppq, pit; int n; double v; };
static void soita (const Asetus& a, const std::vector<Nuotti>& nuotit, double iskuja, double bpm, V& L, V& R, double fs = 48000)
{
    Moottori m; m.set (a); m.prepare (fs); const double sp = 60 / bpm * fs; const int n = (int) (iskuja * sp); L.assign ((size_t) n, 0); R = L; struct T { int t; bool on; int n; double v; }; std::vector<T> t;
    for (auto& q : nuotit) { t.push_back ({ (int) (q.ppq * sp), true, q.n, q.v }); t.push_back ({ (int) ((q.ppq + q.pit) * sp), false, q.n, 0 }); } std::stable_sort (t.begin(), t.end(), [] (auto& x, auto& y) { return x.t != y.t ? x.t < y.t : x.on < y.on; });
    int p = 0; auto aja = [&] (int e) { while (p < e) { const int k = std::min (256, e - p); m.process (L.data() + p, R.data() + p, k, bpm, true, p / sp); p += k; } }; for (auto& x : t) { aja (std::min (n, x.t)); if (x.on) m.noteOn (x.n, x.v); else m.noteOff (x.n); } aja (n);
}
static void wav (const std::string& f, const V& L, const V& R) { FILE* o = std::fopen (f.c_str(), "wb"); if (! o) return; const uint32_t n = (uint32_t) L.size() * 4, h[] = { 0x46464952, n + 36, 0x45564157, 0x20746d66, 16, 0x00020001, 48000, 192000, 0x00100004, 0x61746164, n }; std::fwrite (h, 4, 11, o); for (size_t i = 0; i < L.size(); ++i) { const int16_t s[2] = { (int16_t) (L[i] * 32000), (int16_t) (R[i] * 32000) }; std::fwrite (s, 2, 2, o); } std::fclose (o); }
// perustaajuus: kapean kaistan vaiheen etenemä
static double taajuus (const V& x, double f0, size_t a, double fs = 48000)
{
    const size_t W = (size_t) (16 * fs / f0), H = (size_t) (0.25 * fs / f0); auto vaihe = [&] (size_t s) { double c = 0, q = 0; for (size_t i = 0; i < W; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * M_PI * (double) i / (double) W), p = 2 * M_PI * f0 * (double) (s + i) / fs; c += w * x[s + i] * std::cos (p); q += w * x[s + i] * std::sin (p); } return std::atan2 (-q, c); };
    double sum = 0, ed = vaihe (a); const int N = 24; for (int i = 1; i <= N; ++i) { const double v = vaihe (a + H * (size_t) i); sum += std::remainder (v - ed, 2 * M_PI); ed = v; } return f0 + sum / (2 * M_PI) * fs / (double) (H * N);
}
static double huippu (const V& x) { double p = 0; for (float v : x) p = std::max (p, (double) std::abs (v)); return p; }
static double rms (const V& x, size_t a, size_t b) { double e = 0; for (size_t i = a; i < b; ++i) e += x[i] * x[i]; return std::sqrt (e / (double) (b - a)); }

int main (int argc, char** argv)
{
    if (argc > 1 && ! std::strcmp (argv[1], "tasot")) { for (int m = 0; m < mCount; ++m) { std::printf ("        { "); for (int i = 0; i < kEhdokkaita; ++i) std::printf ("%.1f%s", tasausDb (preset (m, i)), i < 3 ? ", " : " },\n"); } return 0; }
    const std::string d = argc > 1 ? argv[1] : "."; V L, R;
    // vire: jokainen malli, matala ja korkea nuotti
    for (int m = 0; m < mCount; ++m) for (int n : { 28, 40, 55 }) for (double k : { 0.15, 0.6 })
    {
        Asetus a; a.malli = m; a.v[pMuoto] = m == mKieli ? .3 : k * .5; a.v[pLuonne] = m == mFm ? .2 : 0; a.v[pLiike] = m == mKieli ? .5 + k / 2 : m == mReese ? 0 : 0; a.v[pSub] = 0; a.v[pCut] = .7; a.v[pSus] = 1; a.v[pVerho] = 0; soita (a, { { 0, 8, n, .8 } }, 8, 120, L, R);
        const double f = 440 * std::pow (2.0, (n - 69) / 12.0), c = 1200 * std::log2 (taajuus (L, f, 20000) / f); if (std::abs (c) > 4) check (false, std::string (malliNimi (m)) + " vire " + std::to_string (n) + ": " + std::to_string (c) + " senttiä");
    }
    check (true, "vire tarkistettu");
    // joka ehdokas: taso, ei leikkaa, hiljenee, isku toistuu samanlaisena
    double lo = 99, hi = -99; for (int m = 0; m < mCount; ++m) for (int i = 0; i < kEhdokkaita; ++i)
    {
        const auto a = preset (m, i); const double e = tasausDb (a) - a.v[pTaso]; lo = std::min (lo, e); hi = std::max (hi, e); soita (a, { { 0, 1, 33, 1 }, { 2, .5, 36, .8 }, { 3, .25, 45, .6 } }, 8, 120, L, R); const std::string nm = ehdokas (m, i).nimi;
        if (huippu (L) > 0.892 || huippu (L) < 0.1) check (false, nm + " huippu " + std::to_string (huippu (L)));
        if (rms (L, L.size() - 9600, L.size()) > 1e-4) check (false, nm + " ei hiljene");
    }
    check (hi - lo < 1.5, "ehdokkaat yhtä kovaa: ero " + std::to_string (hi - lo) + " dB");
    // arvonta: 200 bassoa, kaikki soivat, taso kohdallaan
    { int huonot = 0; for (uint32_t s = 1; s <= 200; ++s) { const auto a = arvo ((int) (s % mCount), 0, s * 7919); soita (a, { { 0, .5, 33, .9 }, { 1, .5, 40, .7 } }, 4, 120, L, R); const double r = rms (L, 0, 12000); if (huippu (L) > .892 || r < .03 || ! std::isfinite (r) || rms (L, L.size() - 4800, L.size()) > 1e-3) { ++huonot; std::printf ("   siemen %u rms %.4f huippu %.3f\n", s, r, huippu (L)); } } check (huonot == 0, "200 arvontaa kunnossa"); }
    // kieltäytyy: korkeat nuotit taittuvat
    check (taita (84) == 48 && taita (60) == 48 && taita (59) == 59 && taita (3) == 27, "korkeat nuotit taittuvat bassoiksi");
    // leveys ei koske monosummaan
    { auto a = preset (mReese, 0); a.v[pLeveys] = 0; V L2, R2; soita (a, { { 0, 2, 33, .8 } }, 2, 120, L, R); a.v[pLeveys] = 1; soita (a, { { 0, 2, 33, .8 } }, 2, 120, L2, R2); double e = 0, s = 0, q = 0; for (size_t i = 0; i < L.size(); ++i) { e = std::max (e, (double) std::abs (L[i] + R[i] - L2[i] - R2[i])); s += std::abs (L2[i] - R2[i]); q += std::abs (L2[i]); } check (e < 0.02 && s / q > 0.1, "leveys katoaa monona, stereona kuuluu"); }
    // ääriasennot satunnaisesti: ei NaN, ei räjähdä
    { std::mt19937 r (3); auto u = [&] { return (double) r() / 4294967296.0; }; bool ok = true; for (int k = 0; k < 150; ++k) { Asetus a; a.malli = k % mCount; a.suodin = k % kSuotimet; for (int i = 0; i < pTaso; ++i) { const auto& m = maaritykset()[(size_t) i]; a.v[(size_t) i] = u() < .4 ? (u() < .5 ? m.lo : m.hi) : m.lo + u() * (m.hi - m.lo); } const double fs = k % 3 == 0 ? 44100 : k % 3 == 1 ? 48000 : 96000; soita (a, { { 0, .5, 16 + k % 40, 1 }, { .4, .5, 30, .5 }, { 1, .1, 59, 1 } }, 3, 140, L, R, fs); for (float x : L) if (! std::isfinite (x) || std::abs (x) > 1) ok = false; } check (ok, "ääriasennot kestävät"); }
    // nappulan kääntö ja uudelleenisku eivät naksahda: suurin yksittäinen hyppy
    { Asetus a; a.malli = mTaittaja; a.v[pMuoto] = 0; a.v[pSub] = 0.5; a.v[pSus] = 1; a.v[pCut] = .4; a.v[pVerho] = 0; a.v[pDrive] = 0; soita (a, { { 0, .37, 33, .8 }, { .37, .4, 33, .8 }, { .77, .5, 38, .8 } }, 2, 120, L, R); double h = 0; for (size_t i = 1; i < L.size(); ++i) h = std::max (h, (double) std::abs (L[i] - L[i - 1])); check (h < 0.03, "uusi isku ei naksahda: " + std::to_string (h)); }
    // sama kaikilla ehdokkailla: soivan päälle isketty nuotti ei saa olla napsuvampi kuin hiljaisuudesta isketty
    {
        double pahin = -99; std::string kuka; auto ylapaa = [] (V x, int a, int n) { for (int k = 0; k < 4; ++k) { double z = 0; for (auto& q : x) { z += (q - z) * 0.325; q = (float) (q - z); } } double h = 0; for (int i = a; i < a + n; ++i) h = std::max (h, (double) std::abs (x[(size_t) i])); return 20 * std::log10 (h + 3e-4); };
        for (int m = 0; m < mCount; ++m) for (int i = 0; i < kEhdokkaita; ++i)
        {
            double t[2]; for (int u = 0; u < 2; ++u) { Moottori e; e.set (preset (m, i)); e.prepare (48000); L.assign (24000, 0); R = L; if (u) e.noteOn (33, .75); e.process (L.data(), R.data(), 14011, 120, true, 0); if (u) e.noteOff (33); e.noteOn (36, .75); e.process (&L[14011], &R[14011], 9000, 120, true, 0); t[u] = ylapaa (L, 14011, 480); }
            if (t[1] - t[0] > pahin) { pahin = t[1] - t[0]; kuka = ehdokas (m, i).nimi; }
        }
        check (pahin < 4, "ehdokkaat eivät napsu uudella iskulla: pahin +" + std::to_string (pahin) + " dB (" + kuka + ")");
        // basson vaihto kesken soivan nuotin
        double h = 0; Asetus a; a.malli = mTaittaja; a.v[pMuoto] = 0; a.v[pSub] = .5; a.v[pSus] = 1; a.v[pCut] = .35; a.v[pVerho] = 0; a.v[pDrive] = 0; a.v[pReso] = 0; Moottori e; e.set (a); e.prepare (48000); L.assign (48000, 0); R = L; e.noteOn (33, .8); e.process (L.data(), R.data(), 20011, 120, true, 0); a.suodin = 2; e.set (a); e.process (&L[20011], &R[20011], 10007, 120, true, 0); a.malli = mFm; e.set (a); e.process (&L[30018], &R[30018], 10000, 120, true, 0);
        for (size_t i = 1; i < 40000; ++i) h = std::max (h, (double) std::abs (L[i] - L[i - 1])); check (h < 0.03, "basson vaihto kesken nuotin ei naksahda: " + std::to_string (h));
    }
    // suorituskyky
    { double pahin = 0; for (int s = 0; s < kSuotimet; ++s) { auto a = preset (mReese, 2); a.suodin = s; const auto t0 = std::chrono::steady_clock::now(); soita (a, { { 0, 20, 33, .8 } }, 20, 120, L, R); pahin = std::max (pahin, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 10); } std::printf ("   suoritin pahimmillaan %.1f %%\n", pahin * 100); check (pahin < 0.15, "kevyt"); }
    // demot: jokainen ehdokas samalla kuviolla + rumpuohjurina väistö pois
    if (argc > 1)
    {
        V kL, kR; for (int m = 0; m < mCount; ++m) { V tL, tR; for (int i = 0; i < kEhdokkaita; ++i)
            {
                std::vector<Nuotti> q; if (m == mReese) q = { { 0, 1.9, 33, .8 }, { 2, 1.4, 36, .8 }, { 3.5, .5, 31, .8 }, { 4, 2.9, 33, .9 }, { 7, .9, 28, .8 } };
                else { static const int n[16] = { 33, 0, 33, 45, 0, 33, 36, 0, 33, 0, 31, 33, 0, 43, 40, 0 }; for (int k = 0; k < 32; ++k) if (n[k % 16]) q.push_back ({ k * .25, n[(k + 1) % 16] ? .18 : .38, n[k % 16] - (k >= 16 && k < 24 ? 4 : 0), k % 16 == 0 || k % 16 == 6 || k % 16 == 13 ? 1. : .7 }); }
                soita (preset (m, i), q, 8.5, 126, L, R); tL.insert (tL.end(), L.begin(), L.end()); tR.insert (tR.end(), R.begin(), R.end());
            } static const char* f[mCount] = { "1_klassinen", "2_fm", "3_taittaja", "4_vaihesaro", "5_kieli", "6_vokaali", "7_reese" }; wav (d + "/" + f[m] + ".wav", tL, tR); }
    }
    std::printf (virheita ? "%d VIRHETTÄ\n" : "Kaikki ok\n", virheita); return virheita != 0;
}
