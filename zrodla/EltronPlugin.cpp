// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR (Eltron 100) by Ron Cyanide / FEKALIA DIABŁA - wtyczka VST3 i osobny program (standalone).
// Wzmacniacz gitarowy (7 modeli) + kolumna z symulacja mikrofonow. Autor: Ron Cyanide / FEKALIA DIABLA.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "EltronDSP.h"
#include "EltronPresets.h"
#include "EltronSkin.h"
#include "EltronEQ.h"
#include "EltronTuner.h"
#include "EltronBass.h"
#include "EltronGate.h"
#include "EltronPedals.h"
#include "EltronAudioFix.h"
#include "EltronDrums.h"
#include "EltronDrumUI.h"
#include "EltronSplash.h"
#include "EltronUpdate.h"
#if JucePlugin_Build_Standalone
 #include <juce_audio_utils/juce_audio_utils.h>
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif
using namespace juce;
#ifndef ELTRON_VERSION
 #define ELTRON_VERSION "1.5.3"
#endif

static StringArray namesOf (const char* const* arr, int n) { StringArray s; for (int i = 0; i < n; ++i) s.add (eltlang::tr (arr[i])); return s; }
static StringArray modelNames() { StringArray s; for (auto& m : elt::kAmpModels) s.add (eltlang::tr (m.name)); return s; }
static StringArray cabNames() { StringArray s; for (auto& c : elt::cabDefs()) s.add (eltlang::tr (c.name)); return s; }
static StringArray micNames() { StringArray s; for (auto& m : elt::micDefs()) s.add (eltlang::tr (m.name)); return s; }
static const char* kBoostNames[3] = { "Boost: jak w modelu", "Boost: wyłączony", "Boost: włączony (TS przed piecem)" };

static const char* kKnobIds[8] = { "gain", "bass", "mid", "treble", "presence", "level", "gate", "tight" };
static const char* kKnobNames[8] = { "Gain", "Bass", "Mid", "Treble", "Presence", "Poziom", "Bramka", "Tight" };
static const char* kCabKnobIds[6] = { "micMix", "micPos", "micDist", "thump", "lowCut", "highCut" };
static const char* kCabKnobNames[6] = { "Miks mikr.", "Pozycja", "Odległość", "Rezonans", "Low cut", "High cut" };
// Tryb BAS: 8 galek na glowie + 2 w panelu paczki
static const char* kBassKnobIds[10] = { "bDrive", "bLow", "bLoMid", "bHiMid", "bTreble", "bLevel", "bGate", "bComp", "bBlend", "bMic" };
static const char* kBassKnobNames[10] = { "Bas: Przester", "Bas: Dół (90 Hz)", "Bas: Śr. niskie (280 Hz)", "Bas: Śr. wysokie (1,3 kHz)", "Bas: Góra (4 kHz)", "Bas: Poziom", "Bas: Bramka", "Bas: Kompresor", "Bas: Blend", "Bas: Mikrofon" };
static const char* kBassKnobLabels[10] = { "PRZESTER", "DÓŁ", "ŚR. NISKIE", "ŚR. WYSOKIE", "GÓRA", "POZIOM", "BRAMKA", "KOMPRESOR", "BLEND", "MIKROFON" };
static StringArray bassHeadNames() { return namesOf (eltbass::kHeadNames, 6); }
static StringArray bassCabNames() { StringArray s; for (auto& c : nb::kCabs) s.add (eltlang::tr (c.name)); return s; }
static const char* kCabKnobLabels[6] = { "MIKS MIKR.", "POZYCJA", "ODLEGŁOŚĆ", "REZONANS", "LOW CUT", "HIGH CUT" };

//==============================================================================
// Wlasne presety: plik <AppData>/NAPIERDALATOR Eltron 100/presety.xml
struct UserPresets
{
    static File file() { auto d = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("NAPIERDALATOR Eltron 100"); d.createDirectory(); return d.getChildFile ("presety.xml"); }
    static std::unique_ptr<XmlElement> all() { auto x = parseXML (file()); if (x == nullptr || ! x->hasTagName ("PRESETY")) x.reset (new XmlElement ("PRESETY")); return x; }
    static StringArray names() { StringArray n; auto x = all(); for (auto* p : x->getChildIterator()) n.add (p->getStringAttribute ("pname")); return n; }
    static std::unique_ptr<XmlElement> get (const String& name) { auto x = all(); for (auto* p : x->getChildIterator()) if (p->getStringAttribute ("pname") == name && p->getNumChildElements() > 0) return std::make_unique<XmlElement> (*p->getChildElement (0)); return {}; }
    static void put (const String& name, const XmlElement& st)
    {
        auto x = all(); for (auto* p : x->getChildIterator()) if (p->getStringAttribute ("pname") == name) { x->removeChildElement (p, true); break; }
        auto* c = x->createNewChildElement ("P"); c->setAttribute ("pname", name); c->addChildElement (new XmlElement (st)); x->writeTo (file());
    }
    static void remove (const String& name)
    { auto x = all(); for (auto* p : x->getChildIterator()) if (p->getStringAttribute ("pname") == name) { x->removeChildElement (p, true); break; } x->writeTo (file()); }
};

//==============================================================================
class EltronProcessor : public AudioProcessor, private Timer
{
public:
    AudioProcessorValueTreeState apvts; elt::Engine engine; eltdrums::Machine drums; eltbass::Chain bass; String irPath; int currentProgram = elt::kNumClassicPresets;

