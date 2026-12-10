// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR - Eltron 100: okno "Bramka szumow" (duzo ustawien, na zly sprzet). Wspolne dla wtyczki i programu.
// (c) Ron Cyanide / FEKALIA DIABLA. Licencja: GNU GPL v3 + warunki dodatkowe (LICENSE, LICENCJA_WARUNKI_DODATKOWE.txt).
#pragma once
#include "EltronDSP.h"
#include "EltronLang.h"

namespace eltgate
{
using namespace juce;
struct QuickPreset { const char* name; float thrDb, range, atk, hold, rel, hyst, hp, den; int hum; };     // hum: -1 = nie ruszaj
static const QuickPreset kQuick[] = {
    { "Standard (jak dotąd)",                    -62.5f, -90.0f, 0.8f,  40.0f,  45.0f, 4.0f, 110.0f, 0.0f, -1 },
    { "Lekka – tylko ścisza szum (naturalna)",   -65.0f, -18.0f, 2.0f, 120.0f, 250.0f, 6.0f, 110.0f, 2.0f, -1 },
    { "Death metal – staccato, ostre cięcie",    -55.0f, -90.0f, 0.3f,  15.0f,  25.0f, 3.0f, 140.0f, 0.0f, -1 },
    { "Zły sprzęt – mocna (szum + przydźwięk)",  -45.0f, -90.0f, 0.5f,  30.0f,  60.0f, 4.0f, 180.0f, 6.0f,  1 },
    { "Single coil – brum 50 Hz",                -58.0f, -40.0f, 1.0f,  60.0f, 120.0f, 5.0f, 220.0f, 3.0f,  1 },
    { "Solo – długie wybrzmiewanie",             -66.0f, -30.0f, 2.0f, 250.0f, 600.0f, 8.0f, 110.0f, 5.0f, -1 } };
static const int kNumQuick = (int) (sizeof (kQuick) / sizeof (kQuick[0]));

class GatePanel : public Component, private Timer
{
public:
    // getThr / setThr: prog w dB (polaczony z galka BRAMKA na wzmacniaczu)
    GatePanel (elt::GateSettings& gs, std::function<float()> getThrDb, std::function<void (float)> setThrDb) : s (gs), getThr (std::move (getThrDb)), setThr (std::move (setThrDb))
    {
        struct Def { const char* name; const char* tip; double lo, hi, step, skewMid; const char* suffix; };
        static const Def defs[kN] = {
            { "Próg",               "Poniżej tego poziomu bramka się zamyka. To samo co gałka BRAMKA na wzmacniaczu. Ustaw tuż nad szumem.", -80.0, -30.0, 0.5, 0, " dB" },
            { "Redukcja",           "O ile ściszyć szum po zamknięciu. Do końca w lewo = całkowita cisza. Mniej = naturalniej (szum cichszy, ale nie ucięty).", -90.0, 0.0, 1.0, 0, " dB" },
            { "Atak",               "Jak szybko bramka się otwiera. Krótko = ostry atak kostki. Dłużej = brak pyknięcia.", 0.1, 50.0, 0.1, 3.0, " ms" },
            { "Podtrzymanie",       "Ile czekać po spadku poniżej progu, zanim zacznie zamykać. Chroni przed szarpaniem przy wybrzmiewaniu.", 0.0, 500.0, 1.0, 80.0, " ms" },
            { "Zanikanie",          "Jak szybko bramka się zamyka. Krótko = staccato jak brzytwa. Długo = dźwięk gaśnie naturalnie.", 5.0, 2000.0, 1.0, 150.0, " ms" },
            { "Histereza",          "O ile niżej od progu bramka się zamyka, niż otwiera. Więcej = nie terkocze na granicy progu.", 0.0, 12.0, 0.5, 0, " dB" },
            { "Filtr detektora",    "Bramka nie słucha niczego poniżej tej częstotliwości (buczenie, przydźwięk). Wyżej = odporniejsza na brum.", 20.0, 500.0, 1.0, 120.0, " Hz" },
            { "Odszumianie góry",   "Gdy dźwięk wygasa, przymyka górne pasmo, w którym siedzi szum i syk. 0 = wyłączone. Działa także przy otwartej bramce.", 0.0, 10.0, 0.1, 0, "" } };
        for (int i = 0; i < kN; ++i)
        {
            auto& sl = slider[i]; sl.setSliderStyle (Slider::LinearHorizontal); sl.setTextBoxStyle (Slider::TextBoxRight, false, 78, 20); sl.setRange (defs[i].lo, defs[i].hi, defs[i].step);
            if (defs[i].skewMid > 0) sl.setSkewFactorFromMidPoint (defs[i].skewMid); sl.setTextValueSuffix (defs[i].suffix); sl.setTooltip (eltlang::tr (defs[i].tip));
            sl.setColour (Slider::trackColourId, Colour (0xffe8301f)); sl.setColour (Slider::thumbColourId, Colour (0xfff2efe6)); sl.setColour (Slider::backgroundColourId, Colour (0xff2a2a2e));
            sl.setColour (Slider::textBoxTextColourId, Colour (0xfff2efe6)); sl.setColour (Slider::textBoxOutlineColourId, Colour (0xff3a3a40)); sl.setColour (Slider::textBoxBackgroundColourId, Colour (0xff18181b));
            names.add (eltlang::tr (defs[i].name)); sl.onValueChange = [this, i] { if (! loading) push (i); }; addAndMakeVisible (sl);
        }
        slider[1].setTextValueSuffix (""); slider[1].textFromValueFunction = [] (double v) { return v <= -89.5 ? eltlang::tr ("cisza") : String (v, 0) + " dB"; }; slider[1].updateText();
        slider[7].textFromValueFunction = [] (double v) { return v < 0.05 ? eltlang::tr ("wył.") : String (v, 1); }; slider[7].updateText();
        humBox.addItem (eltlang::tr ("Filtr przydźwięku sieci: wyłączony"), 1); humBox.addItem (eltlang::tr ("Filtr przydźwięku sieci: 50 Hz (Europa)"), 2); humBox.addItem (eltlang::tr ("Filtr przydźwięku sieci: 60 Hz (USA)"), 3);
        humBox.setTooltip (eltlang::tr ("Wycina buczenie sieci (50 Hz i jego harmoniczne do 250 Hz) wąskimi filtrami. Działa cały czas, także gdy grasz."));
        humBox.onChange = [this] { if (! loading) push (-1); }; addAndMakeVisible (humBox);
        quickBox.setTextWhenNothingSelected (eltlang::tr ("Gotowe ustawienia bramki…")); for (int i = 0; i < kNumQuick; ++i) quickBox.addItem (eltlang::tr (kQuick[i].name), i + 1);
        quickBox.onChange = [this] { const int i = quickBox.getSelectedId() - 1; if (i >= 0 && i < kNumQuick) applyQuick (i); }; addAndMakeVisible (quickBox);
        learnBtn.setButtonText (eltlang::tr ("Naucz się szumu")); learnBtn.setColour (TextButton::buttonColourId, Colour (0xff8a1a12));
        learnBtn.setTooltip (eltlang::tr ("Podłącz gitarę, przytłum struny i NIE GRAJ. Kliknij: przez 2 sekundy bramka zmierzy szum sprzętu i sama ustawi próg tuż nad nim. Zrób to po wybraniu gotowego ustawienia."));
        learnBtn.onClick = [this] { s.startLearn (2.0); learning = true; learnBtn.setButtonText (eltlang::tr ("Słucham… nie graj")); }; addAndMakeVisible (learnBtn);
        resetBtn.setButtonText (eltlang::tr ("Przywróć standard")); resetBtn.onClick = [this] { applyQuick (0); quickBox.setSelectedId (0, dontSendNotification); }; addAndMakeVisible (resetBtn);
        setSize (560, 500); pull(); startTimerHz (30);
    }
    void applyQuick (int i)
    {
        const auto& q = kQuick[i]; s.set (q.range, q.atk, q.hold, q.rel, q.hyst, q.hp, q.den, q.hum < 0 ? s.hum.load() : q.hum); if (setThr) setThr (q.thrDb); pull();
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff121214));
        g.setColour (Colour (0xfff2efe6)); g.setFont (Font (FontOptions (17.0f, Font::bold))); g.drawText (eltlang::tr ("BRAMKA SZUMÓW"), 16, 10, 300, 24, Justification::centredLeft);
        g.setFont (Font (FontOptions (13.0f, Font::bold))); for (int i = 0; i < kN; ++i) g.drawText (names[i], 16, slider[i].getY(), 140, slider[i].getHeight(), Justification::centredLeft);
        // miernik: poziom wejscia (zielony), prog (biala kreska), redukcja (czerwony od prawej)
        const auto m = meterRect().toFloat(); g.setColour (Colour (0xff1c1c20)); g.fillRoundedRectangle (m, 4.0f);
        auto xOf = [&] (float db) { return m.getX() + jlimit (0.0f, 1.0f, (db + 90.0f) / 90.0f) * m.getWidth(); };
        const bool op = s.isOpen.load(); g.setColour (op ? Colour (0xff3bbf5a) : Colour (0xff6a6a70)); g.fillRoundedRectangle (m.withRight (xOf (shownIn)).reduced (0, 5), 3.0f);
        const float thr = getThr ? getThr() : -80.0f; g.setColour (Colours::white); g.fillRect (xOf (thr) - 1.0f, m.getY() - 3.0f, 2.0f, m.getHeight() + 6.0f);
        g.setColour (Colour (0xff8c8c92)); g.setFont (Font (FontOptions (10.5f)));
        for (int db = -80; db <= 0; db += 20) g.drawText (String (db), (int) xOf ((float) db) - 16, (int) m.getBottom() + 2, 32, 12, Justification::centred);
        g.drawText (eltlang::tr ("poziom gitary na wejściu (dB) • biała kreska = próg"), (int) m.getX(), (int) m.getY() - 16, (int) m.getWidth(), 14, Justification::centredLeft);
        const auto lamp = juce::Rectangle<float> (m.getRight() - 150.0f, 12.0f, 150.0f, 22.0f); g.setColour (op ? Colour (0xff1f6e33) : Colour (0xff8a1a12)); g.fillRoundedRectangle (lamp, 5.0f);
        g.setColour (Colours::white); g.setFont (Font (FontOptions (12.5f, Font::bold)));
        g.drawText (op ? eltlang::tr ("OTWARTA") : eltlang::tr ("ZAMKNIĘTA") + (shownGr > -89.0f && shownGr < -0.5f ? "  " + String (roundToInt (shownGr)) + " dB" : String()), lamp, Justification::centred);
        g.setColour (Colour (0xffa8a49a)); g.setFont (Font (FontOptions (11.5f)));
        g.drawFittedText (eltlang::tr ("Kolejność: filtr przydźwięku, potem bramka i odszumianie, a dopiero potem przester. Szum jest ucinany, zanim wzmacniacz go nagłośni. Najedź myszką na suwak, żeby zobaczyć opis."),
                          16, getHeight() - 44, getWidth() - 32, 36, Justification::centredLeft, 3);
    }
    void resized() override
    {
        quickBox.setBounds (16, 44, getWidth() - 32, 26);
        int y = 118; for (int i = 0; i < kN; ++i) { slider[i].setBounds (160, y, getWidth() - 176, 26); y += 32; }
        humBox.setBounds (16, y + 4, getWidth() - 32, 26); y += 40;
        learnBtn.setBounds (16, y, 220, 28); resetBtn.setBounds (getWidth() - 196, y, 180, 28);
    }
    void refresh() { pull(); }
