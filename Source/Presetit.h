#pragma once
// Presetit.h — neljä ehdokasta joka bassotyypille ja ANNA TOINEN -arvonta
#include <random>
#include "Moottori.h"

namespace ba
{
struct Ehdokas { const char* nimi; int suodin; std::array<double, pCount> v; };
constexpr int kEhdokkaita = 4;
inline const Ehdokas& ehdokas (int malli, int i)
{
    // suotimet: 0 Moog 1 IR3109 2 SEM 3 MS-20 4 Polivoks 5 Kumiankka 6 MRG 7 Steiner 8 Muovi24 9 Kuikka
    //  muoto liike luon roso | sub napsu | cut reso verho takai | fdec adec sus rel | glide aks | drive savy | lev vaisto | taso
    static const Ehdokas e[mCount][kEhdokkaita] = {
        { { "Pyöreä",          0, { .30, 0,   0,   0,    .45, .05,  .34, .12, .26, .15,  .50, .72, .55, .42,  0, .35,  .12, 0,    0,   0,   0 } },
          { "Rullaava goa",    1, { 0,   0,   0,   0,    .35, .30,  .33, .42, .47, 0,    .34, .40, 0,   .25,  0, .45,  .20, .10,  0,   0,   0 } },
          { "Leveä saha",      8, { .10, .55, 0,   0,    .45, .10,  .52, .15, .25, 0,    .60, .70, .75, .40,  0, .30,  .25, 0,    .45, 0,   0 } },
          { "Synkkapuru",      3, { .25, .15, .45, .20,  .40, .20,  .50, .30, .38, .25,  .46, .60, .50, .35,  0, .50,  .40, .05,  .15, 0,   0 } } },
        { { "Napakka FM",      0, { .55, .85, .20, .05,  .30, .20,  .72, .05, .20, 0,    .40, .55, .25, .32,  0, .40,  .08, 0,    0,   0,   0 } },
          { "Donk",            1, { .60, 1,   .35, 0,    .20, .55,  .75, .05, .25, 0,    .22, .42, 0,   .30,  0, .40,  .10, .05,  0,   0,   0 } },
          { "Kumi",            2, { .45, .70, .05, .15,  .25, .10,  .58, .25, .40, .10,  .48, .62, .35, .42,  .30, .40, .15, -.10, 0,   0,   0 } },
          { "Rautalanka",      4, { .60, .45, .50, .45,  .40, .25,  .60, .20, .30, .15,  .45, .60, .45, .35,  0, .45,  .30, 0,    .20, 0,   0 } } },
        { { "Pehmeä taitto",   0, { .25, .45, 0,   0,    .55, 0,    .62, .05, .20, 0,    .60, .74, .60, .48,  0, .35,  .05, 0,    0,   0,   0 } },
          { "Länsirannikko",   7, { .30, .90, .25, 0,    .48, .15,  .66, .15, .25, .10,  .52, .65, .30, .48,  0, .45,  .12, 0,    .15, 0,   0 } },
          { "Ilkeä pohja",     3, { .55, .40, .35, .40,  .50, .10,  .55, .30, .30, .35,  .50, .70, .65, .38,  0, .40,  .35, 0,    .20, 0,   0 } },
          { "Taittuva puhuri", 6, { .70, .60, .55, .25,  .50, -.35, .48, .35, .45, .20,  .72, .80, .80, .55,  .25, .30, .20, 0,   .30, 0,   0 } } },
        { { "Kasari-Casio",    8, { .30, .35, .10, 0,    .30, .15,  .75, .05, .15, 0,    .42, .58, .35, .32,  0, .40,  .05, 0,    0,   0,   0 } },
          { "Kurkkupyyhky",    0, { .15, .80, .30, 0,    .35, .10,  .68, .10, .20, 0,    .52, .66, .45, .40,  0, .45,  .15, 0,    .10, 0,   0 } },
          { "Laser-electro",   1, { .45, .60, 0,   .15,  .40, .45,  .70, .20, .30, 0,    .30, .50, .15, .28,  0, .50,  .25, .10,  0,   0,   0 } },
          { "Repivä vaihe",    4, { .50, .30, .50, .55,  .50, .15,  .55, .25, .30, .30,  .50, .66, .60, .35,  0, .45,  .40, 0,    .20, 0,   0 } } },
        { { "Kontrabasso",     0, { .55, .40, .10, 0,    .25, 0,    .60, .05, .15, 0,    .60, 1,   1,   .52,  0, .30,  .05, -.10, 0,   0,   0 } },
          { "Sähköbasso",      2, { .25, .65, .05, .05,  .20, .10,  .66, .10, .20, 0,    .55, 1,   1,   .40,  0, .40,  .15, .10,  0,   0,   0 } },
          { "Löysä kuminauha", 1, { .60, .45, .95, .20,  .20, .10,  .62, .20, .25, .10,  .50, 1,   1,   .48,  0, .40,  .15, 0,    0,   0,   0 } },
          { "Räminäkieli",     3, { .15, .75, .30, .80,  .35, .20,  .60, .20, .30, .28,  .55, 1,   1,   .42,  0, .45,  .45, 0,    .15, 0,   0 } } },
        { { "Jöö",             0, { .15, .55, .45, 0,    .40, -.15, .74, .05, .10, 0,    .55, .72, .65, .42,  .25, .35, .10, 0,   0,   0,   0 } },
          { "Au-basso",        1, { .60, .75, .40, .05,  .40, .05,  .78, .05, .10, 0,    .48, .66, .50, .38,  0, .40,  .12, 0,    .10, 0,   0 } },
          { "Kurkkulaulu",     2, { .25, .25, .20, .45,  .45, -.10, .76, .10, .10, .15,  .70, .80, .80, .48,  .30, .35, .25, 0,   .15, 0,   0 } },
          { "Karjuja",         4, { .50, .65, .60, .85,  .50, .15,  .70, .20, .20, .25,  .45, .68, .65, .35,  0, .50,  .50, 0,    .25, 0,   0 } } },
        { { "Klassinen reese", 8, { 0,   .50, 0,   0,    .50, 0,    .44, .10, .10, 0,    .60, .80, .90, .45,  0, .25,  .15, 0,    .35, 0,   0 } },
          { "Hidas syvyys",    6, { .15, .18, 0,   .10,  .55, -.40, .38, .20, .20, .10,  .80, .90, .95, .62,  .30, .20, .15, 0,   .40, 0,   0 } },
          { "Neuro",           3, { .30, .62, .35, .65,  .55, .10,  .50, .40, .30, .30,  .55, .78, .85, .38,  0, .40,  .45, .05,  .35, 0,   0 } },
          { "Hoover-kellari",  4, { .60, .75, .60, .30,  .50, .10,  .55, .20, .25, .10,  .60, .76, .80, .42,  .35, .35, .30, .05, .50, 0,   0 } } } };
    return e[std::clamp (malli, 0, mCount - 1)][std::clamp (i, 0, kEhdokkaita - 1)];
}
// Tasot ovat mitattuja (tests/MoottoriTest tulostaa uudet: ./MoottoriTest tasot)
inline double ehdokasTaso (int malli, int i)
{
    static const double t[mCount][kEhdokkaita] = {
#include "Tasot.inc"
    };
    return t[malli][i];
}
inline Asetus preset (int malli, int i) { const auto& e = ehdokas (malli, i); Asetus a; a.malli = malli; a.suodin = e.suodin; a.v = e.v; a.v[pTaso] = ehdokasTaso (malli, i); return a; }

// ANNA TOINEN: sekoitus kahdesta saman tyypin hyvästä bassosta ja pieni oma lisä. Pysyy siksi järkevänä.
// Väistö ei muutu (se kuuluu biisiin), ja taso mitataan valmiista soundista.
inline Asetus arvo (int malli, double vaisto, uint32_t siemen)
{
    std::mt19937 r (siemen); auto u = [&] { return (double) r() / 4294967296.0; };
    const int x = (int) (u() * kEhdokkaita), y = (x + 1 + (int) (u() * (kEhdokkaita - 1))) % kEhdokkaita; const auto &A = ehdokas (malli, x), &B = ehdokas (malli, y); Asetus a; a.malli = malli; a.suodin = u() < 0.5 ? A.suodin : B.suodin;
    const double t = 0.15 + 0.7 * u();
    for (int i = 0; i < pTaso; ++i)
    {
        const auto& m = maaritykset()[(size_t) i]; const double oma = i <= pRoso ? u() : t;       // makrot saavat kukin oman suhteensa
        double v = A.v[(size_t) i] + oma * (B.v[(size_t) i] - A.v[(size_t) i]); const double lisa = i <= pRoso ? 0.22 : i == pSus || i == pRel || i == pGlide ? 0.04 : 0.10;
        if (v > 0.001 || i <= pLuonne || i == pNapsu || i == pSavy) v += lisa * (u() + u() - 1);
        a.v[(size_t) i] = std::clamp (v, m.lo, m.hi);
    }
    if (a.v[pGlide] < 0.1) a.v[pGlide] = 0;
    a.v[pSub] = std::max (0.2, a.v[pSub]); a.v[pVaisto] = vaisto; a.v[pTaso] = tasausDb (a); return a;
}
} // namespace ba
