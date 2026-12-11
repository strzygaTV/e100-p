// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - okno automatu perkusyjnego: start/stop, tempo, zestaw, siatka krokow do programowania rytmu, plik MIDI, wlasna wtyczka VST3.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "EltronusDrums.h"
#include "EltronusLang.h"

namespace eltdrumui
{
using namespace juce;
static const Colour cBg (0xff070a14), cPanel (0xff0e1528), cLine (0xff24365e), cText (0xffd6e4ff), cDim (0xff7f93bd), cBlue (0xff2f7df6), cSoft (0xff2b5a9e), cAcc (0xffb9dcff), cBar (0xff18264a), cCell (0xff111b33);

// Siatka: 15 wierszy (elementy zestawu) x 16 krokow na takt. Klik: wlacz / akcent / cicho / wylacz. Prawy klik: wylacz. Klik w nazwe: odsluch.
class Grid : public Component
{
public:
    explicit Grid (eltdrums::Machine& mm) : m (mm) { setSize (kName + 64 * 15 + 8, kTop + eltdrums::kPieces * kRow + 6); }
    static constexpr int kName = 118, kRow = 22, kTop = 20;
    int cellW() const { return (getWidth() - kName - 8) / m.totalSteps(); }
    void paint (Graphics& g) override
    {
        g.fillAll (cPanel); const int n = m.totalSteps(), cw = cellW(); const int cur = m.curStep.load(); const bool gridMode = m.mode.load() == eltdrums::modeGrid;
        g.setFont (Font (FontOptions (10.0f)));
        for (int st = 0; st < n; ++st) if (st % 4 == 0) { g.setColour (st % 16 == 0 ? cText : cDim); g.drawText (String (st / 16 + 1) + "." + String ((st % 16) / 4 + 1), kName + st * cw, 2, cw * 4, 14, Justification::centredLeft); }
        for (int p = 0; p < eltdrums::kPieces; ++p)
        {
            const int y = kTop + p * kRow; g.setColour (hot == p ? cBlue.withAlpha (0.35f) : cBar.withAlpha (p % 2 ? 0.5f : 0.9f)); g.fillRect (2, y, kName - 6, kRow - 2);
            g.setColour (cText); g.setFont (Font (FontOptions (11.0f, Font::bold))); g.drawText (eltlang::tr (nd::kShort[p]), 8, y, kName - 12, kRow - 2, Justification::centredLeft);
            for (int st = 0; st < n; ++st)
            {
                const Rectangle<int> r (kName + st * cw + 1, y + 1, cw - 2, kRow - 4); const int lv = m.step (p, st);
                g.setColour (lv == 3 ? cAcc : lv == 2 ? cBlue : lv == 1 ? cSoft : (st % 16 < 4 || (st % 16 >= 8 && st % 16 < 12) ? cBar : cCell)); g.fillRoundedRectangle (r.toFloat(), 3.0f);
                if (gridMode && st == cur) { g.setColour (Colours::white.withAlpha (0.55f)); g.drawRoundedRectangle (r.toFloat(), 3.0f, 1.5f); }
            }
        }
        if (! gridMode) { g.setColour (cBg.withAlpha (0.72f)); g.fillRect (kName, kTop, getWidth() - kName, getHeight() - kTop); g.setColour (cText); g.setFont (Font (FontOptions (14.0f, Font::bold)));
                          g.drawFittedText (eltlang::tr ("Gra plik MIDI. Żeby programować rytm krok po kroku, wybierz „Siatka” albo kliknij „MIDI → siatka”."), kName + 20, kTop, getWidth() - kName - 40, getHeight() - kTop, Justification::centred, 3); }
    }
    void mouseDown (const MouseEvent& e) override
    {
        const int p = (e.y - kTop) / kRow; if (e.y < kTop || p < 0 || p >= eltdrums::kPieces) return;
        if (e.x < kName) { m.audition (p); hot = p; repaint(); return; }
        if (m.mode.load() != eltdrums::modeGrid) return;
        const int st = (e.x - kName) / jmax (1, cellW()); if (st < 0 || st >= m.totalSteps()) return;
        const int lv = m.step (p, st); static const int next[4] = { 2, 0, 3, 1 };                        // wylaczony -> normalnie -> akcent -> cicho -> wylaczony
        paintLevel = e.mods.isPopupMenu() ? 0 : next[lv]; m.setStep (p, st, paintLevel); if (paintLevel > 0) m.audition (p, eltdrums::kVel[paintLevel]); lastP = p; lastS = st; repaint();
    }
    void mouseDrag (const MouseEvent& e) override                                                       // przeciaganie maluje ten sam poziom w wierszu
    {
        if (m.mode.load() != eltdrums::modeGrid || e.x < kName || lastP < 0) return; const int st = (e.x - kName) / jmax (1, cellW());
        if (st < 0 || st >= m.totalSteps() || st == lastS) return; lastS = st; m.setStep (lastP, st, paintLevel); repaint();
    }
    void mouseUp (const MouseEvent&) override { lastP = -1; hot = -1; repaint(); }
private:
    eltdrums::Machine& m; int hot = -1, lastP = -1, lastS = -1, paintLevel = 2;
};

class DrumPanel : public Component, private Timer
{
public:
    DrumPanel (eltdrums::Machine& mm, bool standaloneApp) : m (mm), grid (mm), standalone (standaloneApp)
    {
        auto lab = [this] (Label& l, const char* t) { l.setText (eltlang::tr (t), dontSendNotification); l.setColour (Label::textColourId, cDim); l.setFont (Font (FontOptions (11.0f, Font::bold))); addAndMakeVisible (l); };
        auto sld = [this] (Slider& s, double lo, double hi, double stp, const char* suffix) { s.setSliderStyle (Slider::LinearHorizontal); s.setTextBoxStyle (Slider::TextBoxRight, false, 58, 20); s.setRange (lo, hi, stp); s.setTextValueSuffix (suffix);
            s.setColour (Slider::trackColourId, cBlue); s.setColour (Slider::thumbColourId, cAcc); s.setColour (Slider::backgroundColourId, cBar); s.setColour (Slider::textBoxTextColourId, cText); s.setColour (Slider::textBoxOutlineColourId, cLine); addAndMakeVisible (s); };
        auto btn = [this] (TextButton& b, const char* t) { b.setButtonText (eltlang::tr (t)); b.setColour (TextButton::buttonColourId, cBar); b.setColour (TextButton::buttonOnColourId, cBlue); b.setColour (TextButton::textColourOffId, cText); b.setColour (TextButton::textColourOnId, Colours::white); addAndMakeVisible (b); };
        auto box = [this] (ComboBox& c) { c.setColour (ComboBox::backgroundColourId, cBar); c.setColour (ComboBox::textColourId, cText); c.setColour (ComboBox::outlineColourId, cLine); c.setColour (ComboBox::arrowColourId, cAcc); addAndMakeVisible (c); };

        btn (onBtn, "Automat włączony"); onBtn.setClickingTogglesState (true); onBtn.onClick = [this] { m.on = onBtn.getToggleState(); if (! m.on.load()) m.playing = false; ++m.version; };
        btn (playBtn, "START"); playBtn.onClick = [this] { if (! m.on.load()) { m.on = true; } m.playing = ! m.playing.load(); ++m.version; };
        btn (syncBtn, "Tempo z programu muzycznego"); syncBtn.setClickingTogglesState (true); syncBtn.onClick = [this] { m.sync = syncBtn.getToggleState(); ++m.version; };
        syncBtn.setTooltip (eltlang::tr ("Włączone: automat gra razem z programem muzycznym, w jego tempie (start i stop tam). Wyłączone: własne tempo i przycisk START."));
        lab (bpmL, "TEMPO"); sld (bpmS, 40, 300, 1, " BPM"); bpmS.onValueChange = [this] { m.bpm = (float) bpmS.getValue(); };
        lab (volL, "GŁOŚNOŚĆ"); sld (volS, 0, 150, 1, " %"); volS.onValueChange = [this] { m.vol = (float) volS.getValue() / 100.0f; };
        lab (roomL, "POGŁOS POKOJU"); sld (roomS, 0, 100, 1, " %"); roomS.onValueChange = [this] { m.roomMix = (float) roomS.getValue() / 100.0f; m.roomOn = roomS.getValue() > 0.5; };
        lab (swingL, "SWING"); sld (swingS, 0, 60, 1, " %"); swingS.onValueChange = [this] { m.swing = (float) swingS.getValue() / 100.0f; };
        lab (humL, "LUDZKA RĘKA"); sld (humS, 0, 100, 1, " %"); humS.onValueChange = [this] { m.humanize = (float) humS.getValue() / 100.0f; };
        humS.setTooltip (eltlang::tr ("Drobne różnice siły uderzeń, żeby automat nie brzmiał jak maszyna"));

        lab (srcL, "DŹWIĘK"); box (srcBox); srcBox.addItem (eltlang::tr ("Wbudowane bębny"), 1); srcBox.addItem (eltlang::tr ("Własna wtyczka VST3"), 2);
        srcBox.onChange = [this] { const int s = srcBox.getSelectedId() - 1; if (s == eltdrums::srcPlugin && ! m.hasPlugin()) { choosePlugin(); return; } m.source = s; ++m.version; };
        lab (kitL, "ZESTAW"); box (kitBox); for (int i = 0; i < nd::kNumKits; ++i) kitBox.addItem (eltlang::tr (nd::kKits[i].name), i + 1); kitBox.onChange = [this] { m.kit = kitBox.getSelectedId() - 1; ++m.version; };
        btn (plugBtn, "Wybierz wtyczkę VST3…"); plugBtn.onClick = [this] { choosePlugin(); };
        btn (plugEdBtn, "Okno wtyczki"); plugEdBtn.onClick = [this] { m.showPluginEditor (this); };
        plugL.setColour (Label::textColourId, cText); plugL.setFont (Font (FontOptions (11.5f))); plugL.setMinimumHorizontalScale (0.6f); addAndMakeVisible (plugL);

        lab (modeL, "RYTM"); box (modeBox); modeBox.addItem (eltlang::tr ("Siatka (programowanie)"), 1); modeBox.addItem (eltlang::tr ("Plik MIDI"), 2);
        modeBox.onChange = [this] { const int md = modeBox.getSelectedId() - 1; if (md == eltdrums::modeMidi && ! m.hasMidi()) { chooseMidi(); return; } m.mode = md; ++m.version; };
        btn (midiBtn, "Wczytaj MIDI…"); midiBtn.onClick = [this] { chooseMidi(); };
        btn (toGridBtn, "MIDI → siatka"); toGridBtn.setTooltip (eltlang::tr ("Przenosi początek pliku MIDI (do 4 taktów) do siatki, żeby dało się go zmieniać krok po kroku")); toGridBtn.onClick = [this] { if (! m.midiToGrid()) note (eltlang::tr ("Najpierw wczytaj plik MIDI.")); };
        lab (barsL, "TAKTY"); box (barsBox); barsBox.addItem ("1", 1); barsBox.addItem ("2", 2); barsBox.addItem ("4", 4); barsBox.onChange = [this] { m.bars = barsBox.getSelectedId(); ++m.version; };
        btn (startBtn, "Gotowe rytmy"); startBtn.onClick = [this]
        {
            PopupMenu pm; for (int i = 0; i < eltdrums::kNumStarters; ++i) pm.addItem (i + 1, eltlang::tr (eltdrums::kStarters[i].name));
            Component::SafePointer<DrumPanel> safe (this); pm.showMenuAsync (PopupMenu::Options().withTargetComponent (&startBtn), [safe] (int r) { if (safe != nullptr && r > 0) { safe->m.applyStarter (r - 1); safe->m.mode = eltdrums::modeGrid; } });
        };
        btn (clearBtn, "Wyczyść"); clearBtn.onClick = [this] { m.clearGrid(); };
        btn (saveBtn, "Zapisz jako MIDI…"); saveBtn.onClick = [this]
        {
            chooser = std::make_unique<FileChooser> (eltlang::tr ("Zapisz rytm jako plik MIDI"), File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("rytm.mid"), "*.mid");
            Component::SafePointer<DrumPanel> safe (this); chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [safe] (const FileChooser& fc)
            { if (safe == nullptr) return; auto f = fc.getResult(); if (f == File()) return; if (! f.hasFileExtension ("mid")) f = f.withFileExtension ("mid"); if (! safe->m.saveGridAsMidi (f)) safe->note (eltlang::tr ("Nie udało się zapisać pliku.")); });
        };
        midiL.setColour (Label::textColourId, cText); midiL.setFont (Font (FontOptions (11.5f))); midiL.setMinimumHorizontalScale (0.6f); addAndMakeVisible (midiL);
        hint.setColour (Label::textColourId, cDim); hint.setFont (Font (FontOptions (11.0f))); hint.setJustificationType (Justification::centredLeft); addAndMakeVisible (hint);
        hint.setText (eltlang::tr ("Siatka: klik = uderzenie, kolejne kliki = akcent, cicho, wyłącz. Prawy klik = wyłącz. Przeciągnij, żeby malować. Klik w nazwę = odsłuch."), dontSendNotification);
        addAndMakeVisible (grid); setSize (grid.getWidth() + 24, 190 + grid.getHeight() + 34); sync(); startTimerHz (25);
    }
    ~DrumPanel() override { stopTimer(); }
    void paint (Graphics& g) override
    {
        g.fillAll (cBg); g.setColour (cPanel); g.fillRoundedRectangle (8.0f, 8.0f, (float) getWidth() - 16.0f, 174.0f, 6.0f); g.setColour (cLine); g.drawRoundedRectangle (8.0f, 8.0f, (float) getWidth() - 16.0f, 174.0f, 6.0f, 1.0f);
    }
    void resized() override
    {
        const int x0 = 20, w = getWidth() - 40; int y = 16;
        onBtn.setBounds (x0, y, 150, 26); playBtn.setBounds (x0 + 158, y, 92, 26); syncBtn.setBounds (x0 + 258, y, 226, 26); bpmL.setBounds (x0 + 496, y, 50, 26); bpmS.setBounds (x0 + 546, y, 230, 26); volL.setBounds (x0 + 786, y, 70, 26); volS.setBounds (x0 + 856, y, w - 856, 26);
        y += 34; srcL.setBounds (x0, y, 56, 26); srcBox.setBounds (x0 + 56, y, 194, 26); kitL.setBounds (x0 + 262, y, 56, 26); kitBox.setBounds (x0 + 318, y, 300, 26); plugBtn.setBounds (x0 + 262, y, 170, 26); plugEdBtn.setBounds (x0 + 438, y, 110, 26); plugL.setBounds (x0 + 556, y, 230, 26);
        roomL.setBounds (x0 + 786, y, 110, 26); roomS.setBounds (x0 + 896, y, w - 896, 26);
        y += 34; modeL.setBounds (x0, y, 56, 26); modeBox.setBounds (x0 + 56, y, 194, 26); midiBtn.setBounds (x0 + 262, y, 124, 26); toGridBtn.setBounds (x0 + 392, y, 110, 26); midiL.setBounds (x0 + 510, y, 270, 26); humL.setBounds (x0 + 786, y, 110, 26); humS.setBounds (x0 + 896, y, w - 896, 26);
        y += 34; barsL.setBounds (x0, y, 56, 26); barsBox.setBounds (x0 + 56, y, 70, 26); startBtn.setBounds (x0 + 138, y, 112, 26); clearBtn.setBounds (x0 + 262, y, 84, 26); saveBtn.setBounds (x0 + 352, y, 150, 26); swingL.setBounds (x0 + 786, y, 110, 26); swingS.setBounds (x0 + 896, y, w - 896, 26);
        y += 32; hint.setBounds (x0, y, w, 18);
        grid.setTopLeftPosition (12, 190);
    }
    std::function<void (const String&)> onPluginChosen;
private:
    void note (const String& t) { AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, eltlang::tr ("Automat perkusyjny"), t); }
    void chooseMidi()
    {
        chooser = std::make_unique<FileChooser> (eltlang::tr ("Wybierz plik MIDI z rytmem perkusji"), File(), "*.mid;*.midi");
        Component::SafePointer<DrumPanel> safe (this); chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe] (const FileChooser& fc)
        { if (safe == nullptr) return; const auto f = fc.getResult(); String err; if (f.existsAsFile() && ! safe->m.loadMidiFile (f, err)) safe->note (eltlang::tr (err)); safe->lastVersion = -1; });
    }
    void choosePlugin()
    {
        File start;
       #if JUCE_WINDOWS
        start = File::getSpecialLocation (File::globalApplicationsDirectory).getChildFile ("Common Files").getChildFile ("VST3");
       #endif
        chooser = std::make_unique<FileChooser> (eltlang::tr ("Wybierz wtyczkę perkusyjną VST3 (plik albo folder z końcówką .vst3)"), start, "*.vst3");
        Component::SafePointer<DrumPanel> safe (this); chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::canSelectDirectories, [safe] (const FileChooser& fc)
        {
            if (safe == nullptr) return; const auto f = fc.getResult(); if (f == File()) { safe->lastVersion = -1; return; }
            String err; eltdrums::Trusted::add (f.getFullPathName());                                  // uzytkownik sam wskazal ten plik = zaufany na tym komputerze
            if (safe->m.loadPlugin (f.getFullPathName(), err)) { safe->m.source = eltdrums::srcPlugin; safe->m.waitingPath.clear(); } else safe->note (eltlang::tr (err) + (safe->m.pluginDetail.isNotEmpty() ? "\n\n" + safe->m.pluginDetail : String()));
            safe->lastVersion = -1;
        });
    }
    void sync()
    {
        onBtn.setToggleState (m.on.load(), dontSendNotification); syncBtn.setToggleState (m.sync.load(), dontSendNotification); bpmS.setValue (m.bpm.load(), dontSendNotification); volS.setValue (m.vol.load() * 100.0, dontSendNotification);
        roomS.setValue (m.roomOn.load() ? m.roomMix.load() * 100.0 : 0.0, dontSendNotification); swingS.setValue (m.swing.load() * 100.0, dontSendNotification); humS.setValue (m.humanize.load() * 100.0, dontSendNotification);
        srcBox.setSelectedId (m.source.load() + 1, dontSendNotification); kitBox.setSelectedId (m.kit.load() + 1, dontSendNotification); modeBox.setSelectedId (m.mode.load() + 1, dontSendNotification); barsBox.setSelectedId (m.bars.load(), dontSendNotification);
        const bool plug = m.source.load() == eltdrums::srcPlugin; kitL.setVisible (! plug); kitBox.setVisible (! plug); plugBtn.setVisible (plug); plugEdBtn.setVisible (plug); plugL.setVisible (plug);
        plugL.setText (m.hasPlugin() ? m.pluginName : (m.waitingPath.isNotEmpty() ? File (m.waitingPath).getFileName() + " ?" : eltlang::tr ("(nie wybrano)")), dontSendNotification);
        midiL.setText (m.hasMidi() ? m.midiName : eltlang::tr ("(brak pliku MIDI)"), dontSendNotification);
        const bool gridMode = m.mode.load() == eltdrums::modeGrid; barsBox.setEnabled (gridMode); clearBtn.setEnabled (gridMode); swingS.setEnabled (gridMode); saveBtn.setEnabled (gridMode);
        syncBtn.setVisible (! standalone); grid.repaint();
    }
    void timerCallback() override
    {
        if (m.version.load() != lastVersion) { lastVersion = m.version.load(); sync(); }
        const bool hostRuns = ! standalone && m.sync.load() && m.hostValid.load(); const bool run = m.on.load() && (hostRuns ? m.hostPlaying.load() : m.playing.load());
        playBtn.setEnabled (! hostRuns); playBtn.setToggleState (run, dontSendNotification); playBtn.setButtonText (hostRuns ? eltlang::tr ("z programu") : (m.playing.load() ? "STOP" : "START"));
        bpmS.setEnabled (! hostRuns); if (hostRuns && m.hostBpm.load() > 1.0f) bpmS.setValue (m.hostBpm.load(), dontSendNotification);
        const int c = m.curStep.load(); if (c != lastStep) { lastStep = c; grid.repaint(); }
    }
    eltdrums::Machine& m; Grid grid; bool standalone; int lastVersion = -1, lastStep = -2;
    TextButton onBtn, playBtn, syncBtn, plugBtn, plugEdBtn, midiBtn, toGridBtn, startBtn, clearBtn, saveBtn; Slider bpmS, volS, roomS, swingS, humS; ComboBox srcBox, kitBox, modeBox, barsBox;
    Label bpmL, volL, roomL, swingL, humL, srcL, kitL, modeL, barsL, plugL, midiL, hint; std::unique_ptr<FileChooser> chooser;
};

class DrumWindow : public DocumentWindow
{
public:
    DrumWindow (eltdrums::Machine& m, bool standalone, LookAndFeel* lf)
        : DocumentWindow (String ("NAPIERDALATOR") + String::fromUTF8 ("\xe2\x84\xa2 \xe2\x80\x93 ") + eltlang::tr ("Automat perkusyjny"), cBg, DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true); panel = std::make_unique<DrumPanel> (m, standalone); if (lf != nullptr) panel->setLookAndFeel (lf);
        setContentNonOwned (panel.get(), true); setResizable (false, false); setAlwaysOnTop (true);
    }
    ~DrumWindow() override { panel->setLookAndFeel (nullptr); clearContentComponent(); }
    void closeButtonPressed() override { setVisible (false); }
    std::unique_ptr<DrumPanel> panel;
};
} // namespace eltdrumui