private:
    juce::Rectangle<int> meterRect() const { return { 16, 92, getWidth() - 32, 16 }; }
    void push (int i)
    {
        if (i == 0) { if (setThr) setThr ((float) slider[0].getValue()); return; }
        s.set ((float) slider[1].getValue(), (float) slider[2].getValue(), (float) slider[3].getValue(), (float) slider[4].getValue(), (float) slider[5].getValue(), (float) slider[6].getValue(), (float) slider[7].getValue(), humBox.getSelectedId() - 1);
    }
    void pull()
    {
        loading = true; seen = s.version.load(); if (getThr) slider[0].setValue (getThr(), dontSendNotification);
        slider[1].setValue (s.rangeDb.load(), dontSendNotification); slider[2].setValue (s.attackMs.load(), dontSendNotification); slider[3].setValue (s.holdMs.load(), dontSendNotification); slider[4].setValue (s.releaseMs.load(), dontSendNotification);
        slider[5].setValue (s.hystDb.load(), dontSendNotification); slider[6].setValue (s.scHp.load(), dontSendNotification); slider[7].setValue (s.denoise.load(), dontSendNotification); humBox.setSelectedId (s.hum.load() + 1, dontSendNotification);
        loading = false;
    }
    void timerCallback() override
    {
        if (s.learnDone.exchange (0) == 1)
        {   // nauka szumu skonczona
            const float nz = s.learnedDb.load(); if (setThr) setThr (jlimit (-80.0f, -30.0f, nz + s.hystDb.load() + 3.0f));          // prog tak, zeby punkt zamkniecia (prog - histereza) byl 3 dB nad szumem learning = false;
            learnBtn.setButtonText (eltlang::tr ("Naucz się szumu  (szum: ") + String (roundToInt (nz)) + " dB)"); pull();
        }
        if (! isShowing()) return;
        if (s.version.load() != seen || (getThr && std::abs (getThr() - (float) slider[0].getValue()) > 0.26f && ! slider[0].isMouseButtonDown())) pull();
        const float in = s.meterIn.load(), gr = s.meterGr.load(); shownIn = in > shownIn ? in : shownIn + (in - shownIn) * 0.25f; shownGr = gr;
        repaint (0, 0, getWidth(), 116);
    }
    static constexpr int kN = 8;
    elt::GateSettings& s; std::function<float()> getThr; std::function<void (float)> setThr; Slider slider[kN]; StringArray names; ComboBox humBox, quickBox; TextButton learnBtn, resetBtn;
    bool loading = false, learning = false; int seen = -1; float shownIn = -100.0f, shownGr = 0.0f;
};

class GateWindow : public DocumentWindow
{
public:
    GateWindow (elt::GateSettings& gs, std::function<float()> getThrDb, std::function<void (float)> setThrDb, LookAndFeel* lf)
        : DocumentWindow (eltlang::tr ("NAPIERDALATOR™ – Bramka szumów"), Colour (0xff121214), DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true); auto* p = new GatePanel (gs, std::move (getThrDb), std::move (setThrDb)); if (lf != nullptr) p->setLookAndFeel (lf);
        setContentOwned (p, true); setResizable (false, false); setAlwaysOnTop (true);
    }
    ~GateWindow() override { if (auto* c = getContentComponent()) c->setLookAndFeel (nullptr); }
    void closeButtonPressed() override { setVisible (false); }
};
} // namespace eltgate