    EltronProcessor()
        : AudioProcessor (BusesProperties().withInput ("In", AudioChannelSet::stereo(), true).withOutput ("Out", AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "ELTRON", layout())
    {
        for (int i = 0; i < 8; ++i) knob[i] = apvts.getRawParameterValue (kKnobIds[i]);
        for (int i = 0; i < 6; ++i) cabKnob[i] = apvts.getRawParameterValue (kCabKnobIds[i]);
        model = apvts.getRawParameterValue ("model"); boost = apvts.getRawParameterValue ("boost"); cab = apvts.getRawParameterValue ("cab");
        mic1 = apvts.getRawParameterValue ("mic1"); mic2 = apvts.getRawParameterValue ("mic2");
        for (int i = 0; i < 10; ++i) bKnob[i] = apvts.getRawParameterValue (kBassKnobIds[i]);
        bassMode = apvts.getRawParameterValue ("bassMode"); bHead = apvts.getRawParameterValue ("bHead"); bCab = apvts.getRawParameterValue ("bCab");
        if (wrapperType == wrapperType_Standalone)                                // osobny program: dziennik + tryb bezpieczny po awarii przy otwieraniu karty
        {
            eltlog::enabled() = true; eltlog::versionText() = ELTRON_VERSION; SystemStats::setApplicationCrashHandler (eltlog::crashHandler);
            eltlog::add (String ("==== START " ELTRON_VERSION) +
               #if JUCE_ASIO
                " [ASIO]"
               #else
                ""
               #endif
                + " | " + SystemStats::getOperatingSystemName() + " | " + SystemStats::getCpuModel());
            if (eltlog::marker().existsAsFile())
            {
                safeStart = true;
               #if JUCE_ASIO
                eltlog::noAsioFile().replaceWithText ("awaria przy otwieraniu karty - automat omija ASIO");
               #endif
                eltlog::add ("Poprzednie uruchomienie zamknelo sie w trakcie: " + eltlog::marker().loadFileAsString() + " -> TRYB BEZPIECZNY: kasuje zapamietana karte, start z domyslnym dzwiekiem Windows");
                PropertiesFile::Options o; o.applicationName = "NAPIERDALATOR"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support";
               #if JUCE_LINUX || JUCE_BSD
                o.folderName = "~/.config";
               #else
                o.folderName = "";
               #endif
                const File sf = o.getDefaultFile();
                if (auto x = parseXML (sf)) { for (auto* v : x->getChildIterator()) if (v->getStringAttribute ("name") == "audioSetup") { x->removeChildElement (v, true); break; } x->writeTo (sf); }
            }
            eltlog::arm ("start programu / otwieranie zapamietanej karty"); armTicks = 200;
        }
        startTimerHz (20);
    }
    bool isBass() const { return bassMode->load() > 0.5f; }
    ~EltronProcessor() override { stopTimer(); if (wrapperType == wrapperType_Standalone) { eltlog::add ("koniec pracy (zamkniecie programu)"); eltlog::disarm(); } }

    static AudioProcessorValueTreeState::ParameterLayout layout()
    {
        eltlang::load();                                                         // jezyk i skorka (wspolne ustawienie uzytkownika)
        AudioProcessorValueTreeState::ParameterLayout l;
        const float def[8] = { 7.5f, 6.0f, 5.5f, 6.0f, 6.0f, 4.0f, 3.5f, 6.5f };
        for (int i = 0; i < 8; ++i) l.add (std::make_unique<AudioParameterFloat> (ParameterID { kKnobIds[i], 1 }, eltlang::tr (kKnobNames[i]), NormalisableRange<float> (0.0f, 10.0f, 0.1f), def[i]));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "model", 1 }, eltlang::tr ("Model"), modelNames(), 6));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "boost", 1 }, eltlang::tr ("Boost"), namesOf (kBoostNames, 3), 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cab", 1 }, eltlang::tr ("Kolumna"), cabNames(), 8));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mic1", 1 }, eltlang::tr ("Mikrofon 1"), micNames(), 1));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mic2", 1 }, eltlang::tr ("Mikrofon 2"), micNames(), 2));
        const float cdef[6] = { 3.5f, 4.0f, 1.0f, 7.0f, 2.5f, 7.5f };
        for (int i = 0; i < 6; ++i)
        {
            AudioParameterFloatAttributes at;
            if (i == 4) at = at.withStringFromValueFunction ([] (float v, int) { return String (roundToInt (elt::lowCutHz (v))) + " Hz"; });
            else if (i == 5) at = at.withStringFromValueFunction ([] (float v, int) { const double f = elt::highCutHz (v); return v >= 9.95f ? eltlang::tr ("wył.") : String (f / 1000.0, 1) + " kHz"; });
            else if (i == 0) at = at.withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 10.0f)) + "%"; });
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { kCabKnobIds[i], 1 }, eltlang::tr (kCabKnobNames[i]), NormalisableRange<float> (0.0f, 10.0f, 0.1f), cdef[i], at));
        }
        // --- tryb BAS (modul basowy, bez oktawera)
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "bassMode", 1 }, eltlang::tr ("Tryb BAS (gitara basowa)"), false));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bHead", 1 }, eltlang::tr ("Bas: Głowa"), bassHeadNames(), 1));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bCab", 1 }, eltlang::tr ("Bas: Paczka"), bassCabNames(), 1));
        const float bdef[10] = { 3.0f, 2.0f, 0.0f, 0.0f, 1.0f, 0.0f, 2.0f, 4.5f, 2.5f, 5.0f };
        for (int i = 0; i < 10; ++i)
        {
            const bool eqDb = i >= 1 && i <= 4, lvl = i == 5; AudioParameterFloatAttributes at;
            if (eqDb || lvl) at = at.withStringFromValueFunction ([] (float v, int) { return (v > 0.04f ? "+" : "") + String (v, 1) + " dB"; });
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { kBassKnobIds[i], 1 }, eltlang::tr (kBassKnobNames[i]),
                                                          eqDb ? NormalisableRange<float> (-12.0f, 12.0f, 0.1f) : lvl ? NormalisableRange<float> (-24.0f, 12.0f, 0.1f) : NormalisableRange<float> (0.0f, 10.0f, 0.1f), bdef[i], at));
        }
        return l;
    }

    const String getName() const override { return "NAPIERDALATOR"; }
    double getTailLengthSeconds() const override { return 2.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor* createEditor() override;
    bool isBusesLayoutSupported (const BusesLayout& b) const override
    {
        const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
        return (out == AudioChannelSet::mono() || out == AudioChannelSet::stereo()) && (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo());
    }

    int getNumPrograms() override { return elt::kNumPresets + eltbass::kNumPresets; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int i) override { applyPreset (i); }
    const String getProgramName (int i) override { return i >= elt::kNumPresets ? eltlang::tr (eltbass::kPresets[jlimit (0, eltbass::kNumPresets - 1, i - elt::kNumPresets)].name) : eltlang::tr (elt::kPresets[jlimit (0, elt::kNumPresets - 1, i)].name); }
    void changeProgramName (int, const String&) override {}

    void prepareToPlay (double sr, int maxBlock) override
    {
        // Karta dzwiekowa, ktorej nie udalo sie otworzyc, potrafi zglosic 0 Hz albo bzdurny rozmiar bufora - bierzemy wtedy bezpieczne wartosci zamiast sie wywalic.
        if (! (sr >= 8000.0 && sr <= 768000.0)) sr = 44100.0;
        maxBlock = jlimit (16, 32768, maxBlock);
        eltlog::add ("karta gotowa: " + String (sr) + " Hz, blok " + String (maxBlock) + ", wejsc " + String (getTotalNumInputChannels()) + ", wyjsc " + String (getTotalNumOutputChannels()));
        const ScopedLock sl (prepLock); const SpinLock::ScopedLockType al (audioLock); prepared = false;
        try
        {
            engine.prepare (sr, maxBlock); setLatencySamples (engine.latency());
            engine.setCab (cabSettings()); bass.prepare (sr, engine.latency()); drums.prepare (sr, maxBlock); drums.latencyCompensation (engine.latency()); monoR.setSize (1, jmax (16, maxBlock)); wasBass = false; prepared = true;
        }
        catch (...) { prepared = false; }                                         // np. brak pamieci: cisza zamiast awarii
    }
    std::atomic<float> outPeak { 0.0f };                                       // dla miernika w oknie
    void releaseResources() override {}
    using AudioProcessor::processBlock;
    void processBlock (AudioBuffer<float>& b, MidiBuffer&) override
    {
        ScopedNoDenormals nd;
        const int n = b.getNumSamples(), inCh = getTotalNumInputChannels(), outCh = b.getNumChannels();
        if (n <= 0 || outCh < 1) return;
        const SpinLock::ScopedTryLockType al (audioLock);
        if (! prepared || ! al.isLocked()) { b.clear(); return; }                 // karta jeszcze nie gotowa albo wlasnie sie przelacza: cisza
        auto& p = engine.p;
        p.gain = knob[0]->load(); p.bass = knob[1]->load(); p.mid = knob[2]->load(); p.treble = knob[3]->load(); p.presence = knob[4]->load();
        p.level = knob[5]->load(); p.gate = knob[6]->load(); p.tight = knob[7]->load(); p.lowCut = cabKnob[4]->load(); p.highCut = cabKnob[5]->load();
        p.model = (int) model->load(); p.boost = (int) boost->load();
        float* l = b.getWritePointer (0); float* r = outCh > 1 ? b.getWritePointer (1) : nullptr;
        if (r != nullptr && inCh < 2) FloatVectorOperations::copy (r, l, n);           // wejscie mono -> oba kanaly
        if (isBass())
        {
            // BAS: prawdziwa gitara basowa -> modul basowy bez oktawera -> ten sam korektor, analizator i stroik co dla gitary
            if (! wasBass) { bass.reset(); wasBass = true; engine.startFade(); }
            auto& q = bass.p; q.head = (int) bHead->load(); q.cab = (int) bCab->load(); q.drive = bKnob[0]->load(); q.low = bKnob[1]->load(); q.loMid = bKnob[2]->load(); q.hiMid = bKnob[3]->load();
            q.treble = bKnob[4]->load(); q.levelDb = bKnob[5]->load(); q.gate = 0.0f; q.comp = bKnob[7]->load(); q.blend = bKnob[8]->load(); q.mic = bKnob[9]->load();
            if (r == nullptr) { monoR.setSize (1, jmax (n, monoR.getNumSamples()), false, false, true); FloatVectorOperations::copy (monoR.getWritePointer (0), l, n); }
            float* r2 = r != nullptr ? r : monoR.getWritePointer (0);
            if (r != nullptr) for (int i = 0; i < n; ++i) { const float m = 0.5f * (l[i] + r[i]); l[i] = m; r[i] = m; }
            for (int i = 0; i < n; ++i) if (! (std::abs (l[i]) <= 8.0f)) { l[i] = 0.0f; r2[i] = 0.0f; }
            if (r == nullptr) FloatVectorOperations::copy (r2, l, n);
            engine.tapIn.push (l, n);                                                     // czysty bas dla stroika
            engine.gate.process (l, n, elt::GateSettings::knobToDb (bKnob[6]->load()), engine.gateSet, 2.0f);   // ta sama bramka co dla gitary, czasy 2x dluzsze (bas dlugo wybrzmiewa)
            engine.board.processPre (l, n, engine.pedals);                                // kostki przed wzmacniaczem dzialaja tez na bas
            FloatVectorOperations::copy (r2, l, n);
            bass.process (l, r2, n); engine.postStage (l, r, n);
        }
        else { if (wasBass) { wasBass = false; engine.clearState(); engine.startFade(); } engine.process (l, r, n); }
        if (drums.on.load (std::memory_order_relaxed))                           // automat perkusyjny: dokladany za wzmacniaczem (bebny nie ida przez piec)
        {
            eltdrums::Machine::HostPos hp;
            if (wrapperType != wrapperType_Standalone) if (auto* ph = getPlayHead()) if (const auto pi = ph->getPosition())
            { hp.valid = true; hp.playing = pi->getIsPlaying(); if (const auto q = pi->getPpqPosition()) hp.ppq = *q; else hp.valid = false; if (const auto t = pi->getBpm()) hp.bpm = *t; }
            drums.process (l, r, n, hp);
            for (int i = 0; i < n; ++i) { l[i] = jlimit (-1.5f, 1.5f, l[i]); if (r != nullptr) r[i] = jlimit (-1.5f, 1.5f, r[i]); }
        }
        else { eltdrums::Machine::HostPos hp; drums.process (l, r, 0, hp); }
        { const float pk = b.getMagnitude (0, 0, n); if (pk > outPeak.load (std::memory_order_relaxed)) outPeak.store (pk, std::memory_order_relaxed); }
        for (int c = 2; c < outCh; ++c) b.clear (c, 0, n);
    }

    elt::CabSettings cabSettings() const
    {
        elt::CabSettings s; s.cab = (int) cab->load(); s.mic1 = (int) mic1->load(); s.mic2 = (int) mic2->load();
        s.mix = cabKnob[0]->load(); s.pos = cabKnob[1]->load(); s.dist = cabKnob[2]->load(); s.thump = cabKnob[3]->load(); return s;
    }
    // Przeliczenie kolumny po zmianie ustawien (watek wiadomosci; w testach wolane recznie)
    void refreshCab() { const ScopedLock sl (prepLock); const auto s = cabSettings(); if (prepared && (s != engine.cabNow || forceCab)) { forceCab = false; engine.setCab (s); } }

    void setParam (const char* id, float v) { if (auto* pr = apvts.getParameter (id)) pr->setValueNotifyingHost (pr->convertTo0to1 (v)); }
    void applyPreset (int i)
    {
        if (i >= elt::kNumPresets)                                               // brzmienia basowe
        {
            const auto& b = eltbass::kPresets[jlimit (0, eltbass::kNumPresets - 1, i - elt::kNumPresets)]; currentProgram = i;
            const float v[10] = { b.drive, b.low, b.loMid, b.hiMid, b.treble, b.levelDb, b.gate, b.comp, b.blend, b.mic };
            for (int k = 0; k < 10; ++k) setParam (kBassKnobIds[k], v[k]);
            setParam ("bHead", (float) b.head); setParam ("bCab", (float) b.cab); setParam ("bassMode", 1.0f); return;
        }
        setParam ("bassMode", 0.0f);
        const auto& p = elt::kPresets[jlimit (0, elt::kNumPresets - 1, i)]; currentProgram = i;
        const float v[8] = { p.gain, p.bass, p.mid, p.treble, p.presence, p.level, p.gate, p.tight };
        for (int k = 0; k < 8; ++k) setParam (kKnobIds[k], v[k]);
        const float c[6] = { p.mix, p.pos, p.dist, p.thump, p.lowCut, p.highCut };
        for (int k = 0; k < 6; ++k) setParam (kCabKnobIds[k], c[k]);
        setParam ("model", (float) p.model); setParam ("boost", (float) p.boost); setParam ("cab", (float) p.cab); setParam ("mic1", (float) p.mic1); setParam ("mic2", (float) p.mic2);
    }
    bool loadIR (const File& f)
    {
        if (! engine.loadUserIR (f)) return false;
        irPath = f.getFullPathName(); forceCab = true; setParam ("cab", (float) elt::kCabIR); refreshCab(); return true;
    }

    void getStateInformation (MemoryBlock& d) override
    {
        auto st = apvts.copyState(); std::unique_ptr<XmlElement> x (st.createXml());
        x->setAttribute ("ir", irPath); x->setAttribute ("program", currentProgram); x->setAttribute ("eq", engine.eq.toString()); x->setAttribute ("gate", engine.gateSet.toString()); x->setAttribute ("pedals", engine.pedals.toString()); drums.save (*x); copyXmlToBinary (*x, d);
    }
    void setStateInformation (const void* data, int size) override
    {
        // Zapis moze pochodzic z cudzego albo uszkodzonego projektu: przyjmujemy tylko rozsadny rozmiar i poprawny tekst (UTF-8).
        if (data == nullptr || size <= 8 || size > 4 * 1024 * 1024) return;
        if (! CharPointer_UTF8::isValidString ((const char*) data + 8, size - 8)) return;
        if (auto x = getXmlFromBinary (data, size)) setStateXml (*x);
    }
    void setStateXml (const XmlElement& x)
    {
        if (! x.hasTagName (apvts.state.getType())) return;
        apvts.replaceState (ValueTree::fromXml (x)); currentProgram = jlimit (0, jmax (0, getNumPrograms() - 1), x.getIntAttribute ("program", 0));
        irPath = x.getStringAttribute ("ir"); if (! CharPointer_UTF8::isValidString (irPath.toRawUTF8(), (int) std::strlen (irPath.toRawUTF8()))) irPath.clear(); engine.eq.fromString (x.getStringAttribute ("eq")); engine.gateSet.fromString (x.getStringAttribute ("gate")); engine.pedals.fromString (x.getStringAttribute ("pedals")); drums.load (x);
        if (! elt::Engine::irPathAllowed (irPath)) irPath.clear();                                // obca sciezka z projektu: tylko lokalny plik dzwiekowy, nigdy adres sieciowy
        else if (! engine.loadUserIR (File (irPath))) { /* pliku nie ma na tym komputerze - zostaje sama nazwa, kolumna gra bez IR */ }
        for (auto* ap : getParameters()) if (! std::isfinite (ap->getValue())) ap->setValueNotifyingHost (ap->getDefaultValue());      // zepsuta liczba w projekcie = wartosc domyslna
        bool hasBass = false; for (auto* c : x.getChildIterator()) if (c->getStringAttribute ("id") == "bassMode") hasBass = true;
        if (! hasBass) setParam ("bassMode", 0.0f);                              // stan zapisany starsza wersja (bez trybu BAS) = gitara
        forceCab = true; refreshCab();
    }
    std::unique_ptr<XmlElement> stateXml() { std::unique_ptr<XmlElement> x (apvts.copyState().createXml()); x->setAttribute ("ir", irPath); x->setAttribute ("eq", engine.eq.toString()); x->setAttribute ("gate", engine.gateSet.toString()); x->setAttribute ("pedals", engine.pedals.toString()); return x; }
private:
    void timerCallback() override { refreshCab(); if (drums.savedPluginPending) drums.loadSavedPlugin(); if (armTicks > 0 && --armTicks == 0) eltlog::disarm(); }
public:
    bool safeStart = false; int armTicks = 0;                                  // tryb bezpieczny po awarii; znacznik "ryzykowna operacja" znika po 10 s spokojnej pracy
    void armRisk (const String& why, int ticks = 200) { eltlog::arm (why); armTicks = ticks; }
private:
    std::atomic<float>* knob[8] {}; std::atomic<float>* cabKnob[6] {}; std::atomic<float>* model {}, * boost {}, * cab {}, * mic1 {}, * mic2 {};
    std::atomic<float>* bKnob[10] {}; std::atomic<float>* bassMode {}, * bHead {}, * bCab {}; AudioBuffer<float> monoR; bool wasBass = false;
    CriticalSection prepLock; SpinLock audioLock; std::atomic<bool> prepared { false }; bool forceCab = false;
};

