// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - stroik gitarowy pod niskie stroje (osobne okno).
// Wykrywanie wysokosci: metoda YIN (znormalizowana roznica) na czystym sygnale gitary sprzed wzmacniacza.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "EltronusDSP.h"
#include "EltronusLang.h"
namespace elttuner
{
using namespace juce;

// Zwraca czestotliwosc podstawowa w Hz albo 0, gdy nie ma wyraznego dzwieku. Zakres ok. 24 Hz - 1,3 kHz.
static float detectPitch (const float* x, int n, double sr, float* clarity = nullptr)
{
    const int dec = jmax (1, (int) std::lround (sr / 12000.0)); const double fs = sr / dec; const int m = n / dec;
    std::vector<float> d ((size_t) m); double e = 0.0;
    for (int i = 0; i < m; ++i) { float a = 0.0f; for (int k = 0; k < dec; ++k) a += x[i * dec + k]; d[(size_t) i] = a / (float) dec; e += (double) d[(size_t) i] * d[(size_t) i]; }
    if (clarity != nullptr) *clarity = 0.0f;
    if (m < 512 || e / m < 1.0e-7) return 0.0f;                                              // cisza (ponizej ok. -70 dBFS)
    const int tauMin = jmax (2, (int) (fs / 1300.0)), tauMax = jmin (m / 2 - 2, (int) (fs / 24.0)), W = m - tauMax - 1;
    if (tauMax <= tauMin + 2 || W < 64) return 0.0f;
    std::vector<float> df ((size_t) tauMax + 2, 0.0f);
    for (int tau = 1; tau <= tauMax + 1; ++tau) { double s = 0.0; for (int j = 0; j < W; ++j) { const float v = d[(size_t) j] - d[(size_t) (j + tau)]; s += (double) v * v; } df[(size_t) tau] = (float) s; }
    double run = 0.0; std::vector<float> cm ((size_t) tauMax + 2, 1.0f);
    for (int tau = 1; tau <= tauMax + 1; ++tau) { run += df[(size_t) tau]; cm[(size_t) tau] = run > 0.0 ? (float) (df[(size_t) tau] * tau / run) : 1.0f; }
    int best = -1;
    for (int tau = tauMin; tau <= tauMax; ++tau) if (cm[(size_t) tau] < 0.15f) { while (tau + 1 <= tauMax && cm[(size_t) (tau + 1)] < cm[(size_t) tau]) ++tau; best = tau; break; }
    if (best < 0) { float mn = 1.0f; for (int tau = tauMin; tau <= tauMax; ++tau) if (cm[(size_t) tau] < mn) { mn = cm[(size_t) tau]; best = tau; } if (mn > 0.35f) return 0.0f; }
    const float a = cm[(size_t) (best - 1)], b = cm[(size_t) best], c = cm[(size_t) (best + 1)], den = a - 2.0f * b + c;
    const float t = (float) best + (std::abs (den) > 1.0e-9f ? 0.5f * (a - c) / den : 0.0f);
    if (clarity != nullptr) *clarity = 1.0f - b;
    const float coarse = (float) (fs / t);
    if (dec == 1 || coarse < 150.0f) return coarse;
    // wyzsze dzwieki: dokladne poprawienie na pelnej czestotliwosci probkowania, w waskim zakresie wokol wyniku zgrubnego
    const int t0 = jmax (2, (int) std::floor (sr / (coarse * 1.06f))), t1 = jmin (n / 2 - 2, (int) std::ceil (sr / (coarse / 1.06f))), W2 = jmin (n - t1 - 2, 4096);
    if (t1 <= t0 + 1 || W2 < 256) return coarse;
    std::vector<float> f2 ((size_t) (t1 - t0 + 3)); int bi = 1; 
    for (int tau = t0 - 1; tau <= t1 + 1; ++tau) { double sm = 0.0; for (int j = 0; j < W2; ++j) { const float v = x[j] - x[j + tau]; sm += (double) v * v; } f2[(size_t) (tau - t0 + 1)] = (float) sm; }
    for (int i = 1; i < (int) f2.size() - 1; ++i) if (f2[(size_t) i] < f2[(size_t) bi]) bi = i;
    const float a2 = f2[(size_t) (bi - 1)], b2 = f2[(size_t) bi], c2 = f2[(size_t) (bi + 1)], den2 = a2 - 2.0f * b2 + c2;
    return (float) (sr / ((float) (t0 - 1 + bi) + (std::abs (den2) > 1.0e-9f ? 0.5f * (a2 - c2) / den2 : 0.0f)));
}
static String noteName (int midi) { static const char* n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H" }; return String (n[((midi % 12) + 12) % 12]) + String (midi / 12 - 1); }   // po polsku: H = B
static float midiToHz (float m, float refA = 440.0f) { return refA * std::pow (2.0f, (m - 69.0f) / 12.0f); }
static float hzToMidi (float hz, float refA = 440.0f) { return 69.0f + 12.0f * std::log2 (hz / refA); }
// Wzorzec stroju (czestotliwosc dzwieku A): do wyboru, zapamietywany w pliku stroik.txt w folderze ustawien.
static const int kRefs[] = { 415, 430, 432, 435, 438, 440, 442, 444, 446 };
static const int kNumRefs = (int) (sizeof (kRefs) / sizeof (kRefs[0]));
static bool refAllowed (int v) { for (int x : kRefs) if (x == v) return true; return false; }
static int loadRef() { const int v = eltlang::dataDir().getChildFile ("stroik.txt").loadFileAsString().trim().getIntValue(); return refAllowed (v) ? v : 440; }
static void saveRef (int v) { if (refAllowed (v)) eltlang::dataDir().getChildFile ("stroik.txt").replaceWithText (String (v)); }

struct Tuning { const char* name; int notes[7]; int count; };                                   // nuty MIDI od najgrubszej struny
static const Tuning kTunings[] = {
    { "Chromatyczny (dowolna nuta)", { 0 }, 0 },
    { "E standard  (E A D G H E)", { 40, 45, 50, 55, 59, 64 }, 6 },
    { "Eb – pół tonu niżej", { 39, 44, 49, 54, 58, 63 }, 6 },
    { "D standard – cały ton niżej", { 38, 43, 48, 53, 57, 62 }, 6 },
    { "C# standard", { 37, 42, 47, 52, 56, 61 }, 6 },
    { "C standard", { 36, 41, 46, 51, 55, 60 }, 6 },
    { "H standard (B) – death metal", { 35, 40, 45, 50, 54, 59 }, 6 },
    { "A standard – bardzo nisko", { 33, 38, 43, 48, 52, 57 }, 6 },
    { "Drop D", { 38, 45, 50, 55, 59, 64 }, 6 },
    { "Drop C", { 36, 43, 48, 53, 57, 62 }, 6 },
    { "Drop H (B)", { 35, 42, 47, 52, 56, 61 }, 6 },
    { "Drop A", { 33, 40, 45, 50, 54, 59 }, 6 },
    { "7 strun: H standard (H E A D G H E)", { 35, 40, 45, 50, 55, 59, 64 }, 7 },
    { "7 strun: Drop A", { 33, 40, 45, 50, 55, 59, 64 }, 7 },
    { "BAS 4 struny: E standard (E A D G)", { 28, 33, 38, 43 }, 4 },
    { "BAS 4 struny: D standard", { 26, 31, 36, 41 }, 4 },
    { "BAS 4 struny: Drop D", { 26, 33, 38, 43 }, 4 },
    { "BAS 4 struny: C standard", { 24, 29, 34, 39 }, 4 },
    { "BAS 5 strun: H E A D G", { 23, 28, 33, 38, 43 }, 5 },
    { "BAS 5 strun: A D G C F (cały ton niżej)", { 21, 26, 31, 36, 41 }, 5 } };
static const int kNumTunings = (int) (sizeof (kTunings) / sizeof (kTunings[0]));

class TunerPanel : public Component, private Timer
{
public:
    TunerPanel (elt::SpectrumTap& in, std::atomic<bool>& muteFlag) : tap (in), mute (muteFlag)
    {
        for (int i = 0; i < kNumTunings; ++i) tuningBox.addItem (eltlang::tr (kTunings[i].name), i + 1);
        tuningBox.setSelectedId (lastTuning() + 1, dontSendNotification); tuningBox.onChange = [this] { lastTuning() = tuningBox.getSelectedId() - 1; repaint(); }; addAndMakeVisible (tuningBox);
        for (int i = 0; i < kNumRefs; ++i) refBox.addItem ("A = " + String (kRefs[i]) + " Hz", kRefs[i]);
        refBox.setSelectedId (refA(), dontSendNotification); refBox.setTooltip (eltlang::tr ("Wzorzec stroju: częstotliwość dźwięku A. Zwykle 440 Hz."));
        refBox.onChange = [this] { const int v = refBox.getSelectedId(); if (refAllowed (v)) { refA() = v; saveRef (v); } repaint(); }; addAndMakeVisible (refBox);
        muteBtn.setButtonText (eltlang::tr ("Wycisz dźwięk na czas strojenia")); muteBtn.setColour (ToggleButton::textColourId, Colour (0xfff2efe6)); muteBtn.setColour (ToggleButton::tickColourId, Colour (0xffff5a3c));
        muteBtn.setToggleState (mute.load(), dontSendNotification); muteBtn.onClick = [this] { mute = muteBtn.getToggleState(); }; addAndMakeVisible (muteBtn);
        setSize (620, 330); startTimerHz (20);
    }
    ~TunerPanel() override { mute = false; }
    void visibilityChanged() override { if (! isShowing()) { mute = false; muteBtn.setToggleState (false, dontSendNotification); } }
    void resized() override { auto t = getLocalBounds().reduced (12, 8); auto row = t.removeFromTop (26); tuningBox.setBounds (row.removeFromLeft (262)); row.removeFromLeft (8); refBox.setBounds (row.removeFromLeft (112)); row.removeFromLeft (10); muteBtn.setBounds (row); }
    void analyse()
    {
        const double sr = tap.sampleRate.load(); const int n = jlimit (4096, 16384, (int) (8192.0 * sr / 48000.0) & ~1); std::vector<float> d ((size_t) n); tap.latest (d.data(), n);
        float cl = 0.0f; const float f = detectPitch (d.data(), n, sr, &cl);
        if (f > 0.0f) { hz = hz > 0.0f && std::abs (12.0f * std::log2 (f / hz)) < 0.7f ? hz + (f - hz) * 0.45f : f; silent = 0; } else if (++silent > 8) hz = 0.0f;
    }
    float currentHz() const { return hz; }
    void setReference (int v) { if (refAllowed (v)) { refA() = v; refBox.setSelectedId (v, dontSendNotification); } }
    int reference() const { return refA(); }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff121214)); auto r = getLocalBounds().reduced (12, 8).withTrimmedTop (34);
        const auto& tu = kTunings[jlimit (0, kNumTunings - 1, tuningBox.getSelectedId() - 1)];
        int target = -1; float cents = 0.0f; String name = "–";
        if (hz > 0.0f)
        {
            const float mf = hzToMidi (hz, (float) refA());
            if (tu.count == 0) target = (int) std::lround (mf);
            else { float bd = 1.0e9f; for (int i = 0; i < tu.count; ++i) { const float dd = std::abs (mf - (float) tu.notes[i]); if (dd < bd) { bd = dd; target = tu.notes[i]; } } }
            cents = (mf - (float) target) * 100.0f; name = noteName (target);
        }
        const bool ok = hz > 0.0f && std::abs (cents) <= 3.0f; const Colour col = hz <= 0.0f ? Colour (0xff6a665e) : ok ? Colour (0xff6fe36a) : std::abs (cents) < 15.0f ? Colour (0xffffe060) : Colour (0xffff5a3c);
        auto top = r.removeFromTop (120);
        g.setColour (col); g.setFont (Font (FontOptions (96.0f, Font::bold))); g.drawText (name, top, Justification::centred);
        g.setFont (Font (FontOptions (15.0f, Font::bold))); g.setColour (Colour (0xffb8b4a8));
        g.drawText (hz > 0.0f ? String (hz, 1) + " Hz" : eltlang::tr ("zagraj jedną strunę"), top.removeFromBottom (18).translated (0, 6), Justification::centred);
        auto bar = r.removeFromTop (64).reduced (10, 12).toFloat();                                                    // wskaznik -50..+50 centow
        g.setColour (Colour (0xff1e1e22)); g.fillRoundedRectangle (bar, 6.0f);
        g.setColour (Colour (0x406fe36a)); g.fillRect (bar.getCentreX() - bar.getWidth() * 0.03f, bar.getY(), bar.getWidth() * 0.06f, bar.getHeight());
        for (int c = -50; c <= 50; c += 10) { const float x = bar.getCentreX() + bar.getWidth() * 0.5f * (float) c / 50.0f * 0.96f; g.setColour (Colours::white.withAlpha (c == 0 ? 0.8f : 0.2f)); g.fillRect (x - 0.5f, bar.getY() + (c == 0 ? 0.0f : 10.0f), 1.0f, bar.getHeight() - (c == 0 ? 0.0f : 20.0f)); }
        if (hz > 0.0f)
        {
            const float x = bar.getCentreX() + bar.getWidth() * 0.5f * jlimit (-50.0f, 50.0f, cents) / 50.0f * 0.96f;
            g.setColour (col); g.fillRoundedRectangle (x - 5.0f, bar.getY() - 4.0f, 10.0f, bar.getHeight() + 8.0f, 4.0f);
        }
        g.setFont (Font (FontOptions (14.0f, Font::bold))); g.setColour (col);
        g.drawText (hz <= 0.0f ? String() : ok ? eltlang::tr ("STROI") : cents < 0 ? eltlang::tr ("za nisko – dokręć (") + String ((int) std::lround (cents)) + eltlang::tr (" centów)")
                                                                                         : eltlang::tr ("za wysoko – popuść (+") + String ((int) std::lround (cents)) + eltlang::tr (" centów)"), r.removeFromTop (22), Justification::centred);
        if (tu.count > 0)                                                                                              // struny wybranego stroju
        {
            auto sr2 = r.removeFromTop (44).reduced (10, 4); const int w = sr2.getWidth() / tu.count;
            for (int i = 0; i < tu.count; ++i)
            {
                auto cell = sr2.removeFromLeft (w).reduced (3, 0).toFloat(); const bool cur = tu.notes[i] == target;
                g.setColour (cur ? col.withAlpha (0.9f) : Colour (0xff26262a)); g.fillRoundedRectangle (cell, 5.0f);
                g.setColour (cur ? Colour (0xff101012) : Colour (0xffd8d4c8)); g.setFont (Font (FontOptions (15.0f, Font::bold))); g.drawText (noteName (tu.notes[i]), cell.withTrimmedBottom (14.0f), Justification::centred);
                g.setFont (Font (FontOptions (10.0f))); g.drawText (eltlang::tr ("struna ") + String (tu.count - i) + "  " + String (midiToHz ((float) tu.notes[i], (float) refA()), 1) + " Hz", cell.withTrimmedTop (22.0f), Justification::centred);
            }
        }
        g.setColour (Colour (0xff8a867c)); g.setFont (Font (FontOptions (11.0f)));
        g.drawText (eltlang::tr ("Graj jedną strunę naraz. Stroik słucha czystej gitary sprzed wzmacniacza. H = angielskie B."), getLocalBounds().removeFromBottom (22).reduced (12, 0), Justification::centredLeft);
    }
private:
    static int& refA() { static int v = loadRef(); return v; }
    static int& lastTuning() { static int t = 6; return t; }                                                           // domyslnie H standard (death metal)
    void timerCallback() override { if (! isShowing()) return; analyse(); repaint(); }
    elt::SpectrumTap& tap; std::atomic<bool>& mute; ComboBox tuningBox, refBox; ToggleButton muteBtn; float hz = 0.0f; int silent = 0;
};

class TunerWindow : public DocumentWindow
{
public:
    TunerWindow (elt::SpectrumTap& in, std::atomic<bool>& muteFlag, LookAndFeel* lf)
        : DocumentWindow (eltlang::tr ("NAPIERDALATOR™ – Stroik"), Colour (0xff121214), DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true); auto* p = new TunerPanel (in, muteFlag); if (lf != nullptr) p->setLookAndFeel (lf);
        setContentOwned (p, true); setResizable (false, false); setAlwaysOnTop (true);
    }
    ~TunerWindow() override { if (auto* c = getContentComponent()) c->setLookAndFeel (nullptr); }
    void closeButtonPressed() override { setVisible (false); }
};
} // namespace elttuner
