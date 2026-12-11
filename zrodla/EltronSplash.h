// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRON 100 - ekran powitalny (styl kserowanego zina z lat 90.). Pokazuje sie raz po uruchomieniu, znika po 3 s albo po kliknieciu.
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
    void mouseDown (const MouseEvent&) override { ticks = jmax (ticks, holdTicks); }
private:
    void timerCallback() override
    {
        ++ticks; if (ticks > holdTicks) { alpha = jmax (0.0f, 1.0f - (float) (ticks - holdTicks) / 12.0f); repaint(); }
        if (alpha <= 0.0f) { stopTimer(); setVisible (false); if (auto* p = getParentComponent()) p->removeChildComponent (this); }
    }
    Image img; String version; int ticks = 0; const int holdTicks = 90; float alpha = 1.0f;
};
} // namespace eltsplash
