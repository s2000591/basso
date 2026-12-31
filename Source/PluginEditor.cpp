#include "PluginEditor.h"
using namespace juce;
namespace ui = ba::ui;

static String nuottiNimi (int n) { return MidiMessage::getMidiNoteName (n, true, true, 5); }      // kuten Renoisessa: MIDI 48 = C4

// ===============================================================================================================
void Aaltoikkuna::poll()
{
    const uint32_t k = proc.moottori.nakyma.kello; const bool soi = proc.soiva >= 0; if (soi) hiljaa = 0; else if (hiljaa < 99) ++hiljaa;
    // kärsivällisyys loppuu vähitellen ja palaa, kun korkeita nuotteja ei ole kuulunut 20 sekuntiin
    if (++rauha > 600) kerta = 0;
    if (const int t = proc.sointuja; t != sointuja) { sointuja = t; teksti = "Yksi kerrallaan, kiitos."; viesti = 75; repaint(); }
    if (const int t = proc.taittoja; t != taittoja)
    {
        taittoja = t; rauha = 0; const int n = proc.taitettu; const String k = nuottiNimi (ba::taita (n));
        switch (kerta++)
        {
            case 0: teksti = nuottiNimi (n) + " ei ole basso. Soitan " + k + "."; break;
            case 1: teksti = "Kuten sanoin, " + k + "."; break;
            case 2: teksti = "Juniper on tuolla."; break;
            default: teksti = u8 ("Hyvä on. ") + k + ". Taas."; break;
        }
        viesti = 75; repaint();
    }
    if (viesti > 0 && --viesti == 0) repaint();
    if (soi && k != kello) { kello = k; elossa = true; proc.moottori.nakyma.lue (true, a, 512); proc.moottori.nakyma.lue (false, b, 512); repaint(); }
    if (hiljaa > 12)
    {
        const auto q = proc.asetus(); if (tehty && ! elossa && q.malli == viime.malli && q.suodin == viime.suodin && q.v == viime.v) return;
        viime = q; elossa = false; tehty = true; auto e = q; e.v[ba::pVaisto] = 0; e.v[ba::pGlide] = 0; esi.set (e); esi.prepare (48000); esi.noteOn (33, 0.8); float L[256], R[256]; for (int i = 0; i < 28; ++i) esi.process (L, R, 256, 120, false, 0);      // 150 ms iskun jälkeen
        esi.nakyma.lue (true, a, 512); esi.nakyma.lue (false, b, 512); repaint();
    }
}
void Aaltoikkuna::paint (Graphics& g)
{
    const auto p = ui::palOf (*this); const auto r = getLocalBounds().toFloat().reduced (3.0f); g.setColour (ui::panelOf (p).withAlpha (0.5f)); g.fillRoundedRectangle (r, 4.0f);
    g.setColour (p.dim.withAlpha (0.5f)); const float cy = r.getCentreY() + 7.0f; g.drawHorizontalLine ((int) cy, r.getX() + 6, r.getRight() - 6); for (int i = 1; i < 4; ++i) { const float x = r.getX() + r.getWidth() * (float) i / 4.0f; const float d[] = { 2, 5 }; g.drawDashedLine ({ x, r.getY() + 6, x, r.getBottom() - 6 }, d, 2, 1.0f); }
    auto viiva = [&] (const std::vector<float>& v, Colour c, float w, bool hehku)
    {
        if (v.empty()) return; float pk = 0.02f; for (float x : v) pk = jmax (pk, std::abs (x)); Path t; const float h = r.getHeight() * 0.37f; for (size_t i = 0; i < v.size(); ++i) { const Point<float> q { r.getX() + r.getWidth() * (float) i / (float) (v.size() - 1), cy - h * v[i] / pk }; if (i) t.lineTo (q); else t.startNewSubPath (q); }
        Graphics::ScopedSaveState s (g); g.reduceClipRegion (r.toNearestInt()); if (hehku && p.colored) { g.setColour (c.withAlpha (0.16f)); g.strokePath (t, PathStrokeType (w + 6.0f, PathStrokeType::curved)); } g.setColour (c); g.strokePath (t, PathStrokeType (w, PathStrokeType::curved));
    };
    const float al = elossa ? 1.0f : 0.6f; viiva (ulos ? b : a, p.mid.withAlpha (0.28f), 1.2f, false); viiva (ulos ? a : b, p.bright.withAlpha (al), 2.2f, elossa);
    ui::glowFrame (g, r, p.colored ? p.mid : p.dim, p.colored, 4.0f); g.setFont (ui::mono (12.5f, true)); g.setColour (p.mid); const auto o = r.reduced (12.0f, 7.0f); g.drawText (ulos ? "LOPPUTULOS" : "OSKILLAATTORI", o, Justification::topLeft, false);
    const int n = proc.soiva; g.drawText (elossa && n >= 0 ? nuottiNimi (n) : String ("esikatselu"), o, Justification::topRight, false);
    if (viesti > 0) { g.setFont (ui::title (30.0f)); const auto q = r.withSizeKeepingCentre (jmin (r.getWidth() - 40.0f, 430.0f), 40.0f); g.setColour (p.bg.withAlpha (0.9f)); g.fillRoundedRectangle (q, 4.0f); g.setColour (p.bright); g.drawText (teksti, q, Justification::centred, false); }
}