//==============================================================================
struct FnCb : ModalComponentManager::Callback { std::function<void (int)> fn; explicit FnCb (std::function<void (int)> f) : fn (std::move (f)) {} void modalStateFinished (int r) override { if (fn) fn (r); } };

class EltronEditor : public AudioProcessorEditor, private Timer
{
public:
    explicit EltronEditor (EltronProcessor& p) : AudioProcessorEditor (p), proc (p)
    {
        eltlang::loadedRef() = false; eltlang::load(); chosenLang = eltlang::lang();        // jezyk wybrany w menu obowiazuje od otwarcia okna
        setLookAndFeel (&laf);
        auto setupCombo = [this] (ComboBox& c, const StringArray& items, const char* id, std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>& att)
        { c.addItemList (items, 1); addAndMakeVisible (c); att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, c); };
        setupCombo (modelBox, modelNames(), "model", aModel); setupCombo (boostBox, namesOf (kBoostNames, 3), "boost", aBoost);
        setupCombo (cabBox, cabNames(), "cab", aCab); setupCombo (mic1Box, micNames(), "mic1", aMic1); setupCombo (mic2Box, micNames(), "mic2", aMic2);
        for (int i = 0; i < 14; ++i)
        {
            auto& k = knob[i]; k.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
            k.setTextBoxStyle (Slider::TextBoxBelow, false, i < 8 ? 56 : 62, 16);
            k.setColour (Slider::textBoxTextColourId, Colour (0xfff2efe6)); k.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
            k.setColour (Slider::textBoxBackgroundColourId, Colours::black.withAlpha (0.35f));
            addAndMakeVisible (k);
            att[i] = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, i < 8 ? kKnobIds[i] : kCabKnobIds[i - 8], k);
            k.setDoubleClickReturnValue (true, (double) proc.apvts.getParameter (i < 8 ? kKnobIds[i] : kCabKnobIds[i - 8])->getDefaultValue() * 10.0);
        }
        setupCombo (bHeadBox, bassHeadNames(), "bHead", aBHead); setupCombo (bCabBox, bassCabNames(), "bCab", aBCab);
        for (int i = 0; i < 10; ++i)
        {
            auto& k = bk[i]; k.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); k.setTextBoxStyle (Slider::TextBoxBelow, false, 62, 16);
            k.setColour (Slider::textBoxTextColourId, Colour (0xfff2efe6)); k.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
            k.setColour (Slider::textBoxBackgroundColourId, Colours::black.withAlpha (0.35f)); addAndMakeVisible (k);
            bAtt[i] = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, kBassKnobIds[i], k);
            auto* prm = proc.apvts.getParameter (kBassKnobIds[i]); k.setDoubleClickReturnValue (true, (double) prm->convertFrom0to1 (prm->getDefaultValue()));
        }
        bk[0].setTooltip (eltlang::tr ("Ilość przesteru głowy basowej (przy głowie DI nie działa)"));
        bk[5].setTooltip (eltlang::tr ("Głośność na wyjściu"));
        bk[6].setTooltip (eltlang::tr ("Bramka szumów - wyżej = ciszej między dźwiękami, 0 = wyłączona"));
        bk[7].setTooltip (eltlang::tr ("Kompresor - wyrównuje głośność uderzeń, wyżej = mocniej ściska"));
        bk[8].setTooltip (eltlang::tr ("Blend: 0 = sam czysty bas, 10 = sam przester. Pośrodku czysty dół zostaje pod przesterem"));
        bk[9].setTooltip (eltlang::tr ("Mikrofon przy paczce: niżej = ciemniej, wyżej = jaśniej"));
        bassBtn.setClickingTogglesState (true); bassBtn.setColour (TextButton::buttonOnColourId, Colour (0xff8a1a12));
        bassBtn.setTooltip (eltlang::tr ("Przełącz wzmacniacz: gitara albo gitara basowa (dla prawdziwego basu)"));
        aBass = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bassMode", bassBtn); addAndMakeVisible (bassBtn);
        knob[0].setTooltip (eltlang::tr ("Ilość przesteru")); knob[6].setTooltip (eltlang::tr ("Bramka szumów - wyżej = ciszej między riffami"));
        knob[7].setTooltip (eltlang::tr ("Tight - obcina dół PRZED przesterem: wyżej = ciaśniejszy, szybszy dół"));
        knob[8].setTooltip (eltlang::tr ("Ile mikrofonu 2 w miksie (0% = tylko mikrofon 1)"));
        knob[9].setTooltip (eltlang::tr ("Pozycja mikrofonu: 0 = środek membrany (jasno, agresywnie), 10 = brzeg (ciemno)"));
        knob[10].setTooltip (eltlang::tr ("Odległość od kolumny: 0 = przy samej siatce (najwięcej dołu), 10 = dalej (powietrze, mniej dołu)"));
        knob[11].setTooltip (eltlang::tr ("Rezonans kolumny (\"thump\" przy palm mute)"));
        knob[12].setTooltip (eltlang::tr ("Low cut po kolumnie - sprząta dół pod perkusję i bas"));
        knob[13].setTooltip (eltlang::tr ("High cut po kolumnie - zabiera syczenie"));

        presetBox.setTextWhenNothingSelected (eltlang::tr ("Presety…")); presetBox.onChange = [this] { choosePreset(); }; addAndMakeVisible (presetBox);
        prevBtn.setButtonText ("<"); nextBtn.setButtonText (">");
        prevBtn.onClick = [this] { step (-1); }; nextBtn.onClick = [this] { step (1); };
        saveBtn.setButtonText (eltlang::tr ("Zapisz")); delBtn.setButtonText (eltlang::tr ("Usuń")); irBtn.setButtonText (eltlang::tr ("Wczytaj IR…"));
        saveBtn.onClick = [this] { askName(); };
        delBtn.onClick = [this] { const int id = presetBox.getSelectedId(); if (id >= 1000 && id - 1000 < users.size()) { UserPresets::remove (users[id - 1000]); refreshPresets(); } };
        irBtn.onClick = [this]
        {
            chooser = std::make_unique<FileChooser> (eltlang::tr ("Wybierz plik odpowiedzi impulsowej (WAV)"), File(), "*.wav;*.aif;*.aiff;*.flac");
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& fc)
            { auto f = fc.getResult(); if (f.existsAsFile() && ! proc.loadIR (f)) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "NAPIERDALATOR", eltlang::tr ("Nie udało się wczytać pliku IR.")); });
        };
        fbLink.setButtonText (eltlang::tr ("Zaobserwuj na Facebooku")); fbLink.setURL (URL (eltskin::kFacebookUrl));
        fbLink.setTooltip (eltlang::tr ("Podoba się? Zaobserwuj FEKALIA DIABŁA na Facebooku – to najlepsze podziękowanie!"));
        fbLink.setFont (Font (FontOptions (13.0f, Font::bold)), false, Justification::centred); fbLink.setColour (HyperlinkButton::textColourId, Colour (0xff6fa8ff));
        aboutBtn.setButtonText (eltlang::tr ("O wtyczce / prawa"));
        aboutBtn.onClick = [this] { eltsplash::AboutPanel::show (String::fromUTF8 ("NAPIERDALATOR™ – Eltron 100 (" ELTRON_VERSION ")"), eltlang::tr ("Wersja ") + ELTRON_VERSION + eltlang::tr (" – wersja stabilna.\n\n") + eltlang::tr (eltskin::kRightsFull) +
            "\n\n" + eltlang::tr (eltskin::kDedication) + "\n" + eltlang::tr (eltskin::kGreetings), eltlang::tr ("RON CYANIDE\nautor programu"), this); };
        for (auto* c : std::initializer_list<Component*> { &prevBtn, &nextBtn, &saveBtn, &delBtn, &irBtn, &fbLink, &aboutBtn }) addAndMakeVisible (c);
        refreshPresets(); presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
                eqBtn.setButtonText (eltlang::tr ("Korektor"));
        eqBtn.setTooltip (eltlang::tr ("Osobne okno: żywe widmo dźwięku i korektor z punktami przesuwanymi myszką"));
        eqBtn.setColour (TextButton::buttonColourId, Colour (0xff8a1a12));
        eqBtn.onClick = [this]
        {
            if (eqWin == nullptr) { eqWin = std::make_unique<elteq::EqWindow> (proc.engine.eq, proc.engine.tapPre, proc.engine.tapPost, &laf); eqWin->centreAroundComponent (this, eqWin->getWidth(), eqWin->getHeight()); }
            eqWin->setVisible (true); eqWin->toFront (true);
        };
        addAndMakeVisible (eqBtn);
        tunerBtn.setButtonText (eltlang::tr ("Stroik")); tunerBtn.setTooltip (eltlang::tr ("Stroik gitarowy pod niskie stroje (H, A, dropy, 7 strun)"));
        tunerBtn.setColour (TextButton::buttonColourId, Colour (0xff8a1a12));
        tunerBtn.onClick = [this]
        {
            if (tunerWin == nullptr) { tunerWin = std::make_unique<elttuner::TunerWindow> (proc.engine.tapIn, proc.engine.tunerMute, &laf); tunerWin->centreAroundComponent (this, tunerWin->getWidth(), tunerWin->getHeight()); }
            tunerWin->setVisible (true); tunerWin->toFront (true);
        };
        addAndMakeVisible (tunerBtn);
        gateBtn.setButtonText (eltlang::tr ("Bramka")); gateBtn.setTooltip (eltlang::tr ("Bramka szumów z pełnymi ustawieniami: próg, redukcja, atak, podtrzymanie, zanikanie, filtr przydźwięku 50 Hz, odszumianie, nauka szumu"));
        gateBtn.setColour (TextButton::buttonColourId, Colour (0xff8a1a12));
        gateBtn.onClick = [this]
        {
            if (gateWin == nullptr)
            {
                gateWin = std::make_unique<eltgate::GateWindow> (proc.engine.gateSet,
                    [this] { return elt::GateSettings::knobToDb (proc.apvts.getRawParameterValue (proc.isBass() ? "bGate" : "gate")->load()); },
                    [this] (float db) { proc.setParam (proc.isBass() ? "bGate" : "gate", elt::GateSettings::dbToKnob (db)); }, &laf);
                gateWin->centreAroundComponent (this, gateWin->getWidth(), gateWin->getHeight());
            }
            gateWin->setVisible (true); gateWin->toFront (true);
        };
        addAndMakeVisible (gateBtn);
        pedalBtn.setButtonText ("Pedalboard"); pedalBtn.setTooltip (eltlang::tr ("Kostki przed i za wzmacniaczem: kompresor, overdrive, szwedzka piła, chorus, delay, pogłos i limiter"));
        pedalBtn.setColour (TextButton::buttonColourId, Colour (0xff8a1a12));
        pedalBtn.onClick = [this]
        {
            if (pedalWin == nullptr)
            {
                pedalWin = std::make_unique<eltpedal::PedalWindow> (proc.engine.pedals, [this] { gateBtn.triggerClick(); }, [this] { eqBtn.triggerClick(); }, &laf);
                pedalWin->centreAroundComponent (this, pedalWin->getWidth(), pedalWin->getHeight());
            }
            pedalWin->setVisible (true); pedalWin->toFront (true);
        };
        addAndMakeVisible (pedalBtn);
        drumBtn.setButtonText (eltlang::tr ("Perkusja")); drumBtn.setTooltip (eltlang::tr ("Automat perkusyjny: programowanie rytmu, plik MIDI, wbudowane bębny albo własna wtyczka VST3"));
        drumBtn.setColour (TextButton::buttonColourId, Colour (0xff1a3f8a));
        drumBtn.onClick = [this]
        {
            if (drumWin == nullptr) { drumWin = std::make_unique<eltdrumui::DrumWindow> (proc.drums, proc.wrapperType == AudioProcessor::wrapperType_Standalone, &laf); drumWin->centreAroundComponent (this, drumWin->getWidth(), drumWin->getHeight()); }
            drumWin->setVisible (true); drumWin->toFront (true);
        };
        addAndMakeVisible (drumBtn);
        optBtn.setButtonText (eltlang::lang() == eltlang::langPl ? String::fromUTF8 ("Język / wygląd") : String ("Language / skin")); optBtn.setTooltip (eltlang::tr ("Wybór języka i wyglądu wtyczki"));
        optBtn.onClick = [this]
        {
            PopupMenu m; m.setLookAndFeel (&laf);
            m.addItem (1, String::fromUTF8 ("Polski"), true, chosenLang == eltlang::langPl); m.addItem (2, "English", true, chosenLang == eltlang::langEn); m.addSeparator();
            m.addItem (3, eltlang::tr ("Wygląd: Eltron 100 (jak prawdziwy)"), true, eltlang::skin() == eltlang::skinEltron); m.addItem (4, eltlang::tr ("Wygląd: nowoczesny"), true, eltlang::skin() == eltlang::skinModern);
            m.addSeparator(); m.addItem (5, eltlang::tr ("Sprawdzaj przy starcie, czy jest nowa wersja (internet)"), true, eltupd::consent() >= 1); m.addItem (7, eltlang::tr ("Instaluj nowe wersje automatycznie"), true, eltupd::consent() == 2); m.addItem (6, eltlang::tr ("Sprawdź teraz, czy jest nowa wersja"));
            Component::SafePointer<EltronEditor> safe (this);
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (&optBtn), [safe] (int r)
            {
                if (safe == nullptr || r == 0) return;
                if (r == 5) { eltupd::setConsent (eltupd::consent() >= 1 ? 0 : 1); return; }
                if (r == 7) { eltupd::setConsent (eltupd::consent() == 2 ? 1 : 2); return; }
                if (r == 6) { safe->checkUpdate (true); return; }
                if (r == 3 || r == 4) { eltlang::skinRef() = r == 4 ? eltlang::skinModern : eltlang::skinEltron; eltlang::save(); safe->repaint(); return; }
                const int nl = r == 2 ? eltlang::langEn : eltlang::langPl; if (nl == safe->chosenLang) return;
                safe->chosenLang = nl; { XmlElement x ("USTAWIENIA"); x.setAttribute ("lang", nl); x.setAttribute ("skin", eltlang::skin()); x.writeTo (eltlang::settingsFile()); }      // obowiazuje od nastepnego otwarcia
                AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "NAPIERDALATOR",
                    String::fromUTF8 ("Język zmieni się po ponownym otwarciu okna wtyczki (w osobnym programie: po ponownym uruchomieniu).\n\nThe language will change after you reopen the plugin window (in the standalone program: after restarting it)."));
            });
        };
        addAndMakeVisible (optBtn);
