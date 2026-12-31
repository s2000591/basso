#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
#include "PluginProcessor.h"
#include "ui/Look.h"

// Aaltomuoto: kaksi jaksoa, aina samasta vaiheesta. Kun mikään ei soi, näkyy nykyisten nuppien esikatselu himmeänä.
class Aaltoikkuna : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Aaltoikkuna (BassoProcessor& p) : proc (p), taittoja (p.taittoja), sointuja (p.sointuja) { esi.prepare (48000); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { ulos = ! ulos; repaint(); }
    void poll();
private:
    BassoProcessor& proc; ba::Moottori esi; ba::Asetus viime; bool ulos = true, elossa = false, tehty = false; uint32_t kello = 0; int hiljaa = 99, viesti = 0, taittoja, sointuja, kerta = 0, rauha = 0; juce::String teksti;
    std::vector<float> a, b;      // lopputulos, oskillaattori
};

class BassoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BassoEditor (BassoProcessor&);
    ~BassoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void teema();
    void pollNow() { timerCallback(); }
private:
    struct Nuppi { juce::Slider s; juce::Label l, m; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; };
    struct Tyyppi : juce::TextButton { std::function<void()> oikea; void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (oikea) oikea(); } else TextButton::mouseDown (e); } };
    void timerCallback() override;
    void nuppi (int p, const juce::String& nimi, const juce::String& ohje, int alue);
    void pane (int p, int x, int y, int koko);
    void ryhma (juce::GroupComponent&, const juce::String&, int alue, int x, int y, int w, int h);
    BassoProcessor& proc; BassoLook look; std::map<int, std::unique_ptr<Nuppi>> nupit;
    juce::GroupComponent gOsk, gPohja, gSoitto, gSuodin, gVerho, gLika, gLoppu; Tyyppi tyypit[ba::mCount]; juce::TextButton ehdokkaat[ba::kEhdokkaita], toinen, palaa, sEd, sSe;
    juce::ComboBox suodin, teemaBox; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> suodinA; juce::Slider taso; juce::Label tasoL; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tasoA;
    Aaltoikkuna aalto; juce::MidiKeyboardComponent koskettimet; juce::TooltipWindow vihjeet { this, 500 }; int malli = -1, valittu = -2;
};