// ===============================================================================================================
void BassoEditor::nuppi (int p, const String& nimi, const String& ohje, int alue)
{
    auto k = std::make_unique<Nuppi>(); k->s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); k->s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0); k->s.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    k->s.setTooltip (ohje); k->l.setText (nimi, dontSendNotification); k->l.setFont (ui::mono (12.5f, true)); k->m.setFont (ui::mono (11.5f)); for (auto* l : { &k->l, &k->m }) { l->setJustificationType (Justification::centred); l->setInterceptsMouseClicks (false, false); l->setMinimumHorizontalScale (0.8f); ui::setArea (*l, alue); addAndMakeVisible (*l); }
    ui::setArea (k->s, alue); addAndMakeVisible (k->s); const auto id = ba::maaritykset()[(size_t) p].id; k->a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->s); auto* q = proc.apvts.getParameter (id); k->s.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue())); nupit[p] = std::move (k);
}
void BassoEditor::pane (int p, int x, int y, int k) { auto& n = *nupit.at (p); n.s.setBounds (x, y, k, k); n.l.setBounds (x - 18, y + k - 1, k + 36, 16); n.m.setBounds (x - 22, y + k + 13, k + 44, 15); }
void BassoEditor::ryhma (GroupComponent& g, const String& t, int alue, int x, int y, int w, int h) { g.setText (t); ui::setArea (g, alue); addAndMakeVisible (g); g.toBack(); g.setBounds (x, y, w, h); }