#if JucePlugin_Build_Standalone
        if (auto* holder = StandalonePluginHolder::getInstance())                 // osobny program: przycisk ustawien dzwieku + gitara slyszalna od razu
        {
            audioBtn.setButtonText (eltlang::tr ("Ustawienia dźwięku…"));
            audioBtn.setTooltip (eltlang::tr ("Wybierz kartę dźwiękową / interfejs audio, wejście gitary i wyjście na słuchawki lub głośniki"));
            audioBtn.setColour (TextButton::buttonColourId, Colour (0xff8a1a12));
            audioBtn.onClick = [this]
            {
                PopupMenu m; m.addItem (1, eltlang::tr ("Ustaw kartę automatycznie (najmniejsze opóźnienie)")); m.addItem (2, eltlang::tr ("Ustawienia dźwięku ręcznie…")); m.addSeparator(); m.addItem (3, eltlang::tr ("Pokaż dziennik błędów (plik)")); m.addItem (4, eltlang::tr ("Zgłoś błąd autorowi…"));
                Component::SafePointer<EltronEditor> safe (this);
                m.showMenuAsync (PopupMenu::Options().withTargetComponent (&audioBtn), [safe] (int r)
                {
                    auto* h = StandalonePluginHolder::getInstance(); if (h == nullptr || safe == nullptr) return;
                    if (r == 2) { eltlog::add ("uzytkownik otwiera okno ustawien dzwieku"); safe->proc.armRisk ("okno ustawien dzwieku", 3600); h->showAudioSettingsDialog(); }
                    if (r == 1) { eltlog::add ("uzytkownik: ustaw karte automatycznie"); safe->proc.armRisk ("automatyczne ustawianie karty"); const auto o = eltaudio::openInterfaceFirst (h->deviceManager);
                                  AlertWindow::showMessageBoxAsync (o.ok ? MessageBoxIconType::InfoIcon : MessageBoxIconType::WarningIcon, eltlang::tr ("Karta dźwiękowa"), eltaudio::describe (o, o.tries > 0)); }
                    if (r == 3) eltlog::file().revealToUser();
                    if (r == 4) showReport (eltlog::makeReport ("zgloszenie reczne", eltlog::logTail()), eltlang::tr ("Zgłoszenie błędu"), safe.getComponent());
                });
            };
            if (proc.safeStart)
            {
                proc.safeStart = false;
                MessageManager::callAsync ([] { AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, eltlang::tr ("Karta dźwiękowa"),
                    eltlang::tr ("Poprzednim razem program zamknął się podczas otwierania karty dźwiękowej.\n\nUruchomiłem go teraz w trybie bezpiecznym: ze zwykłym dźwiękiem Windows zamiast zapamiętanej karty.\nKliknij „Ustawienia dźwięku”, żeby wybrać kartę. Jeśli znowu się zamknie, wyślij autorowi plik dziennika (Ustawienia dźwięku > Pokaż dziennik błędów).")); });
            }
            else if (holder->deviceManager.getCurrentAudioDevice() == nullptr)            // karta nie otworzyla sie przy starcie: sprobuj sam innych ustawien (najpierw bezpieczne tryby)
                MessageManager::callAsync ([] { if (auto* h = StandalonePluginHolder::getInstance()) if (h->deviceManager.getCurrentAudioDevice() == nullptr) eltaudio::openInterfaceFirst (h->deviceManager); });
            if (eltlog::crashFile().existsAsFile())                                   // poprzednim razem program zamknal sie z bledem: zaproponuj zgloszenie (nic nie idzie bez klikniecia)
            {
                const String det = eltlog::crashFile().loadFileAsString(); eltlog::crashFile().deleteFile();
                const auto rp = eltlog::makeReport ("awaria programu", det); Component::SafePointer<EltronEditor> safe (this);
                MessageManager::callAsync ([safe, rp] { if (safe != nullptr) showReport (rp, eltlang::tr ("Poprzednim razem program zamknął się z błędem"), safe.getComponent()); });
            }
            addAndMakeVisible (audioBtn); standalone = true;
            if (holder->settings != nullptr && ! holder->settings->getBoolValue ("eltronInputOn", false))
            { holder->settings->setValue ("eltronInputOn", true); holder->getMuteInputValue().setValue (false); holder->saveAudioDeviceState();
              if (auto* pf = dynamic_cast<PropertiesFile*> (holder->settings.get())) pf->saveIfNeeded(); }           // zapis od razu - takze gdy program zostanie zamkniety awaryjnie
        }
