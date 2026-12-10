// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRON 100 - okno "Korektor i analizator": zywe widmo dzwieku + krzywa korekcji z punktami przesuwanymi myszka.
// Wyglad wlasny (autor: Ron Cyanide / FEKALIA DIABLA).
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "EltronDSP.h"
#include "EltronLang.h"
namespace elteq
{
using namespace juce;

class EqPanel : public Component, private Timer
{
public:
    EqPanel (elt::PostEq& e, elt::SpectrumTap& pre, elt::SpectrumTap& post) : eq (e), tapPre (pre), tapPost (post)
    {
        auto setupToggle = [this] (ToggleButton& b, const char* txt, const char* tip)
        { b.setButtonText (eltlang::tr (txt)); b.setTooltip (eltlang::tr (tip)); b.setColour (ToggleButton::textColourId, Colour (0xfff2efe6)); b.setColour (ToggleButton::tickColourId, Colour (0xffff5a3c)); addAndMakeVisible (b); };
        setupToggle (onBtn, "Korektor włączony", "Wyłącz, żeby porównać brzmienie bez korekcji");
        setupToggle (preBtn, "Pokaż widmo przed korekcją", "Szara linia = dźwięk przed korektorem");
        setupToggle (holdBtn, "Trzymaj szczyty", "Cienka linia pamięta najgłośniejsze miejsca widma");
        onBtn.setToggleState (eq.enabled.load(), dontSendNotification); onBtn.onClick = [this] { eq.enabled = onBtn.getToggleState(); ++eq.version; repaint(); };
        preBtn.onClick = [this] { repaint(); }; holdBtn.onClick = [this] { std::fill (peak.begin(), peak.end(), -120.0f); };
        resetBtn.setButtonText (eltlang::tr ("Zeruj wszystko")); resetBtn.onClick = [this] { eq.resetAll(); onBtn.setToggleState (true, dontSendNotification); sel = -1; repaint(); }; addAndMakeVisible (resetBtn);
        for (auto* v : { &smPost, &smPre, &peak }) v->assign ((size_t) kBins, -120.0f);
        window.resize ((size_t) kFft); for (int i = 0; i < kFft; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * MathConstants<float>::pi * (float) i / (float) (kFft - 1));
        setSize (860, 470); startTimerHz (30);
    }
    void resized() override
    {
        auto top = getLocalBounds().removeFromTop (34).reduced (10, 5);
        onBtn.setBounds (top.removeFromLeft (170)); preBtn.setBounds (top.removeFromLeft (230)); holdBtn.setBounds (top.removeFromLeft (150)); resetBtn.setBounds (top.removeFromRight (130));
    }
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().withTrimmedTop (36.0f).withTrimmedBottom (52.0f).reduced (44.0f, 6.0f).withTrimmedRight (-30.0f); }
    static constexpr float kMinF = 20.0f, kMaxF = 20000.0f, kRange = 18.0f;
    float xOf (float f) const { const auto r = plot(); return r.getX() + r.getWidth() * std::log (f / kMinF) / std::log (kMaxF / kMinF); }
    float fOf (float x) const { const auto r = plot(); return kMinF * std::pow (kMaxF / kMinF, jlimit (0.0f, 1.0f, (x - r.getX()) / r.getWidth())); }
    float yOfDb (float db) const { const auto r = plot(); return r.getCentreY() - r.getHeight() * 0.5f * db / kRange; }
    float dbOfY (float y) const { const auto r = plot(); return jlimit (-kRange, kRange, (r.getCentreY() - y) / (r.getHeight() * 0.5f) * kRange); }
    float ySpec (float db) const { const auto r = plot(); return r.getBottom() - r.getHeight() * jlimit (0.0f, 1.0f, (db + 84.0f) / 84.0f); }      // widmo: -84..0 dB
    static Colour bandColour (int i) { static const uint32 c[elt::kEqBands] = { 0xffff5a3c, 0xffffa040, 0xffffe060, 0xff9be36a, 0xff4fd6c0, 0xff5aa8ff, 0xffa58cff, 0xffff7ad0 }; return Colour (c[i]); }

    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff121214)); const auto r = plot();
        g.setGradientFill (ColourGradient (Colour (0xff1b1b1f), 0, r.getY(), Colour (0xff0b0b0d), 0, r.getBottom(), false)); g.fillRoundedRectangle (r.expanded (2.0f), 5.0f);
        g.setFont (Font (FontOptions (11.0f)));
        for (float f : { 20.0f, 30.0f, 40.0f, 50.0f, 60.0f, 80.0f, 100.0f, 200.0f, 300.0f, 400.0f, 500.0f, 600.0f, 800.0f, 1000.0f, 2000.0f, 3000.0f, 4000.0f, 5000.0f, 6000.0f, 8000.0f, 10000.0f, 20000.0f })
        {
            const bool big = f == 20.0f || f == 50.0f || f == 100.0f || f == 200.0f || f == 500.0f || f == 1000.0f || f == 2000.0f || f == 5000.0f || f == 10000.0f || f == 20000.0f;
            g.setColour (Colours::white.withAlpha (big ? 0.11f : 0.045f)); g.drawVerticalLine ((int) xOf (f), r.getY(), r.getBottom());
            if (big) { g.setColour (Colour (0xff9a968c)); g.drawText (f >= 1000.0f ? String ((int) (f / 1000.0f)) + " k" : String ((int) f), (int) xOf (f) - 20, (int) r.getBottom() + 3, 40, 13, Justification::centred); }
        }
        for (int db = -18; db <= 18; db += 6)
        {
            g.setColour (Colours::white.withAlpha (db == 0 ? 0.28f : 0.07f)); g.drawHorizontalLine ((int) yOfDb ((float) db), r.getX(), r.getRight());
            g.setColour (Colour (0xff9a968c)); g.drawText ((db > 0 ? "+" : "") + String (db), (int) r.getX() - 40, (int) yOfDb ((float) db) - 7, 34, 14, Justification::centredRight);
        }
        {   // widmo
            Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r.toNearestInt());
            auto pathOf = [this, r] (const std::vector<float>& v, bool close)
            {
                Path p; bool first = true;
                for (int i = 0; i < kBins; ++i) { const float x = r.getX() + r.getWidth() * (float) i / (float) (kBins - 1), y = ySpec (v[(size_t) i]); if (first) { p.startNewSubPath (x, y); first = false; } else p.lineTo (x, y); }
                if (close) { p.lineTo (r.getRight(), r.getBottom() + 2.0f); p.lineTo (r.getX(), r.getBottom() + 2.0f); p.closeSubPath(); }
                return p;
            };
            g.setGradientFill (ColourGradient (Colour (0xb0ff5a3c), 0, r.getY(), Colour (0x30801a10), 0, r.getBottom(), false)); g.fillPath (pathOf (smPost, true));
            g.setColour (Colour (0xffff7a5c)); g.strokePath (pathOf (smPost, false), PathStrokeType (1.4f));
            if (preBtn.getToggleState()) { g.setColour (Colour (0xffb8b8c0).withAlpha (0.75f)); g.strokePath (pathOf (smPre, false), PathStrokeType (1.1f)); }
            if (holdBtn.getToggleState()) { g.setColour (Colour (0xffffe060).withAlpha (0.8f)); g.strokePath (pathOf (peak, false), PathStrokeType (1.0f)); }
            // krzywa korektora
            Path c; const double sr = tapPost.sampleRate.load();
            for (int i = 0; i <= 300; ++i)
            {
                const float f = kMinF * std::pow (kMaxF / kMinF, (float) i / 300.0f), db = (float) Decibels::gainToDecibels (eq.magnitude (sr, jmin ((double) f, sr * 0.49)), -60.0);
                const float x = xOf (f), y = yOfDb (db); if (i == 0) c.startNewSubPath (x, y); else c.lineTo (x, y);
            }
            Path fill (c); fill.lineTo (r.getRight(), yOfDb (0.0f)); fill.lineTo (r.getX(), yOfDb (0.0f)); fill.closeSubPath();
            const bool en = eq.enabled.load();
            g.setColour (Colours::white.withAlpha (en ? 0.10f : 0.03f)); g.fillPath (fill);
            g.setColour (Colours::white.withAlpha (en ? 0.95f : 0.35f)); g.strokePath (c, PathStrokeType (2.2f));
        }
        for (int i = 0; i < elt::kEqBands; ++i)                                                                           // punkty pasm
        {
            const auto pt = nodePos (i); const bool on = eq.band[i].on.load() && eq.enabled.load(); const float rad = i == sel ? 12.0f : 10.0f;
            g.setColour (Colours::black.withAlpha (0.5f)); g.fillEllipse (pt.x - rad + 1.5f, pt.y - rad + 2.5f, 2 * rad, 2 * rad);
            g.setColour (on ? bandColour (i) : Colour (0xff55555a)); g.fillEllipse (pt.x - rad, pt.y - rad, 2 * rad, 2 * rad);
            g.setColour (Colours::white.withAlpha (i == sel ? 1.0f : 0.5f)); g.drawEllipse (pt.x - rad, pt.y - rad, 2 * rad, 2 * rad, i == sel ? 2.0f : 1.0f);
            g.setColour (Colour (0xff101012)); g.setFont (Font (FontOptions (12.0f, Font::bold))); g.drawText (String (i + 1), (int) (pt.x - rad), (int) (pt.y - rad), (int) (2 * rad), (int) (2 * rad), Justification::centred);
        }
        auto foot = getLocalBounds().removeFromBottom (36).reduced (12, 2);
        g.setFont (Font (FontOptions (13.0f, Font::bold)));
        if (sel >= 0)
        {
            auto& b = eq.band[sel]; static const char* tn[3] = { "dzwon", "półka dolna", "półka górna" }; const float f = b.freq.load(), gn = b.gain.load();
            g.setColour (bandColour (sel));
            g.drawText (eltlang::tr ("Pasmo ") + String (sel + 1) + eltlang::tr (" (") + eltlang::tr (tn[jlimit (0, 2, b.type.load())]) + "):  " + (f >= 1000.0f ? String (f / 1000.0f, 2) + " kHz" : String ((int) f) + " Hz")
                        + "   " + (gn >= 0 ? "+" : "") + String (gn, 1) + " dB   " + eltlang::tr ("szerokość Q ") + String (b.q.load(), 2) + (b.on.load() ? "" : eltlang::tr ("   [wyłączone]")), foot.removeFromTop (17), Justification::centredLeft);
        }
        else foot.removeFromTop (17);
        g.setColour (Colour (0xff9a968c)); g.setFont (Font (FontOptions (11.5f)));
        g.drawText (eltlang::tr ("Złap punkt i przesuń: góra/dół = głośność pasma, lewo/prawo = częstotliwość.  Kółko myszy = szerokość.  Dwuklik = wyzeruj pasmo.  Prawy przycisk = rodzaj pasma / wyłącz."), foot, Justification::centredLeft);
    }
    Point<float> nodePos (int i) const { auto& b = eq.band[i]; return { xOf (b.freq.load()), yOfDb (b.gain.load()) }; }
    int nodeAt (Point<float> p) const { int best = -1; float bd = 16.0f; for (int i = 0; i < elt::kEqBands; ++i) { const float d = nodePos (i).getDistanceFrom (p); if (d < bd) { bd = d; best = i; } } return best; }
    void mouseDown (const MouseEvent& e) override
    {
        sel = nodeAt (e.position); drag = sel;
        if (sel >= 0 && e.mods.isPopupMenu())
        {
            drag = -1; const int i = sel; auto& b = eq.band[i]; PopupMenu m;
            m.addItem (1, eltlang::tr ("Dzwon (podbij / wytnij wokół częstotliwości)"), true, b.type.load() == elt::eqPeak);
            m.addItem (2, eltlang::tr ("Półka dolna (wszystko poniżej)"), true, b.type.load() == elt::eqLowShelf);
            m.addItem (3, eltlang::tr ("Półka górna (wszystko powyżej)"), true, b.type.load() == elt::eqHighShelf);
            m.addSeparator(); m.addItem (4, eltlang::tr ("Pasmo włączone"), true, b.on.load()); m.addItem (5, eltlang::tr ("Wyzeruj to pasmo"));
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [this, i] (int res)
            {
                auto& bb = eq.band[i];
                if (res >= 1 && res <= 3) { bb.type = res - 1; if (res != 1) bb.q = jmin (bb.q.load(), 1.2f); } else if (res == 4) bb.on = ! bb.on.load(); else if (res == 5) eq.resetBand (i);
                if (res != 0) { ++eq.version; repaint(); }
            });
        }
        repaint();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (drag < 0) return; auto& b = eq.band[drag];
        b.freq = jlimit (20.0f, 20000.0f, fOf (e.position.x)); float gdb = dbOfY (e.position.y); if (std::abs (gdb) < 0.4f && ! e.mods.isShiftDown()) gdb = 0.0f; b.gain = gdb; ++eq.version; repaint();
    }
    void mouseUp (const MouseEvent&) override { drag = -1; }
    void mouseDoubleClick (const MouseEvent& e) override { const int i = nodeAt (e.position); if (i >= 0) { eq.band[i].gain = 0.0f; ++eq.version; repaint(); } }
    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override
    {
        const int i = nodeAt (e.position) >= 0 ? nodeAt (e.position) : sel; if (i < 0) return;
        auto& b = eq.band[i]; b.q = jlimit (0.3f, 8.0f, b.q.load() * std::pow (1.6f, w.deltaY * 2.5f)); sel = i; ++eq.version; repaint();
    }
    // jedna klatka analizy (wolane z timera; w testach recznie)
    void analyse()
    {
        const double sr = tapPost.sampleRate.load();
        auto run = [this, sr] (const elt::SpectrumTap& tap, std::vector<float>& sm, bool isPost)
        {
            std::vector<float> d ((size_t) (2 * kFft), 0.0f); tap.latest (d.data(), kFft);
            for (int i = 0; i < kFft; ++i) d[(size_t) i] *= window[(size_t) i];
            fft.performFrequencyOnlyForwardTransform (d.data());
            for (int i = 0; i < kBins; ++i)
            {
                // kazdy punkt wykresu = najglosniejszy prazek w swoim wycinku osi (log); +4.5 dB/okt. przechylu jak w analizatorach do miksu
                const float f0 = kMinF * std::pow (kMaxF / kMinF, ((float) i - 0.5f) / (float) (kBins - 1)), f1 = kMinF * std::pow (kMaxF / kMinF, ((float) i + 0.5f) / (float) (kBins - 1));
                const float b0 = f0 * (float) kFft / (float) sr, b1 = f1 * (float) kFft / (float) sr; float m = 0.0f;
                if (b1 - b0 < 1.0f) { const int k = jlimit (1, kFft / 2 - 2, (int) b0); const float t = jlimit (0.0f, 1.0f, 0.5f * (b0 + b1) - (float) k); m = d[(size_t) k] * (1.0f - t) + d[(size_t) (k + 1)] * t; }
                else for (int k = jmax (1, (int) b0); k <= jmin (kFft / 2 - 1, (int) b1); ++k) m = jmax (m, d[(size_t) k]);
                const float fc = std::sqrt (f0 * f1); float db = Decibels::gainToDecibels (m * 4.0f / (float) kFft, -120.0f) + 4.5f * std::log2 (jmax (20.0f, fc) / 1000.0f);
                auto& s = sm[(size_t) i]; s = db > s ? s + (db - s) * 0.6f : s + (db - s) * 0.12f;
                if (isPost) { auto& pk = peak[(size_t) i]; pk = jmax (pk - 0.05f, s); }
            }
        };
        run (tapPost, smPost, true); run (tapPre, smPre, false);
    }