BassoEditor::BassoEditor (BassoProcessor& p) : AudioProcessorEditor (p), proc (p), aalto (p), koskettimet (p.nappaimet, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&look);
    for (int i = 0; i < ba::mCount; ++i)
    {
        auto& t = tyypit[i]; static const char* isot[ba::mCount] = { "KLASSINEN", "FM", "TAITTAJA", "VAIHESÄRÖ", "KIELI", "VOKAALI", "REESE" }; t.setButtonText (u8 (isot[i])); t.onClick = [this, i] { proc.valitse (i * ba::kEhdokkaita); }; t.oikea = [this, i] { proc.vaihdaMalli (i); };
        t.setTooltip (u8 ("Vaihda bassotyyppi: saat heti soittovalmiin basson.\nOikea nappi vaihtaa vain oskillaattorin, ja kaikki nupit säilyvät.")); ui::setArea (t, 0); addAndMakeVisible (t);
    }
    for (int i = 0; i < ba::kEhdokkaita; ++i) { auto& e = ehdokkaat[i]; e.onClick = [this, i] { proc.valitse (proc.asetus().malli * ba::kEhdokkaita + i); }; e.setTooltip (u8 ("Valmis ehdokas. Jos leikki lähti käsistä, tästä pääsee takaisin järkevään bassoon.")); ui::setArea (e, 3); addAndMakeVisible (e); }
    toinen.setButtonText ("ANNA TOINEN"); toinen.setTooltip (u8 ("Uusi basso samasta tyypistä. Sekoittaa hyviä ehdokkaita ja lisää omiaan, joten tulos pysyy bassona. Väistö ei muutu.")); toinen.onClick = [this] { proc.annaToinen(); }; ui::setArea (toinen, 4); addAndMakeVisible (toinen);
    palaa.setButtonText ("PALAA"); palaa.setTooltip (u8 ("Edellinen soundi, juuri sellaisena kuin se oli (50 askelta).")); palaa.onClick = [this] { proc.palaa(); }; addAndMakeVisible (palaa);
    for (int i = 0; i < ui::numThemes(); ++i) teemaBox.addItem (ui::themeName (i), i + 1);
    teemaBox.setSelectedItemIndex (ui::theme(), dontSendNotification); teemaBox.onChange = [this] { ui::setTheme (teemaBox.getSelectedItemIndex()); teema(); }; addAndMakeVisible (teemaBox);
    ui::setArea (aalto, 1); aalto.setTooltip (u8 ("Kaksi jaksoa aaltomuotoa. Klikkaus vaihtaa lopputuloksen ja oskillaattorin välillä, toinen näkyy taustalla himmeänä.")); addAndMakeVisible (aalto);

    nuppi (ba::pMuoto, "MUOTO", u8 ("Aaltomuodon päänuppi. Merkitys vaihtuu bassotyypin mukaan ja lukee nupin alla."), 0); nuppi (ba::pLiike, "LIIKE", u8 ("Kuinka soundi elää nuotin aikana. Merkitys lukee nupin alla."), 0);
    nuppi (ba::pLuonne, "LUONNE", u8 ("Tyypin oma erikoisuus. Merkitys lukee nupin alla."), 0); nuppi (ba::pRoso, "ROSOISUUS", u8 ("Tyypin oma likaisuus jo oskillaattorissa. Merkitys lukee nupin alla."), 0);
    nuppi (ba::pSub, "SUB", u8 ("Puhdas siniaalto perustaajuudella. Ohittaa suotimen, lian ja leveyden, joten yläpäätä voi rääkätä rauhassa. Muu ääni väistyy sen tieltä."), 5); nuppi (ba::pNapsu, "NAPSU", u8 ("Alukkeen luonne. Vasemmalle pehmeä alku, oikealle napakka klik."), 5);
    nuppi (ba::pGlide, "GLIDE", u8 ("Liuku edellisestä nuotista. Limittäin soitetut nuotit liukuvat ilman uutta iskua."), 2); nuppi (ba::pAks, "AKSENTTI", u8 ("Kuinka paljon kovempaa ja kirkkaammin voimakkaat nuotit soivat."), 2);
    nuppi (ba::pCut, "CUTOFF", u8 ("Suotimen rajataajuus. Seuraa sävelkorkeutta puolittain."), 1); nuppi (ba::pReso, "RESO", u8 ("Suotimen resonanssi."), 1); nuppi (ba::pVerho, "VERHO", u8 ("Kuinka paljon suodin aukeaa iskulla."), 1);
    nuppi (ba::pTakaisin, "TAKAISIN", u8 ("Takaisinkytkentä: ulostulo takaisin suotimeen, kuten vanhassa Minimoog-tempussa. Ensin paksunee, sitten alkaa karjua."), 1);
    nuppi (ba::pFdec, "SUODIN DEC", u8 ("Kuinka nopeasti suodin sulkeutuu. Ohjaa myös oskillaattorin verhoa."), 3); nuppi (ba::pAdec, u8 ("ÄÄNI DEC"), u8 ("Kuinka nopeasti ääni vaimenee sustainin tasolle."), 3); nuppi (ba::pSus, "SUSTAIN", u8 ("Taso, jolla pidetty nuotti soi. 0 = pelkkä isku."), 3); nuppi (ba::pRel, "RELEASE", u8 ("Häntä koskettimen noustua."), 3);
    nuppi (ba::pDrive, "DRIVE", u8 ("Särö suotimen jälkeen. Ei koske subiin."), 4); nuppi (ba::pSavy, u8 ("SÄVY"), u8 ("Särön jälkeinen sävy: vasemmalle tummempi, oikealle kirkkaampi."), 4);
    nuppi (ba::pLeveys, "LEVEYS", u8 ("Levittää vain yläpään. Pohja pysyy keskellä, ja monona leveys katoaa jäljettömiin."), 5); nuppi (ba::pVaisto, u8 ("VÄISTÖ"), u8 ("Painuu alas joka neljäsosalla kuin sidechain, isännän tempossa. Säilyy, kun vaihdat bassoa."), 5);
    suodin.addItemList (dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("suodin"))->choices, 1); suodinA = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "suodin", suodin); suodin.setTooltip ("Suotimen malli kirjastosta.");
    sEd.setButtonText (u8 ("\xe2\x97\x80")); sSe.setButtonText (u8 ("\xe2\x96\xb6")); auto siirra = [this] (int d) { suodin.setSelectedItemIndex ((suodin.getSelectedItemIndex() + d + ba::kSuotimet) % ba::kSuotimet); }; sEd.onClick = [siirra] { siirra (-1); }; sSe.onClick = [siirra] { siirra (1); }; for (auto* c : std::initializer_list<Component*> { &suodin, &sEd, &sSe }) { ui::setArea (*c, 1); addAndMakeVisible (*c); }
    taso.setSliderStyle (Slider::LinearHorizontal); taso.setTextBoxStyle (Slider::NoTextBox, false, 0, 0); taso.setTooltip (u8 ("Lopputaso. Ehdokkaat ja arvotut bassot on valmiiksi tasattu yhtä koviksi.")); tasoA = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "taso", taso); tasoL.setText ("TASO", dontSendNotification); tasoL.setFont (ui::mono (12.5f, true)); addAndMakeVisible (taso); addAndMakeVisible (tasoL);

    koskettimet.setAvailableRange (24, 59); koskettimet.setOctaveForMiddleC (5); koskettimet.setScrollButtonsVisible (false); addAndMakeVisible (koskettimet); teema(); setSize (1000, 660); startTimerHz (30); timerCallback();
}
BassoEditor::~BassoEditor() { stopTimer(); setLookAndFeel (nullptr); }
void BassoEditor::teema()
{
    look.refresh(); const auto p = ui::base(); taso.setColour (Slider::trackColourId, p.mid); taso.setColour (Slider::backgroundColourId, p.dim); taso.setColour (Slider::thumbColourId, p.bright);
    for (auto& n : nupit) { n.second->l.setColour (Label::textColourId, ui::palOf (n.second->l).bright); n.second->m.setColour (Label::textColourId, ui::palOf (n.second->m).mid); }
    koskettimet.setColour (MidiKeyboardComponent::whiteNoteColourId, p.mid.interpolatedWith (p.bright, 0.6f)); koskettimet.setColour (MidiKeyboardComponent::blackNoteColourId, ui::light() ? p.mid : p.bg); koskettimet.setColour (MidiKeyboardComponent::keySeparatorLineColourId, p.dim); koskettimet.setColour (MidiKeyboardComponent::keyDownOverlayColourId, ui::area (0).mid); koskettimet.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, ui::area (0).mid.withAlpha (0.3f)); koskettimet.setColour (MidiKeyboardComponent::textLabelColourId, p.bg); koskettimet.setColour (MidiKeyboardComponent::shadowColourId, Colours::transparentBlack);
    sendLookAndFeelChange(); repaint();
}
void BassoEditor::paint (Graphics& g)
{
    g.fillAll (ui::base().bg); g.setColour (ui::base().bright); g.setFont (ui::title (42.0f)); g.drawText ("BASSO", 14, 4, 110, 42, Justification::centredLeft, false); g.setColour (ui::base().mid); g.setFont (ui::mono (11.5f)); g.drawText ("v" BA_VERSION, 112, 22, 60, 16, Justification::centredLeft, false);
}
void BassoEditor::resized()
{
    toinen.setBounds (300, 11, 150, 28); palaa.setBounds (456, 11, 74, 28); tasoL.setBounds (552, 11, 126, 28); taso.setBounds (680, 11, 186, 28); teemaBox.setBounds (882, 12, 106, 26);
    for (int i = 0; i < ba::mCount; ++i) tyypit[i].setBounds (12 + i * 140, 50, 136, 34);
    for (int i = 0; i < ba::kEhdokkaita; ++i) ehdokkaat[i].setBounds (12 + i * 245, 92, 241, 26);
    aalto.setBounds (8, 122, 984, 150);
    ryhma (gOsk, "OSKILLAATTORI", 0, 8, 274, 540, 158); int x = 40; for (int p : { ba::pMuoto, ba::pLiike, ba::pLuonne, ba::pRoso }) { pane (p, x, 300, 90); x += 128; }
    ryhma (gPohja, "POHJA", 5, 552, 274, 218, 158); pane (ba::pSub, 580, 310, 70); pane (ba::pNapsu, 678, 310, 70);
    ryhma (gSoitto, "SOITTO", 2, 774, 274, 218, 158); pane (ba::pGlide, 802, 310, 70); pane (ba::pAks, 900, 310, 70);
    ryhma (gSuodin, "SUODIN", 1, 8, 434, 324, 158); sEd.setBounds (22, 458, 24, 24); suodin.setBounds (50, 458, 238, 24); sSe.setBounds (292, 458, 24, 24); x = 26; for (int p : { ba::pCut, ba::pReso, ba::pVerho, ba::pTakaisin }) { pane (p, x, 496, 64); x += 76; }
    ryhma (gVerho, "VERHOT", 3, 336, 434, 332, 158); x = 356; for (int p : { ba::pFdec, ba::pAdec, ba::pSus, ba::pRel }) { pane (p, x, 482, 64); x += 78; }
    ryhma (gLika, "LIKA", 4, 672, 434, 158, 158); pane (ba::pDrive, 686, 482, 64); pane (ba::pSavy, 754, 482, 64);
    ryhma (gLoppu, "LOPPU", 5, 834, 434, 158, 158); pane (ba::pLeveys, 848, 482, 64); pane (ba::pVaisto, 916, 482, 64);
    koskettimet.setBounds (12, 598, 976, 54); koskettimet.setKeyWidth (976.0f / 21.0f);
}
void BassoEditor::timerCallback()
{
    const auto a = proc.asetus(); const int v = proc.valittu(); aalto.poll(); palaa.setEnabled (proc.voiPalata()); tasoL.setText ("TASO " + String (a.v[ba::pTaso], 1) + " dB", dontSendNotification);
    static const int mk[4] = { ba::pMuoto, ba::pLiike, ba::pLuonne, ba::pRoso };
    if (a.malli != malli || v != valittu)
    {
        malli = a.malli; valittu = v; for (int i = 0; i < ba::mCount; ++i) tyypit[i].setToggleState (i == malli, dontSendNotification);
        for (int i = 0; i < ba::kEhdokkaita; ++i) { ehdokkaat[i].setButtonText (u8 (ba::ehdokas (malli, i).nimi)); ehdokkaat[i].setToggleState (v == malli * ba::kEhdokkaita + i, dontSendNotification); }
        for (int i = 0; i < 4; ++i) nupit.at (mk[i])->m.setText (u8 (ba::makroNimi (malli, i)), dontSendNotification);
    }
    if (malli == ba::mFm) nupit.at (ba::pLuonne)->m.setText ("suhde 1:" + String (ba::kFmSuhteet[ba::fmSuhde (a.v[ba::pLuonne])]), dontSendNotification);
    if (malli == ba::mReese) nupit.at (ba::pLiike)->m.setText ("huojunta " + String (ba::huojuntaHz (a.v[ba::pLiike]), 1) + " Hz", dontSendNotification);
}
