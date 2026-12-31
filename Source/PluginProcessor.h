#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Presetit.h"

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

class BassoProcessor : public juce::AudioProcessor
{
public:
    BassoProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Basso"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }
    int getNumPrograms() override { return ba::mCount * ba::kEhdokkaita; }
    int getCurrentProgram() override { return ohjelma < 0 ? 0 : ohjelma; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { i = juce::jlimit (0, getNumPrograms() - 1, i); return u8 (ba::ehdokas (i / ba::kEhdokkaita, i % ba::kEhdokkaita).nimi); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // viestisäie
    ba::Asetus asetus() const;                    // nuppien nykyinen tila
    int valittu() const { return ohjelma; }       // -1 = arvottu
    void valitse (int ohjelmaNro);                // PALAA muistaa edellisen
    void annaToinen();
    void vaihdaMalli (int m);                     // vain oskillaattori, nupit säilyvät
    bool palaa();
    bool voiPalata() const { return ! historia.empty(); }

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState nappaimet;
    ba::Moottori moottori;                        // käyttöliittymä lukee vain nakyman
    std::atomic<int> soiva { -1 }, taitettu { -1 }, taittoja { 0 }, sointuja { 0 };

private:
    void aseta (const ba::Asetus&, bool vaisto);
    void set (const juce::String& id, double v);
    void talleta();
    std::array<std::atomic<float>*, ba::pCount> arvot {}; std::atomic<float>*malli = nullptr, *suodin = nullptr;
    int64_t naytteita = 0, viimeIsku = -1000000; int viimeNuotti = -1;
    std::vector<juce::ValueTree> historia; int ohjelma = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BassoProcessor)
};