#endif
        setSize (800, 836); bassShown = ! proc.isBass(); timerCallback(); startTimerHz (30);
        if (! eltsplash::Splash::shownOnce())                                      // ekran powitalny: raz po uruchomieniu, 5 sekund albo do klikniecia
        { eltsplash::Splash::shownOnce() = true; splash = std::make_unique<eltsplash::Splash> ("v " ELTRON_VERSION); addAndMakeVisible (*splash); splash->setBounds (getLocalBounds()); splash->toFront (false); }
        { Component::SafePointer<EltronEditor> safe (this); Timer::callAfterDelay (7000, [safe] { if (safe != nullptr) safe->startupUpdate(); }); }
    }
    // Nowa wersja: tylko informacja i przycisk otwierajacy strone pobierania. Program sam niczego nie pobiera ani nie instaluje.
    void checkUpdate (bool manual)
    {
        Component::SafePointer<EltronEditor> safe (this);
        updater.start ([safe, manual] (String v)
        {
            if (safe == nullptr) return;
            if (v.isEmpty()) { if (manual) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "NAPIERDALATOR", eltlang::tr ("Nie udało się połączyć ze stroną programu. Sprawdź internet i spróbuj później.")); return; }
            if (! eltupd::isNewer (v, ELTRON_VERSION)) { if (manual) AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "NAPIERDALATOR", eltlang::tr ("Masz najnowszą wersję: ") + ELTRON_VERSION); return; }
            if (eltupd::consent() == 2) safe->installUpdate (v); else safe->offerUpdate (v);
        });
    }
    void offerUpdate (const String& v)
    {
        AlertWindow::showAsync (MessageBoxOptions().withIconType (MessageBoxIconType::InfoIcon).withTitle ("NAPIERDALATOR")
                                    .withMessage (eltlang::tr ("Jest nowa wersja: ") + v + eltlang::tr (". Masz: ") + ELTRON_VERSION + eltlang::tr (".\n\n„Pobierz” otwiera stronę programu w przeglądarce."))
                                    .withButton (eltlang::tr ("Pobierz")).withButton (eltlang::tr ("Później")).withAssociatedComponent (this),
                                [] (int r) { if (r == 1) URL (eltupd::downloadUrl()).launchInDefaultBrowser(); });
    }
    // Samodzielna instalacja (zgoda poziomu 2): pobranie paczki ze strony programu, sprawdzenie sumy SHA-256, podmiana pliku. Kazdy blad = zwykla informacja.
    void installUpdate (const String& v)
    {
        if (installer.busy()) return; Component::SafePointer<EltronEditor> safe (this);
        installer.start (v, File::getSpecialLocation (File::currentExecutableFile), [safe, v] (eltupd::Installer::Result r, File dir)
        {
            if (safe == nullptr) return;
            if (r == eltupd::Installer::installed) { AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "NAPIERDALATOR", eltlang::tr ("Zainstalowano nową wersję: ") + v + eltlang::tr (".\n\nZacznie działać po ponownym uruchomieniu programu (wtyczka: po ponownym uruchomieniu programu muzycznego).")); return; }
            if (r == eltupd::Installer::needAdmin)
            {
                const File bat = dir.getChildFile (eltupd::kTop()).getChildFile ("ZAINSTALUJ_WTYCZKE.bat");
                AlertWindow::showAsync (MessageBoxOptions().withIconType (MessageBoxIconType::InfoIcon).withTitle ("NAPIERDALATOR")
                                            .withMessage (eltlang::tr ("Nowa wersja wtyczki jest pobrana: ") + v + eltlang::tr (".\n\nFolder wtyczek Windows jest chroniony, więc przy instalacji Windows zapyta o zgodę administratora. Nowa wersja zacznie działać po ponownym uruchomieniu programu muzycznego."))
                                            .withButton (eltlang::tr ("Zainstaluj")).withButton (eltlang::tr ("Później")).withAssociatedComponent (safe.getComponent()),
                                        [bat] (int k) { if (k == 1 && bat.existsAsFile()) bat.startAsProcess(); });
                return;
            }
            safe->offerUpdate (v);
        });
    }
    void startupUpdate()
    {
        if (eltupd::startupDone()) return; eltupd::startupDone() = true;
        eltupd::cleanOld (File::getSpecialLocation (File::currentExecutableFile));         // sprzatanie po poprzedniej aktualizacji
        const int c = eltupd::consent(); if (c >= 1) { checkUpdate (false); return; } if (c == 0) return;
        Component::SafePointer<EltronEditor> safe (this);
        AlertWindow::showAsync (MessageBoxOptions().withIconType (MessageBoxIconType::QuestionIcon).withTitle (eltlang::tr ("Nowe wersje"))
                                    .withMessage (eltlang::tr ("Czy program może sam pobierać i instalować nowe wersje?\n\nPrzy uruchomieniu sprawdza wtedy na stronie programu na GitHubie, czy jest nowa wersja, pobiera ją stamtąd i instaluje. Niczego o Tobie nie wysyła. GitHub, jak każda strona w internecie, widzi przy tym adres IP komputera.\n\n„Tylko powiadamiaj” = program tylko powie, że jest nowa wersja. „Nie” = program w ogóle nie łączy się z internetem.\n\nMożna to zmienić w każdej chwili pod przyciskiem „Język / wygląd”."))
                                    .withButton (eltlang::tr ("Tak, aktualizuj")).withButton (eltlang::tr ("Tylko powiadamiaj")).withButton (eltlang::tr ("Nie")).withAssociatedComponent (this),
                                [safe] (int r) { const int lvl = r == 1 ? 2 : (r == 2 ? 1 : 0); eltupd::setConsent (lvl); if (lvl > 0 && safe != nullptr) safe->checkUpdate (false); });
    }
    // Okno zgloszenia bledu: pokazuje kod i dokladnie to, co zostanie wyslane. Wysylka tylko po kliknieciu uzytkownika.
    static void showReport (const eltlog::Report& rp, const String& title, Component* parent)
    {
        const String msg = eltlang::tr ("Kod błędu: ") + rp.code + "\n\n"
            + eltlang::tr ("Możesz wysłać zgłoszenie autorowi, żeby mógł to naprawić. Zgłoszenie zawiera tylko: kod błędu, wersję programu, wersję Windows i techniczny ślad błędu (poniżej). Nie zawiera nagrań, plików ani danych osobowych.\n\nNic nie zostanie wysłane bez Twojego kliknięcia. „Otwórz zgłoszenie” otwiera w przeglądarce stronę programu na GitHubie z gotowym tekstem (potrzebne konto GitHub; zgłoszenie będzie publiczne). „Kopiuj” kopiuje tekst, żeby wkleić go autorowi np. na Facebooku.")
            + "\n\n" + rp.text.substring (0, 900);
        auto* aw = new AlertWindow (title, msg, MessageBoxIconType::NoIcon, parent);
        auto* por = new eltsplash::Portrait(); por->setSize (124, 160); aw->addCustomComponent (por);
        aw->addButton (eltlang::tr ("Otwórz zgłoszenie"), 1); aw->addButton (eltlang::tr ("Kopiuj"), 2); aw->addButton (eltlang::tr ("Nie teraz"), 0, KeyPress (KeyPress::escapeKey));
        aw->enterModalState (true, ModalCallbackFunction::create ([rp, aw, por] (int r)
            { if (r == 1) URL (eltlog::issueUrl (rp)).launchInDefaultBrowser(); else if (r == 2) SystemClipboard::copyTextToClipboard (rp.text); aw->removeCustomComponent (0); delete por; }), true);
    }
    ~EltronEditor() override { stopTimer(); updater.cancel(); installer.cancel(); eqWin.reset(); tunerWin.reset(); gateWin.reset(); pedalWin.reset(); drumWin.reset(); splash.reset(); setLookAndFeel (nullptr); }

    void paint (Graphics& g) override
    {
        eltskin::paintBackground (g, getLocalBounds());
        const bool bm = proc.isBass();
        const auto s = proc.cabSettings(); const int ct = s.cab; const bool real = ct != elt::kCabNone && ct != elt::kCabIR;
        const int spk = real ? jmax (1, elt::cabDefs()[(size_t) ct].speakers) : 1;
        if (bm) { const int bc = jlimit (0, nb::kNumCabs - 1, (int) proc.apvts.getRawParameterValue ("bCab")->load()); const int n = eltbass::kCabSpeakers[bc];
                  eltskin::drawSpeakersAndMic (g, eltskin::grilleRect (cabRect()), jmax (1, n), n > 0, 10.0f - proc.apvts.getRawParameterValue ("bMic")->load(), 1.0f); }
        else eltskin::drawSpeakersAndMic (g, eltskin::grilleRect (cabRect()), spk, real, s.pos, s.dist);
        eltskin::drawVuNeedle (g, headRect(), vuShown);
        auto label = [&g] (const String& t, juce::Rectangle<int> r, Justification j) { g.setColour (Colours::black.withAlpha (0.7f)); g.drawText (t, r.translated (0, 1), j); g.setColour (Colour (0xfff2efe6)); g.drawText (t, r, j); };
        g.setFont (Font (FontOptions (13.0f, Font::bold)));
        const auto pr = panelRect();
        if (bm)
        {
            g.setFont (Font (FontOptions (12.0f, Font::bold)));
            for (int i = 0; i < 8; ++i) label (eltlang::tr (kBassKnobLabels[i]), { bk[i].getX() - 6, bk[i].getY() - 16, bk[i].getWidth() + 12, 16 }, Justification::centred);
            g.setFont (Font (FontOptions (12.5f, Font::bold))); label (eltlang::tr ("PACZKA BASOWA"), { pr.getX() + 20, pr.getY() + 10, 140, 22 }, Justification::centredLeft);
            g.setFont (Font (FontOptions (11.0f, Font::bold))); label (eltlang::tr ("PACZKA"), { bCabBox.getX(), bCabBox.getY() - 15, 150, 14 }, Justification::centredLeft);
            g.setFont (Font (FontOptions (11.5f, Font::bold)));
            for (int i = 8; i < 10; ++i) label (eltlang::tr (kBassKnobLabels[i]), { bk[i].getX() - 6, bk[i].getY() - 14, bk[i].getWidth() + 12, 14 }, Justification::centred);
            g.setColour (Colour (0xffb8b4a8)); g.setFont (Font (FontOptions (12.0f)));
            g.drawFittedText (eltlang::tr ("Tryb BAS: wepnij gitarę basową tak jak gitarę. Bez oktawera – gra to, co grasz. Korektor, analizator i stroik (ma stroje basowe) działają tak samo."),
                              bk[9].getRight() + 14, bk[8].getY() - 6, pr.getRight() - bk[9].getRight() - 28, 92, Justification::centredLeft, 5);
        }
        else {
        for (int i = 0; i < 8; ++i) label (eltlang::tr (kKnobNames[i]).toUpperCase(), { knob[i].getX(), knob[i].getY() - 16, knob[i].getWidth(), 16 }, Justification::centred);
        g.setFont (Font (FontOptions (11.5f, Font::bold))); label (eltlang::tr ("KOLUMNA"), { pr.getX() + 16, pr.getY() + 10, 60, 22 }, Justification::centredLeft);
        g.setFont (Font (FontOptions (11.0f, Font::bold)));
        label (eltlang::tr ("KOLUMNA"), { cabBox.getX(), cabBox.getY() - 15, 150, 14 }, Justification::centredLeft);
        label (eltlang::tr ("MIKROFON 1"), { mic1Box.getX(), mic1Box.getY() - 15, 150, 14 }, Justification::centredLeft);
        label (eltlang::tr ("MIKROFON 2"), { mic2Box.getX(), mic2Box.getY() - 15, 150, 14 }, Justification::centredLeft);
        g.setFont (Font (FontOptions (11.5f, Font::bold)));
        for (int i = 8; i < 14; ++i) label (eltlang::tr (kCabKnobLabels[i - 8]), { knob[i].getX() - 6, knob[i].getY() - 14, knob[i].getWidth() + 12, 14 }, Justification::centred);
        }
        paintCurve (g, curveRect());
        eltskin::drawDedication (g, { 20, 762, 760, 66 });
        g.setColour (Colour (0xffa8a49a)); g.setFont (Font (FontOptions (11.0f)));
        g.setFont (Font (FontOptions (10.0f))); g.drawText (eltlang::tr (eltskin::kRightsShort) + eltlang::tr ("  •  freeware"), 16, 66, 336, 14, Justification::centredLeft);
        g.setColour (Colour (0xffff5a3c)); g.setFont (Font (FontOptions (12.0f, Font::bold)));
        g.drawText (eltlang::tr ("WERSJA ") + ELTRON_VERSION, 340, 66, 206, 14, Justification::centredRight);
    }
    void resized() override
    {
        presetBox.setBounds (16, 8, 400, 26); prevBtn.setBounds (420, 8, 28, 26); nextBtn.setBounds (450, 8, 28, 26);
        saveBtn.setBounds (486, 8, 76, 26); delBtn.setBounds (566, 8, 66, 26); irBtn.setBounds (640, 8, 144, 26);
        if (standalone) { bassBtn.setBounds (16, 38, 92, 24); modelBox.setBounds (112, 38, 190, 24); boostBox.setBounds (306, 38, 148, 24); audioBtn.setBounds (458, 38, 148, 24); }
        else { bassBtn.setBounds (16, 38, 92, 24); modelBox.setBounds (112, 38, 262, 24); boostBox.setBounds (378, 38, 226, 24); }
        bHeadBox.setBounds (modelBox.getBounds().withRight (boostBox.getRight())); fbLink.setBounds (610, 38, 174, 24); aboutBtn.setBounds (664, 64, 120, 18); optBtn.setBounds (552, 64, 108, 18);
        const auto h = headRect(); const int w = (h.getWidth() - 36) / 8;
        for (int i = 0; i < 8; ++i) knob[i].setBounds (h.getX() + 18 + i * w + 2, h.getY() + 90, w - 4, 122);
        const auto pr = panelRect();
        eqBtn.setBounds (pr.getRight() - 82, pr.getY() + 9, 66, 24); tunerBtn.setBounds (pr.getRight() - 134, pr.getY() + 9, 50, 24); gateBtn.setBounds (pr.getRight() - 192, pr.getY() + 9, 56, 24); pedalBtn.setBounds (pr.getRight() - 276, pr.getY() + 9, 82, 24); drumBtn.setBounds (pr.getRight() - 348, pr.getY() + 9, 70, 24);
        cabBox.setBounds (pr.getX() + 14, pr.getY() + 52, pr.getWidth() - 28, 24);
        mic1Box.setBounds (pr.getX() + 14, pr.getY() + 96, (pr.getWidth() - 36) / 2, 24);
        mic2Box.setBounds (pr.getX() + 22 + (pr.getWidth() - 36) / 2, pr.getY() + 96, (pr.getWidth() - 36) / 2, 24);
        const int kw = (pr.getWidth() - 20) / 6;
        for (int i = 0; i < 6; ++i) knob[8 + i].setBounds (pr.getX() + 10 + i * kw, pr.getY() + 146, kw, 92);
        for (int i = 0; i < 8; ++i) bk[i].setBounds (knob[i].getBounds());
        bCabBox.setBounds (cabBox.getBounds()); bk[8].setBounds (pr.getX() + 14, pr.getY() + 122, 84, 110); bk[9].setBounds (pr.getX() + 104, pr.getY() + 122, 84, 110);
    }
