// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR - Eltron 100: okno "Pedalboard" - kostki przed i za wzmacniaczem, wlaczniki nozne, galki, kolejnosc, dodawanie i zdejmowanie kostek.
// Wspolne dla wtyczki i programu. (c) Ron Cyanide / FEKALIA DIABLA. Licencja: GNU GPL v3 + warunki dodatkowe (LICENSE, LICENCJA_WARUNKI_DODATKOWE.txt).
#pragma once
#include "EltronDSP.h"
#include "EltronLang.h"

namespace eltpedal
{
using namespace juce;
class PedalPanel : public Component, private Timer
{
public:
    std::function<void()> onGate, onEq, onSize;                 // klik w kostke "Bramka" / "Korektor" otwiera ich okna; onSize = deska zmienila rozmiar
    explicit PedalPanel (eltfx::Settings& ps) : s (ps)
    {
        for (int p = 0; p < eltfx::pdCount; ++p)
        {
            const bool eq = eltfx::kPedals[p].nKnobs > 6;
            for (int k = 0; k < eltfx::kPedals[p].nKnobs; ++k)
            {
                auto& sl = knob[p][k]; sl.setSliderStyle (eq ? Slider::LinearVertical : Slider::RotaryHorizontalVerticalDrag); sl.setTextBoxStyle (Slider::NoTextBox, false, 0, 0); sl.setRange (0.0, 10.0, 0.1);
                sl.setDoubleClickReturnValue (true, eltfx::kPedals[p].def[k]); sl.setPopupDisplayEnabled (true, true, nullptr); sl.setTooltip (eltlang::tr (eltfx::kPedals[p].hint));
                sl.onValueChange = [this, p, k] { if (! loading) s.set (p, k, (float) knob[p][k].getValue()); }; addChildComponent (sl);
            }
            if (eltfx::numTypes (p) > 0)
            {
                auto& cb = typeBox[p]; for (int t = 0; t < eltfx::numTypes (p); ++t) cb.addItem (eltlang::tr (eltfx::typeName (p, t)), t + 1);
                cb.setTooltip (eltlang::tr (p == eltfx::pdReverb ? "Rodzaj pogłosu: studio nagraniowe, płyta lat 70, sprężyna, hala, katedra, sala prób" : p == eltfx::pdDelay ? "Rodzaj echa: cyfrowe, taśmowe lat 70 albo krótki slapback"
                                               : p == eltfx::pdHarm ? "Interwał drugiego głosu" : "Liczba głowic taśmy"));
                cb.onChange = [this, p] { if (! loading) s.setType (p, typeBox[p].getSelectedId() - 1); }; addChildComponent (cb);
            }
        }
        resetBtn.setButtonText (eltlang::tr ("Wyłącz wszystkie")); resetBtn.onClick = [this] { for (int p = 0; p < eltfx::pdCount; ++p) s.setOn (p, false); repaint(); }; addAndMakeVisible (resetBtn);
        pull(); relayout(); startTimerHz (20);
    }
    static constexpr int W = 128, H = 240, GAP = 10, X0 = 16, COLS = 6, TOP = 72, SEC = 26;
    struct Slot { int kind; int pedal; juce::Rectangle<int> r; };          // kind: 0 kostka, 1 bramka, 2 wzmacniacz, 3 korektor, 4 "dodaj" przed, 5 "dodaj" za
    const std::vector<Slot>& slots() const { return sl; }
    int sectionY (int i) const { return secY[i]; }
    void paint (Graphics& g) override
    {
        g.setGradientFill (ColourGradient (Colour (0xff1c1c20), 0, 0, Colour (0xff0e0e11), 0, (float) getHeight(), false)); g.fillAll();
        g.setColour (Colour (0x0cffffff)); for (int y = 0; y < getHeight(); y += 4) g.drawHorizontalLine (y, 0.0f, (float) getWidth());
        g.setColour (Colour (0xfff2efe6)); g.setFont (Font (FontOptions (17.0f, Font::bold))); g.drawText ("PEDALBOARD", X0, 8, 200, 24, Justification::centredLeft);
        g.setColour (Colour (0xffa8a49a)); g.setFont (Font (FontOptions (11.5f)));
        g.drawText (eltlang::tr ("Stopa = włącz / wyłącz.  Strzałki = kolejność.  × = zdejmij z deski.  + = dołóż kostkę.  Dwuklik na gałce = wartość domyślna."), X0, 34, getWidth() - 2 * X0, 16, Justification::centredLeft);
        g.setFont (Font (FontOptions (11.0f, Font::bold))); g.setColour (Colour (0xffe8a040));
        g.drawText (eltlang::tr ("GITARA  →  PRZED WZMACNIACZEM"), X0, secY[0] - 16, 400, 12, Justification::centredLeft); g.drawText (eltlang::tr ("ZA WZMACNIACZEM  →  WYJŚCIE"), X0, secY[1] - 16, 400, 12, Justification::centredLeft);
        for (size_t n = 0; n < sl.size(); ++n)
        {
            const auto& e = sl[n]; const auto r = e.r.toFloat();
            if (n > 0 && sl[n - 1].r.getY() == e.r.getY()) { g.setColour (Colour (0xff050505)); g.drawLine ((float) sl[n - 1].r.getRight(), r.getY() + 60.0f, r.getX(), r.getY() + 60.0f, 4.0f); }          // kabel
            if (e.kind >= 4)
            {
                g.setColour (Colour (0x30ffffff)); g.drawRoundedRectangle (r.reduced (2.0f), 10.0f, 1.5f); g.setColour (Colour (0xffe8a040)); g.setFont (Font (FontOptions (46.0f, Font::bold))); g.drawText ("+", e.r.withTrimmedBottom (50), Justification::centred);
                g.setFont (Font (FontOptions (12.0f, Font::bold))); g.setColour (Colour (0xffd8d4c8)); g.drawFittedText (eltlang::tr ("Dołóż kostkę"), e.r.withTrimmedTop (140).withHeight (40).reduced (6, 0), Justification::centred, 2); continue;
            }
            const bool fixed = e.kind != 0; const bool on = fixed ? true : s.on[e.pedal].load();
            const Colour body = e.kind == 2 ? Colour (0xff1a1a1c) : (fixed ? Colour (0xff4a4d57) : Colour (eltfx::kPedals[e.pedal].colour)).withMultipliedBrightness (on ? 1.0f : 0.5f);
            const Colour ink = body.getPerceivedBrightness() > 0.6f ? Colour (0xff141414) : Colours::white;
            g.setColour (Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (3.0f, 4.0f), 10.0f);
            g.setGradientFill (ColourGradient (body.brighter (0.15f), r.getX(), r.getY(), body.darker (0.4f), r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, 10.0f);
            g.setColour (Colours::white.withAlpha (0.25f)); g.drawRoundedRectangle (r.reduced (1.0f), 10.0f, 1.5f);
            const String title = e.kind == 1 ? eltlang::tr ("BRAMKA") : e.kind == 2 ? eltlang::tr ("WZMACNIACZ") : e.kind == 3 ? eltlang::tr ("KOREKTOR") : eltlang::tr (eltfx::kPedals[e.pedal].name);
            g.setColour (ink); g.setFont (Font (FontOptions (13.0f, Font::bold))); g.drawFittedText (title, e.r.withTrimmedTop (23).withHeight (20).reduced (4, 0), Justification::centred, 1, 0.7f);
            if (fixed)
            {
                g.setFont (Font (FontOptions (11.0f))); g.setColour (Colours::white.withAlpha (0.75f));
                g.drawFittedText (e.kind == 1 ? eltlang::tr ("Bramka szumów.\nKliknij, żeby otworzyć ustawienia.") : e.kind == 3 ? eltlang::tr ("Korektor i analizator.\nKliknij, żeby otworzyć.") : eltlang::tr ("Głowa, kolumna i mikrofony z głównego okna."), e.r.reduced (10, 0).withTrimmedTop (56).withHeight (90), Justification::centredTop, 6);
                continue;
            }
            const auto& d = eltfx::kPedals[e.pedal];
            if (e.pedal != eltfx::pdLimiter)
            {
                g.setFont (Font (FontOptions (14.0f, Font::bold))); g.setColour (ink.withAlpha (0.9f));
                g.drawText (juce::CharPointer_UTF8 ("\xe2\x97\x80"), e.r.withHeight (22).withWidth (24).translated (4, 3), Justification::centred); g.drawText (juce::CharPointer_UTF8 ("\xe2\x96\xb6"), e.r.withHeight (22).withWidth (24).translated (W - 28, 3), Justification::centred);
                g.setFont (Font (FontOptions (15.0f, Font::bold))); g.setColour (ink.withAlpha (0.7f)); g.drawText (juce::CharPointer_UTF8 ("\xc3\x97"), e.r.withHeight (22).withWidth (24).translated (W / 2 - 12, 2), Justification::centred);
            }
            const bool eq = d.nKnobs > 6; g.setFont (Font (FontOptions (eq ? 6.8f : (d.nKnobs >= 4 ? 8.5f : 9.5f), Font::bold))); g.setColour (ink.withAlpha (0.9f));
            for (int k = 0; k < d.nKnobs; ++k) { const auto kb = knob[e.pedal][k].getBounds(); g.drawText (upper (eltlang::tr (d.knob[k])), kb.getX() - 14, kb.getBottom() - (eq ? 0 : 4), kb.getWidth() + 28, 11, Justification::centred); }
            const float lx = r.getCentreX(), ly = r.getBottom() - 64.0f; g.setColour (on ? Colour (0xffff3030) : Colour (0xff3a1010)); g.fillEllipse (lx - 5.0f, ly - 5.0f, 10.0f, 10.0f);              // LED
            if (on) { g.setColour (Colour (0x40ff3030)); g.fillEllipse (lx - 10.0f, ly - 10.0f, 20.0f, 20.0f); }
            g.setGradientFill (ColourGradient (Colour (0xffd8d8d8), lx - 14.0f, r.getBottom() - 50.0f, Colour (0xff6c6c6c), lx + 14.0f, r.getBottom() - 16.0f, false));
            g.fillEllipse (lx - 17.0f, r.getBottom() - 52.0f, 34.0f, 34.0f); g.setColour (Colours::black.withAlpha (0.6f)); g.drawEllipse (lx - 17.0f, r.getBottom() - 52.0f, 34.0f, 34.0f, 1.5f);  // przelacznik nozny
            if (e.pedal == eltfx::pdLimiter && on) { const float gr = shownGr; g.setColour (Colours::white); g.setFont (Font (FontOptions (10.5f, Font::bold))); g.drawText (gr < -0.3f ? eltlang::tr ("tłumi ") + String (gr, 1) + " dB" : eltlang::tr ("nie tłumi"), e.r.withTrimmedTop (H - 14).withHeight (12), Justification::centred); }
        }
    }
    void resized() override { resetBtn.setBounds (getWidth() - 176, 8, 160, 24); }
    void mouseDown (const MouseEvent& ev) override
    {
        for (const auto& e : sl)
        {
            if (! e.r.contains (ev.getPosition())) continue; const auto p = ev.getPosition() - e.r.getPosition();
            if (e.kind == 1) { if (onGate) onGate(); return; } if (e.kind == 3) { if (onEq) onEq(); return; } if (e.kind == 2) return;
            if (e.kind >= 4) { showAddMenu (e.kind == 4, e.r); return; }
            if (p.y < 26 && e.pedal != eltfx::pdLimiter)
            {
                if (p.x < 30) s.move (e.pedal, -1); else if (p.x > W - 30) s.move (e.pedal, 1); else if (std::abs (p.x - W / 2) < 16) s.setPlaced (e.pedal, false);
                relayout(); return;
            }
            if (p.y > H - 84) { s.setOn (e.pedal, ! s.on[e.pedal].load()); repaint(); return; }
        }
    }
    void addPedal (int id) { s.setPlaced (id, true); s.setOn (id, true); relayout(); }
    void refresh() { pull(); relayout(); }
    static String upper (String t) { t = t.toUpperCase(); const char* lo[] = { "ą", "ć", "ę", "ł", "ń", "ó", "ś", "ź", "ż" }; const char* up[] = { "Ą", "Ć", "Ę", "Ł", "Ń", "Ó", "Ś", "Ź", "Ż" };
                                    for (int i = 0; i < 9; ++i) t = t.replace (String::fromUTF8 (lo[i]), String::fromUTF8 (up[i])); return t; }
private:
    void showAddMenu (bool pre, juce::Rectangle<int> at)
    {
        PopupMenu m; m.addSectionHeader (eltlang::tr (pre ? "Kostki przed wzmacniacz" : "Kostki za wzmacniacz"));
        for (int i = 0; i < eltfx::pdCount; ++i) if (i != eltfx::pdLimiter && eltfx::kPedals[i].pre == pre && ! s.placed[i].load()) m.addItem (i + 1, eltlang::tr (eltfx::kPedals[i].name) + String::fromUTF8 ("  –  ") + eltlang::tr (eltfx::kPedals[i].hint));
        Component::SafePointer<PedalPanel> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (at)), [safe] (int r) { if (safe != nullptr && r > 0) safe->addPedal (r - 1); });
    }
    void relayout()
    {
        sl.clear(); int col = 0, y = TOP + 18; secY[0] = y;
        auto put = [&] (int kind, int pedal) { if (col >= COLS) { col = 0; y += H + GAP + 6; } sl.push_back ({ kind, pedal, juce::Rectangle<int> (X0 + col * (W + GAP), y, W, H) }); ++col; };
        bool morePre = false, morePost = false;
        put (1, -1); for (int i = 0; i < eltfx::kNumPre; ++i) { const int id = s.orderPre[i].load(); if (s.placed[id].load()) put (0, id); else morePre = true; } if (morePre) put (4, -1); put (2, -1);
        col = 0; y += H + SEC + 14; secY[1] = y;
        for (int i = 0; i < eltfx::kNumPost; ++i) { const int id = s.orderPost[i].load(); if (s.placed[id].load()) put (0, id); else morePost = true; } if (morePost) put (5, -1); put (3, -1); put (0, eltfx::pdLimiter);
        for (int p = 0; p < eltfx::pdCount; ++p) { for (int k = 0; k < eltfx::kPedals[p].nKnobs; ++k) knob[p][k].setVisible (false); typeBox[p].setVisible (false); }
        for (const auto& e : sl) if (e.kind == 0)
        {
            const auto& d = eltfx::kPedals[e.pedal]; const bool ty = eltfx::numTypes (e.pedal) > 0; const int x = e.r.getX(), y0 = e.r.getY();
            for (int k = 0; k < d.nKnobs; ++k)
            {
                juce::Rectangle<int> b;
                if (d.nKnobs > 6) b = { x + 7 + k * 14, y0 + 48, 16, 84 };
                else if (d.nKnobs > 4) b = { x + 4 + (k % 3) * 41, y0 + 44 + (k / 3) * 52, 38, 38 };
                else if (d.nKnobs == 4 && ty) b = { x + 18 + (k % 2) * 56, y0 + 42 + (k / 2) * 45, 36, 36 };
                else if (d.nKnobs == 4) b = { x + 14 + (k % 2) * 56, y0 + 46 + (k / 2) * 52, 44, 44 };
                else if (d.nKnobs == 3) b = { x + 3 + k * 41, y0 + (ty ? 50 : 62) + (k == 1 ? (ty ? 28 : 26) : 0), 40, 40 };
                else b = { x + 14 + k * 56, y0 + 64, 44, 44 };
                knob[e.pedal][k].setBounds (b); knob[e.pedal][k].setVisible (true);
            }
            if (ty) { typeBox[e.pedal].setBounds (x + 5, y0 + 132, W - 10, 20); typeBox[e.pedal].setVisible (true); }
        }
        const int w = 2 * X0 + COLS * (W + GAP) - GAP, h = y + H + 16; if (w != getWidth() || h != getHeight()) { setSize (w, h); if (onSize) onSize(); }
        repaint();
    }
    void pull()
    {
        loading = true; seen = s.version.load();
        for (int p = 0; p < eltfx::pdCount; ++p) { for (int k = 0; k < eltfx::kPedals[p].nKnobs; ++k) knob[p][k].setValue (s.v[p][k].load(), dontSendNotification); if (eltfx::numTypes (p) > 0) typeBox[p].setSelectedId (s.type[p].load() + 1, dontSendNotification); }
        loading = false;
    }
    void timerCallback() override
    {
        if (! isShowing()) return; if (s.version.load() != seen) { pull(); relayout(); }
        const float gr = s.limGr.load(); if (std::abs (gr - shownGr) > 0.05f) { shownGr = gr; repaint(); }
    }
    eltfx::Settings& s; Slider knob[eltfx::pdCount][eltfx::kMaxKnobs]; ComboBox typeBox[eltfx::pdCount]; TextButton resetBtn; bool loading = false; int seen = -1, secY[2] { 0, 0 }; float shownGr = 0.0f; std::vector<Slot> sl;
};

