// Oikean prosessorin testit ja kuvakaappaukset: PluginTest kansio
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>
using namespace juce; static int fails = 0; static void check (bool ok, const char* w) { std::printf ("%s %s\n", ok ? "  ok  " : "VIRHE ", w); if (! ok) ++fails; }
static double aja (BassoProcessor& p, double s, MidiBuffer m = {}) { AudioBuffer<float> b (2, 256); double e = 0; const int n = jmax (1, (int) (s * 48000 / 256)); for (int i = 0; i < n; ++i) { p.processBlock (b, m); m.clear(); e += b.getRMSLevel (0, 0, 256); } return e / n; }
static MidiBuffer nuotti (int n, bool on) { MidiBuffer m; m.addEvent (on ? MidiMessage::noteOn (1, n, 0.8f) : MidiMessage::noteOff (1, n), 0); return m; }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; const File d = File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "render"); d.createDirectory(); BassoProcessor p; p.setRateAndBufferSizeDetails (48000, 256); p.prepareToPlay (48000, 256);
    check (aja (p, 1, nuotti (33, true)) > 0.05, "soi"); aja (p, 2, nuotti (33, false)); check (aja (p, 0.2) < 1e-5, "hiljenee"); aja (p, 0.2, nuotti (72, true)); check (p.taitettu == 72 && p.soiva == 48, "korkea nuotti taittuu bassoksi"); aja (p, 2, nuotti (72, false));
    p.setCurrentProgram (9); const auto a = p.asetus(); p.annaToinen(); check (p.asetus().v != a.v && p.asetus().malli == a.malli && p.valittu() == -1, "ANNA TOINEN pysyy tyypissä"); const auto b = p.asetus();
    MemoryBlock mb; p.getStateInformation (mb); BassoProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); bool same = q.asetus().malli == b.malli && q.asetus().suodin == b.suodin && q.valittu() == -1; for (size_t i = 0; i < b.v.size(); ++i) same = same && std::abs (q.asetus().v[i] - b.v[i]) < 1e-4; check (same, "projekti palautuu");
    p.palaa(); bool sama = p.valittu() == 9; for (size_t i = 0; i < a.v.size(); ++i) sama = sama && std::abs (p.asetus().v[i] - a.v[i]) < 1e-4; check (sama, "PALAA tuo edellisen"); p.apvts.getParameter ("vaisto")->setValueNotifyingHost (0.6f); p.valitse (3); check (std::abs (p.asetus().v[ba::pVaisto] - 0.6) < 1e-3, "väistö säilyy bassoa vaihtaessa"); p.apvts.getParameter ("vaisto")->setValueNotifyingHost (0);
    auto* e = static_cast<BassoEditor*> (p.createEditor()); auto kuva = [&] (int ohj, int teema, bool soi, const char* n, int nn = 33) { p.setCurrentProgram (ohj); ba::ui::setTheme (teema); e->teema(); if (soi) aja (p, 0.25, nuotti (nn, true)); for (int i = 0; i < 16; ++i) e->pollNow(); auto im = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); File f = d.getChildFile (n); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (im, o); if (soi) aja (p, 2, nuotti (nn, false)); };
    const int alku = ba::ui::theme(); kuva (8, 4, true, "basso.png"); kuva (4, 0, false, "amber.png"); kuva (24, 16, true, "nord.png", 72); kuva (18, 14, true, "lcd.png"); kuva (12, 4, true, "vaihe.png"); ba::ui::setTheme (alku); delete e;
    std::printf (fails ? "%d VIRHETTÄ\n" : "Kaikki ok\n", fails); return fails != 0;
}