private:
    juce::Rectangle<int> headRect() const { return { 20, 104, 760, 228 }; }
    juce::Rectangle<int> cabRect() const { return { 20, 352, 300, 400 }; }
    juce::Rectangle<int> panelRect() const { return { 336, 352, 444, 400 }; }
    juce::Rectangle<int> curveRect() const { auto pr = panelRect(); return { pr.getX() + 14, pr.getY() + 250, pr.getWidth() - 28, pr.getHeight() - 264 }; }

    void paintCurve (Graphics& g, juce::Rectangle<int> rc)
    {
        const auto r = rc.toFloat();
        auto xOf = [&] (double f) { return r.getX() + 4.0f + (float) (std::log10 (f / 20.0) / 3.0) * (r.getWidth() - 8.0f); };
        auto yOf = [&] (double db) { return r.getCentreY() - (float) (db / 24.0) * (r.getHeight() * 0.5f - 6.0f); };
        g.setFont (Font (FontOptions (10.0f)));
        for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
        { g.setColour (Colours::white.withAlpha (0.07f)); g.drawVerticalLine ((int) xOf (f), r.getY() + 2, r.getBottom() - 2);
          g.setColour (Colour (0xff6a6a70)); g.drawText (f >= 1000.0 ? String ((int) (f / 1000)) + "k" : String ((int) f), (int) xOf (f) - 14, (int) r.getBottom() - 13, 28, 11, Justification::centred); }
        for (double db : { -12.0, 0.0, 12.0 }) { g.setColour (Colours::white.withAlpha (db == 0.0 ? 0.15f : 0.06f)); g.drawHorizontalLine ((int) yOf (db), r.getX() + 2, r.getRight() - 2); }
        if (curve.isEmpty()) { g.setColour (Colour (0xff8c8c92)); g.drawText (curveNote, rc, Justification::centred); return; }
        Path p; for (int i = 0; i < curve.size(); ++i) { const float x = r.getX() + 4.0f + (float) i / (float) (curve.size() - 1) * (r.getWidth() - 8.0f), y = jlimit (r.getY() + 2, r.getBottom() - 2, yOf (curve[i]));
                                                         if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
        g.setColour (Colour (0x40e8301f)); { Path fill (p); fill.lineTo (r.getRight() - 4, r.getBottom() - 2); fill.lineTo (r.getX() + 4, r.getBottom() - 2); fill.closeSubPath(); g.fillPath (fill); }
        g.setColour (Colour (0xffff5a3c)); g.strokePath (p, PathStrokeType (2.0f));
        g.setColour (Colour (0xffb8b4a8)); g.drawText (bassShown ? eltlang::tr ("charakterystyka paczki basowej") : eltlang::tr ("charakterystyka kolumny + mikrofonów"), rc.reduced (8, 4), Justification::topLeft);
    }
    void timerCallback() override
    {
        {   // miernik: szybki atak, wolne opadanie
            const float pk = proc.outPeak.exchange (0.0f), tgt = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (pk, -60.0f) + 36.0f) / 36.0f);
            const float nv = tgt > vuShown ? vuShown + (tgt - vuShown) * 0.6f : vuShown + (tgt - vuShown) * 0.12f;
            if (std::abs (nv - vuShown) > 0.002f) { vuShown = nv; repaint (eltskin::vuRect (headRect())); }
        }
        const bool bm = proc.isBass();
        if (bm != bassShown)
        {
            bassShown = bm; curveValid = false; bassBtn.setButtonText (eltlang::tr (bm ? "Tryb: BAS" : "Tryb: GITARA"));
            for (int i = 0; i < 14; ++i) knob[i].setVisible (! bm); for (auto& k : bk) k.setVisible (bm);
            for (auto* c : std::initializer_list<Component*> { &modelBox, &boostBox, &cabBox, &mic1Box, &mic2Box }) c->setVisible (! bm);
            bHeadBox.setVisible (bm); bCabBox.setVisible (bm); irBtn.setEnabled (! bm); repaint();
        }
        if (presetBox.getSelectedId() > 0 && presetBox.getSelectedId() < 1000 && presetBox.getSelectedId() - 1 != proc.getCurrentProgram()) presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
        if (bm)
        {
            const int bc = (int) proc.apvts.getRawParameterValue ("bCab")->load(); const float mc = proc.apvts.getRawParameterValue ("bMic")->load();
            if (bc == shownBCab && mc == shownBMic && curveValid) return;
            shownBCab = bc; shownBMic = mc; curveValid = true; curve.clear();
            std::vector<double> fr; for (int i = 0; i < 160; ++i) fr.push_back (20.0 * std::pow (1000.0, i / 159.0));
            for (float v : eltbass::cabCurveDb (bc, mc * 0.1f, fr, 48000.0)) curve.add (v);
            repaint(); return;
        }
        const auto s = proc.cabSettings(); const float lc = proc.apvts.getRawParameterValue ("lowCut")->load(), hc = proc.apvts.getRawParameterValue ("highCut")->load();
        if (shown == s && lc == shownLc && hc == shownHc && curveValid) return;
        shown = s; shownLc = lc; shownHc = hc; curveValid = true; curve.clear();
        if (s.cab == elt::kCabNone) curveNote = eltlang::tr ("Bez kolumny - sygnał prosto z głowy");
        else if (s.cab == elt::kCabIR) curveNote = proc.irPath.isEmpty() ? eltlang::tr ("Własna IR - kliknij „Wczytaj IR…”") : eltlang::tr ("Własna IR: ") + File (proc.irPath).getFileName();
        else
        {
            const double sr = 48000.0; elt::Biquad lcF, hcF; lcF.highPass (sr, elt::lowCutHz (lc)); hcF.lowPass (sr, jmin (20000.0, elt::highCutHz (hc)));
            const bool useLc = elt::lowCutHz (lc) > 20.5, useHc = elt::highCutHz (hc) < 19500.0;
            std::vector<double> fr; for (int i = 0; i < 160; ++i) fr.push_back (20.0 * std::pow (1000.0, i / 159.0));
            const auto db = elt::cabCurveDb (s, fr, sr);
            for (int i = 0; i < 160; ++i)
            {
                const double w = 2.0 * MathConstants<double>::pi * fr[(size_t) i] / sr; double m = Decibels::decibelsToGain (db[(size_t) i], -120.0);
                if (useLc) m *= std::pow (lcF.magnitude (w), 2.0); if (useHc) m *= std::pow (hcF.magnitude (w), 2.0);
                curve.add ((float) Decibels::gainToDecibels (m, -60.0));
            }
        }
        if (presetBox.getSelectedId() > 0 && presetBox.getSelectedId() < 1000 && presetBox.getSelectedId() - 1 != proc.getCurrentProgram()) presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
        repaint();
    }
    void refreshPresets()
    {
        users = UserPresets::names(); presetBox.clear (dontSendNotification);
        presetBox.addSectionHeading ("STAY BRUTAL"); presetBox.addItem (eltlang::tr (elt::kPresets[elt::kNumPresets - 1].name), elt::kNumPresets);
        presetBox.addSectionHeading (eltlang::tr ("NOKAUT"));
        for (int i = elt::kNumClassicPresets; i < elt::kNumClassicPresets + 8; ++i) presetBox.addItem (eltlang::tr (elt::kPresets[i].name), i + 1);
        presetBox.addSectionHeading (eltlang::tr ("KAPELE – mięsisty death metal"));
        for (int i = elt::kNumClassicPresets + 8; i < elt::kNumPresets - 1; ++i) presetBox.addItem (eltlang::tr (elt::kPresets[i].name), i + 1);
        presetBox.addSectionHeading (eltlang::tr ("BAS – prawdziwa gitara basowa"));
        for (int i = 0; i < eltbass::kNumPresets; ++i) presetBox.addItem (eltlang::tr (eltbass::kPresets[i].name), elt::kNumPresets + i + 1);
        presetBox.addSectionHeading (eltlang::tr ("Klasyczne"));
        for (int i = 0; i < elt::kNumClassicPresets; ++i) presetBox.addItem (eltlang::tr (elt::kPresets[i].name), i + 1);
        if (users.size() > 0) { presetBox.addSectionHeading (eltlang::tr ("Własne")); for (int i = 0; i < users.size(); ++i) presetBox.addItem (users[i], 1000 + i); }
    }
    void choosePreset()
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1000) { if (id - 1000 < users.size()) if (auto x = UserPresets::get (users[id - 1000])) proc.setStateXml (*x); }
        else if (id >= 1) proc.applyPreset (id - 1);
    }
    void step (int d)
    {
        // kolejnosc jak na liscie: najpierw NOKAUT, potem klasyczne
        Array<int> order; order.add (elt::kNumPresets - 1); for (int i = elt::kNumClassicPresets; i < elt::kNumPresets + eltbass::kNumPresets; ++i) if (i != elt::kNumPresets - 1) order.add (i); for (int i = 0; i < elt::kNumClassicPresets; ++i) order.add (i);
        int pos = order.indexOf (proc.getCurrentProgram()); pos = (pos + d + order.size()) % order.size();
        presetBox.setSelectedId (order[pos] + 1, sendNotificationSync);
    }
    void askName()
    {
        auto* aw = new AlertWindow (eltlang::tr ("Zapisz preset"), eltlang::tr ("Nazwa presetu (istniejąca nazwa zostanie nadpisana):"), MessageBoxIconType::NoIcon, this);
        aw->addTextEditor ("n", ""); aw->addButton (eltlang::tr ("Zapisz"), 1, KeyPress (KeyPress::returnKey)); aw->addButton (eltlang::tr ("Anuluj"), 0, KeyPress (KeyPress::escapeKey));
        Component::SafePointer<EltronEditor> safe (this);
        aw->enterModalState (true, new FnCb ([safe, aw] (int r)
        {
            if (r != 1 || safe == nullptr) return;
            const auto nm = aw->getTextEditorContents ("n").trim(); if (nm.isEmpty()) return;
            UserPresets::put (nm, *safe->proc.stateXml()); safe->refreshPresets();
            const int idx = safe->users.indexOf (nm); if (idx >= 0) safe->presetBox.setSelectedId (1000 + idx, dontSendNotification);
        }), true);
    }

    EltronProcessor& proc; eltskin::KnobLAF laf;
    ComboBox modelBox, boostBox, cabBox, mic1Box, mic2Box, presetBox; TextButton prevBtn, nextBtn, saveBtn, delBtn, irBtn, aboutBtn, audioBtn, eqBtn, tunerBtn, bassBtn, gateBtn, optBtn; int chosenLang = eltlang::lang(); std::unique_ptr<eltgate::GateWindow> gateWin; std::unique_ptr<eltsplash::Splash> splash; eltupd::Checker updater; eltupd::Installer installer; TextButton pedalBtn, drumBtn; std::unique_ptr<eltdrumui::DrumWindow> drumWin; std::unique_ptr<eltpedal::PedalWindow> pedalWin; ComboBox bHeadBox, bCabBox; Slider bk[10];
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> bAtt[10]; std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> aBHead, aBCab; std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> aBass;
    bool bassShown = false; int shownBCab = -1; float shownBMic = -1; std::unique_ptr<elteq::EqWindow> eqWin; std::unique_ptr<elttuner::TunerWindow> tunerWin; bool standalone = false; float vuShown = 0.0f; HyperlinkButton fbLink;
    Slider knob[14]; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att[14];
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> aModel, aBoost, aCab, aMic1, aMic2;
    std::unique_ptr<FileChooser> chooser; StringArray users;
    elt::CabSettings shown; float shownLc = -1, shownHc = -1; bool curveValid = false; Array<float> curve; String curveNote;
};

AudioProcessorEditor* EltronProcessor::createEditor() { return new EltronEditor (*this); }

#ifndef ELTRON_NO_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EltronProcessor(); }
#endif