private:
    void timerCallback() override { if (! isShowing()) return; analyse(); if (onBtn.getToggleState() != eq.enabled.load()) onBtn.setToggleState (eq.enabled.load(), dontSendNotification); repaint(); }
    static constexpr int kFft = 8192, kBins = 240;
    elt::PostEq& eq; elt::SpectrumTap& tapPre; elt::SpectrumTap& tapPost; dsp::FFT fft { 13 }; std::vector<float> window, smPost, smPre, peak;
    ToggleButton onBtn, preBtn, holdBtn; TextButton resetBtn; int sel = -1, drag = -1;
};

// Osobne okno (zawsze na wierzchu), ktore wtyczka / program otwiera przyciskiem "Korektor i analizator"
class EqWindow : public DocumentWindow
{
public:
    EqWindow (elt::PostEq& e, elt::SpectrumTap& pre, elt::SpectrumTap& post, LookAndFeel* lf)
        : DocumentWindow (eltlang::tr ("NAPIERDALATOR™ – Korektor i analizator widma"), Colour (0xff121214), DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true); auto* p = new EqPanel (e, pre, post); if (lf != nullptr) p->setLookAndFeel (lf);
        setContentOwned (p, true); setResizable (true, true); setResizeLimits (640, 360, 1800, 1100); setAlwaysOnTop (true);
    }
    ~EqWindow() override { if (auto* c = getContentComponent()) c->setLookAndFeel (nullptr); }
    void closeButtonPressed() override { setVisible (false); }
};
} // namespace elteq