class PedalWindow : public DocumentWindow
{
public:
    PedalWindow (eltfx::Settings& ps, std::function<void()> openGate, std::function<void()> openEq, LookAndFeel* lf)
        : DocumentWindow (String ("NAPIERDALATOR") + String::fromUTF8 ("\xe2\x84\xa2 \xe2\x80\x93 Pedalboard"), Colour (0xff121214), DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true); panel = new PedalPanel (ps); panel->onGate = std::move (openGate); panel->onEq = std::move (openEq); if (lf != nullptr) panel->setLookAndFeel (lf);
        view.setViewedComponent (panel, true); view.setScrollBarsShown (true, false); view.setScrollBarThickness (12); fit();
        setContentNonOwned (&view, true); setResizable (false, false); setAlwaysOnTop (true);
        panel->onSize = [this] { fit(); setContentComponentSize (view.getWidth(), view.getHeight()); };
    }
    ~PedalWindow() override { panel->onSize = nullptr; panel->setLookAndFeel (nullptr); clearContentComponent(); }
    void closeButtonPressed() override { setVisible (false); }
private:
    void fit()
    {
        int maxH = 700; if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay()) maxH = jmax (420, d->userArea.getHeight() - 90);
        const int h = jmin (panel->getHeight(), maxH); view.setSize (panel->getWidth() + (h < panel->getHeight() ? 12 : 0), h);
    }
    Viewport view; PedalPanel* panel = nullptr;
};
} // namespace eltpedal
