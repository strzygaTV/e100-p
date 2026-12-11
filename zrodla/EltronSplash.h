// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRON 100 - ekran powitalny (styl kserowanego zina z lat 90.). Pokazuje sie raz po uruchomieniu, znika po 5 s albo po kliknieciu.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "EltronSplashGfx.h"

namespace eltsplash
{
using namespace juce;
class Splash : public Component, private Timer
{
public:
    explicit Splash (const String& versionText) : version (versionText) { img = ImageCache::getFromMemory (eltsplashgfx::splashJpg, eltsplashgfx::splashJpgSize); setAlwaysOnTop (true); setInterceptsMouseClicks (true, false); startTimerHz (30); }
    static bool& shownOnce() { static bool s = false; return s; }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff04060e).withAlpha (0.88f * alpha)); if (! img.isValid()) return;
        const float sc = jmin (1.0f, (float) (getWidth() - 24) / (float) img.getWidth(), (float) (getHeight() - 24) / (float) img.getHeight());
        const Rectangle<float> r = Rectangle<float> (0, 0, img.getWidth() * sc, img.getHeight() * sc).withCentre (getLocalBounds().toFloat().getCentre());
        g.setOpacity (alpha); g.drawImage (img, r); g.setColour (Colour (0xff2f7df6).withAlpha (alpha)); g.drawRect (r, 2.0f);
        g.setColour (Colour (0xffc4d6f0).withAlpha (alpha)); g.setFont (Font (FontOptions (Font::getDefaultMonospacedFontName(), 13.0f * sc, Font::bold)));
        g.drawText (version, Rectangle<float> (r.getX() + 373.0f * sc, r.getY() + 372.0f * sc, 300.0f * sc, 18.0f * sc), Justification::centredLeft);
    }
    void mouseDown (const MouseEvent&) override { if (t0 != 0) t0 = jmin (t0, Time::getMillisecondCounter() - (uint32) holdMs); }
    static constexpr int holdMs = 5000, fadeMs = 500;                          // pelne 5 sekund liczone od chwili, gdy ekran naprawde pojawil sie na monitorze
private:
    void timerCallback() override
    {
        if (! isShowing()) return; if (t0 == 0) { if (++seen < 3) return; t0 = Time::getMillisecondCounter(); }
        const int el = (int) (Time::getMillisecondCounter() - t0);
        if (el > holdMs) { alpha = jmax (0.0f, 1.0f - (float) (el - holdMs) / (float) fadeMs); repaint(); }
        if (alpha <= 0.0f) { stopTimer(); setVisible (false); if (auto* p = getParentComponent()) p->removeChildComponent (this); }
    }
    Image img; String version; uint32 t0 = 0; int seen = 0; float alpha = 1.0f;
};

// Portret autora (wycinek z ekranu powitalnego) - do okien "O wtyczce / prawa", zgloszenia bledu itd.
class Portrait : public Component
{
public:
    Portrait() { img = ImageCache::getFromMemory (eltsplashgfx::splashJpg, eltsplashgfx::splashJpgSize); setInterceptsMouseClicks (false, false); }
    static constexpr int srcX = 22, srcY = 6, srcW = 332, srcH = 428;
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat(); g.setColour (Colour (0xff04060e)); g.fillRect (r); if (! img.isValid()) return;
        const float sc = jmin (r.getWidth() / (float) srcW, r.getHeight() / (float) srcH);
        const Rectangle<float> d = Rectangle<float> (0, 0, srcW * sc, srcH * sc).withCentre (r.getCentre());
        g.drawImage (img, (int) d.getX(), (int) d.getY(), (int) d.getWidth(), (int) d.getHeight(), srcX, srcY, srcW, srcH);
        g.setColour (Colour (0xff2f7df6)); g.drawRect (d, 2.0f);
    }
private:
    Image img;
};

// Okno "O wtyczce / prawa": portret autora po lewej, tekst po prawej.
class AboutPanel : public Component
{
public:
    AboutPanel (const String& text, const String& author)
    {
        addAndMakeVisible (portrait); addAndMakeVisible (box); addAndMakeVisible (name);
        name.setText (author, dontSendNotification); name.setJustificationType (Justification::centred); name.setColour (Label::textColourId, Colour (0xffc4d6f0)); name.setFont (Font (FontOptions (13.0f, Font::bold)));
        box.setMultiLine (true, true); box.setReadOnly (true); box.setScrollbarsShown (true); box.setCaretVisible (false); box.setFont (Font (FontOptions (13.5f)));
        box.setColour (TextEditor::backgroundColourId, Colour (0xff0a1020)); box.setColour (TextEditor::textColourId, Colour (0xffdfe6f4)); box.setColour (TextEditor::outlineColourId, Colour (0xff1a3f8a));
        box.setText (text, false); setSize (760, 470);
    }
    void paint (Graphics& g) override { g.fillAll (Colour (0xff04060e)); }
    void resized() override { auto r = getLocalBounds().reduced (12); auto l = r.removeFromLeft (270); name.setBounds (l.removeFromBottom (40)); portrait.setBounds (l); r.removeFromLeft (12); box.setBounds (r); }
    static void show (const String& title, const String& text, const String& author, Component* parent)
    {
        DialogWindow::LaunchOptions o; o.content.setOwned (new AboutPanel (text, author)); o.dialogTitle = title; o.dialogBackgroundColour = Colour (0xff04060e);
        o.componentToCentreAround = parent; o.escapeKeyTriggersCloseButton = true; o.useNativeTitleBar = true; o.resizable = false; o.launchAsync();
    }
private:
    Portrait portrait; TextEditor box; Label name;
};
} // namespace eltsplash
