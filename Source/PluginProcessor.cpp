#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

static String aika (double s) { return s < 0.9995 ? String (roundToInt (s * 1000)) + " ms" : String (s, 1) + " s"; }
static String naytto (int p, float v)
{
    switch (p)
    {
        case ba::pCut:   { const double h = ba::cutoffHz (v); return h < 1000 ? String (roundToInt (h)) + " Hz" : String (h / 1000, 1) + " kHz"; }
        case ba::pFdec: case ba::pAdec: return aika (ba::decay (v));
        case ba::pRel:   return aika (ba::release (v));
        case ba::pGlide: return ba::glideS (v) <= 0 ? String ("pois") : aika (ba::glideS (v));
        case ba::pTaso:  return String (v, 1) + " dB";
        default:         return String (roundToInt (v * 100));
    }
}
static AudioProcessorValueTreeState::ParameterLayout asettelu()
{
    AudioProcessorValueTreeState::ParameterLayout l; StringArray m, s; for (int i = 0; i < ba::mCount; ++i) m.add (u8 (ba::malliNimi (i))); for (int i = 0; i < ba::kSuotimet; ++i) s.add (u8 (kh::Suodin::name (ba::suodinTyyppi (i))));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "malli", 1 }, "Bassotyyppi", m, 0)); l.add (std::make_unique<AudioParameterChoice> (ParameterID { "suodin", 1 }, "Suodin", s, 0));
    for (int i = 0; i < ba::pCount; ++i) { const auto& q = ba::maaritykset()[(size_t) i]; l.add (std::make_unique<AudioParameterFloat> (ParameterID { q.id, 1 }, u8 (q.nimi), NormalisableRange<float> ((float) q.lo, (float) q.hi), (float) q.def, AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return naytto (i, v); }))); }
    return l;
}

BassoProcessor::BassoProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "BASSO", asettelu())
{
    for (int i = 0; i < ba::pCount; ++i) arvot[(size_t) i] = apvts.getRawParameterValue (ba::maaritykset()[(size_t) i].id);
    malli = apvts.getRawParameterValue ("malli"); suodin = apvts.getRawParameterValue ("suodin"); setCurrentProgram (0);
}
bool BassoProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == AudioChannelSet::stereo(); }
ba::Asetus BassoProcessor::asetus() const { ba::Asetus a; a.malli = (int) malli->load(); a.suodin = (int) suodin->load(); for (size_t i = 0; i < arvot.size(); ++i) a.v[i] = arvot[i]->load(); return a; }
void BassoProcessor::prepareToPlay (double fs, int) { moottori.set (asetus()); moottori.prepare (fs); }

void BassoProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& midi)
{
    ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (n == 0) return;
    moottori.set (asetus()); double bpm = 120, ppq = 0; bool soi = false;
    if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { bpm = p->getBpm().orFallback (120.0); if (auto q = p->getPpqPosition()) { ppq = *q; soi = p->getIsPlaying(); } }
    nappaimet.processNextMidiBuffer (midi, 0, n, true); auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); int done = 0;
    auto aja = [&] (int asti) { if (asti > done) { moottori.process (L + done, R + done, asti - done, bpm, soi, ppq + done * bpm / 60.0 / getSampleRate()); done = asti; } };
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage(); aja (jlimit (0, n, meta.samplePosition));
        if (m.isNoteOn()) { const int k = m.getNoteNumber(); if (ba::taita (k) != k) { taitettu = k; ++taittoja; }
                              const int64_t t = naytteita + meta.samplePosition; if (viimeNuotti >= 0 && viimeNuotti != k && t - viimeIsku < (int64_t) (0.03 * getSampleRate())) ++sointuja; viimeIsku = t; viimeNuotti = k; moottori.noteOn (k, m.getFloatVelocity()); }
        else if (m.isNoteOff()) { moottori.noteOff (m.getNoteNumber()); if (m.getNoteNumber() == viimeNuotti) viimeNuotti = -1; }
        else if (m.isPitchWheel()) moottori.bend ((m.getPitchWheelValue() - 8192) / 8192.0 * 2.0);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) moottori.kaikkiPois();
    }
    naytteita += n; aja (n); soiva = moottori.soi() ? moottori.nuotti() : -1;
}

void BassoProcessor::set (const String& id, double v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 ((float) v)); }
void BassoProcessor::aseta (const ba::Asetus& a, bool vaisto)
{
    set ("malli", a.malli); set ("suodin", a.suodin);
    for (int i = 0; i < ba::pCount; ++i) if (vaisto || i != ba::pVaisto) set (ba::maaritykset()[(size_t) i].id, a.v[(size_t) i]);      // väistö kuuluu biisiin, ei soundiin
}
void BassoProcessor::talleta() { auto t = apvts.copyState(); t.setProperty ("ohjelma", ohjelma, nullptr); historia.push_back (t); if (historia.size() > 50) historia.erase (historia.begin()); }
bool BassoProcessor::palaa() { if (historia.empty()) return false; auto t = historia.back(); historia.pop_back(); apvts.replaceState (t.createCopy()); ohjelma = t.getProperty ("ohjelma", 0); return true; }
void BassoProcessor::setCurrentProgram (int i) { ohjelma = jlimit (0, getNumPrograms() - 1, i); aseta (ba::preset (ohjelma / ba::kEhdokkaita, ohjelma % ba::kEhdokkaita), false); }
void BassoProcessor::valitse (int i) { talleta(); setCurrentProgram (i); }
void BassoProcessor::annaToinen() { talleta(); const auto a = asetus(); aseta (ba::arvo (a.malli, a.v[ba::pVaisto], (uint32_t) Random::getSystemRandom().nextInt (0x7ffffff) + 1), true); ohjelma = -1; }
void BassoProcessor::vaihdaMalli (int m) { talleta(); set ("malli", m); auto a = asetus(); a.malli = m; set ("taso", ba::tasausDb (a)); ohjelma = -1; }
void BassoProcessor::getStateInformation (MemoryBlock& d) { auto t = apvts.copyState(); t.setProperty ("ohjelma", ohjelma, nullptr); if (auto x = t.createXml()) copyXmlToBinary (*x, d); }
void BassoProcessor::setStateInformation (const void* d, int n)
{
    if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (apvts.state.getType())) { apvts.replaceState (ValueTree::fromXml (*x)); ohjelma = jlimit (-1, getNumPrograms() - 1, (int) apvts.state.getProperty ("ohjelma", 0)); historia.clear(); }
}
AudioProcessorEditor* BassoProcessor::createEditor() { return new BassoEditor (*this); }
#ifndef BA_NO_PLUGIN_ENTRY
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BassoProcessor(); }
#endif
