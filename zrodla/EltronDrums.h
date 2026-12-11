// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRON 100 - automat perkusyjny: gra rytm z siatki krokow (programowanie) albo z pliku MIDI, w petli.
// Dzwiek: wbudowane bebny (EltronDrumDSP.h) albo wlasna wtyczka perkusyjna VST3 uzytkownika.
// Tempo: wlasne (przycisk Start) albo z programu muzycznego, w ktorym dziala wtyczka.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "EltronDrumDSP.h"
#include "EltronFx.h"
#include <thread>
#include <chrono>

namespace eltdrums
{
using namespace juce;
static constexpr int kPieces = nd::dCount, kStepsPerBar = 16, kMaxBars = 4, kMaxSteps = kStepsPerBar * kMaxBars, kTicks = 960, kMaxEvents = 20000;
static constexpr int modeGrid = 0, modeMidi = 1, srcBuiltIn = 0, srcPlugin = 1;
static const int kVel[4] = { 0, 62, 100, 127 };                              // krok: wylaczony / cicho / normalnie / akcent

struct Ev { int tick; uint8 note, vel; };
struct MidiSeq { std::vector<Ev> ev; int lenTicks = 4 * kTicks, beatsPerBar = 4; double fileBpm = 0.0; };

// Gotowe rytmy na poczatek (1 takt, 16 krokow): x = uderzenie, X = akcent, o = cicho
struct Starter { const char* name; struct Row { int piece; const char* steps; } rows[5]; };
static const Starter kStarters[] = {
    { "Rock prosty",              { { nd::dKick, "x.......x.x....." }, { nd::dSnare, "....X.......X..." }, { nd::dHatC,  "x.x.x.x.x.x.x.x." }, { nd::dCrash1, "X..............." }, { -1, "" } } },
    { "Thrash (skank)",           { { nd::dKick, "x...x...x...x..." }, { nd::dSnare, "..X...X...X...X." }, { nd::dHatC,  "x.x.x.x.x.x.x.x." }, { -1, "" }, { -1, "" } } },
    { "D-beat",                   { { nd::dKick, "x..x..x.x..x..x." }, { nd::dSnare, "....X.......X..." }, { nd::dHatO,  "x.x.x.x.x.x.x.x." }, { -1, "" }, { -1, "" } } },
    { "Podwójna stopa",           { { nd::dKick, "xxxxxxxxxxxxxxxx" }, { nd::dSnare, "....X.......X..." }, { nd::dRide,  "x...x...x...x..." }, { nd::dCrash1, "X..............." }, { -1, "" } } },
    { "Blast beat",               { { nd::dKick, "x.x.x.x.x.x.x.x." }, { nd::dSnare, ".x.x.x.x.x.x.x.x" }, { nd::dHatC,  "x.x.x.x.x.x.x.x." }, { -1, "" }, { -1, "" } } },
    { "Blast beat (bomba)",       { { nd::dKick, "xxxxxxxxxxxxxxxx" }, { nd::dSnare, "x.x.x.x.x.x.x.x." }, { nd::dRide,  "x.x.x.x.x.x.x.x." }, { nd::dChina,  "X.......X......." }, { -1, "" } } },
    { "Wolny, ciężki (doom)",     { { nd::dKick, "x.........x....." }, { nd::dSnare, "........X......." }, { nd::dRide,  "x...x...x...x..." }, { nd::dChina,  "X..............." }, { -1, "" } } } };
static const int kNumStarters = (int) (sizeof (kStarters) / sizeof (kStarters[0]));

// Zaufane wtyczki: sciezka wtyczki VST3 zapisana w projekcie jest wczytywana sama tylko wtedy, gdy uzytkownik wczesniej
// sam wybral ten plik na tym komputerze. Dzieki temu cudzy projekt nie moze kazac wczytac dowolnego pliku z dysku.
struct Trusted
{
    static File file() { auto d = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("NAPIERDALATOR Eltron 100"); d.createDirectory(); return d.getChildFile ("zaufane_wtyczki.txt"); }
    static StringArray all() { StringArray a; a.addLines (file().loadFileAsString()); a.removeEmptyStrings(); return a; }
    static bool has (const String& path) { return path.isNotEmpty() && all().contains (path, true); }
    static void add (const String& path) { auto a = all(); if (path.isNotEmpty() && ! a.contains (path, true)) { a.add (path); while (a.size() > 50) a.remove (0); file().replaceWithText (a.joinIntoString ("\n")); } }
    static bool pathLooksOk (const String& path)
    {
        const String t = path.trim();
        if (t.isEmpty() || t.length() > 1024 || t.startsWith ("\\\\") || t.startsWith ("//") || ! File::isAbsolutePath (t)) return false;
        return t.endsWithIgnoreCase (".vst3");
    }
};

class Machine
{
public:
    // ---- ustawienia (zmienia okno, czyta watek dzwieku)
    std::atomic<bool> on { false }, playing { false }, sync { true }, roomOn { true };
    std::atomic<float> bpm { 120.0f }, vol { 0.8f }, roomMix { 0.25f }, swing { 0.0f }, humanize { 0.15f };
    std::atomic<int> kit { 2 }, mode { modeGrid }, bars { 1 }, source { srcBuiltIn };
    std::atomic<uint8> grid[kPieces][kMaxSteps];
    std::atomic<int> curStep { -1 }, version { 1 }; std::atomic<bool> hostPlaying { false }, hostValid { false }; std::atomic<float> hostBpm { 0.0f };
    String midiName, pluginPath, pluginName, pluginError, pluginDetail;                    // tylko watek wiadomosci

    Machine() { for (auto& r : grid) for (auto& c : r) c = 0; applyStarter (4, false); fm.addFormat (new VST3PluginFormat()); startWorker(); }
    ~Machine() { alive->store (false); wake.signal(); stopBuilder(); closePluginEditor(); const SpinLock::ScopedLockType l (plugLock); plugin.reset(); }

    // ---- przygotowanie
    void prepare (double sr, int maxBlock)
    {
        fs = sr; blockCap = jlimit (16, 8192, maxBlock); dsp.prepare (sr); dsp.rateBase = (float) (48000.0 / sr);
        tl.assign ((size_t) blockCap, 0.0f); tr.assign ((size_t) blockCap, 0.0f); pos = 0.0; wasPlaying = false; offCount = 0;
        { const SpinLock::ScopedLockType l (plugLock); if (plugin != nullptr) { plugin->releaseResources(); setupPlugin (*plugin); } }
    }
    void latencyCompensation (int samples) { latency = jmax (0, samples); }
    bool kitReady() const { return builtKit.load() == kit.load(); }
    void buildNow() { const int k = kit.load(); nd::Synth s (48000.0); auto b = s.build (k); { const SpinLock::ScopedLockType l (bankLock); pending = b; pendingKit = k; } }      // testy

    // ---- dzwiek: dodaje bebny do l/r (r moze byc nullptr = mono)
    struct HostPos { bool valid = false, playing = false; double ppq = 0.0, bpm = 120.0; };
    void process (float* l, float* r, int total, const HostPos& hp)
    {
        hostValid = hp.valid; hostPlaying = hp.playing; hostBpm = (float) hp.bpm;
        if (! on.load()) { if (wasOn) { wasOn = false; dsp.reset(); allNotesOff = true; } return; }
        wasOn = true;
        { const SpinLock::ScopedTryLockType tlk (bankLock); if (tlk.isLocked() && pending != nullptr && pendingKit == kit.load()) { std::swap (dsp.synthBank, pending); builtKit = pendingKit; } }
        double hostBeat = hp.ppq;
        for (int off = 0; off < total; off += blockCap)
        {
            const int n = jmin (blockCap, total - off); const bool useHost = sync.load() && hp.valid;
            const double tempo = jlimit (30.0, 400.0, useHost ? (std::isfinite (hp.bpm) && hp.bpm > 1.0 ? hp.bpm : 120.0) : (double) bpm.load());
            const double bps = tempo / 60.0 / fs; const bool play = useHost ? hp.playing : playing.load();
            if (play && ! wasPlaying && ! useHost) pos = 0.0;
            if (! play && wasPlaying) allNotesOff = true;
            wasPlaying = play; midi.clear();
            if (offCount > 0) { for (int i = 0; i < offCount; ++i) midi.addEvent (MidiMessage::noteOff (10, offNotes[i]), 0); offCount = 0; }
            if (allNotesOff) { allNotesOff = false; midi.addEvent (MidiMessage::allNotesOff (10), 0); }
            if (play)
            {
                double b0 = useHost ? hostBeat - (double) latency * bps : pos; if (! std::isfinite (b0)) b0 = 0.0;
                schedule (b0, b0 + n * bps, bps, n);
                if (useHost) hostBeat += n * bps; else { pos += n * bps; const double len = loopBeats(); if (pos >= len * 64.0) pos = std::fmod (pos, len); }
            }
            else curStep = -1;
            pumpAudition();
            render (l + off, r != nullptr ? r + off : nullptr, n);
        }
    }

    // ---- siatka
    int totalSteps() const { return jlimit (1, kMaxBars, bars.load()) * kStepsPerBar; }
    void setStep (int piece, int step, int level) { if (piece < 0 || piece >= kPieces || step < 0 || step >= kMaxSteps) return; grid[piece][step] = (uint8) jlimit (0, 3, level); ++version; }
    int step (int piece, int st) const { return (piece < 0 || piece >= kPieces || st < 0 || st >= kMaxSteps) ? 0 : (int) grid[piece][st].load(); }
    void clearGrid() { for (auto& r : grid) for (auto& c : r) c = 0; ++version; }
    void applyStarter (int idx, bool bump = true)
    {
        const auto& st = kStarters[jlimit (0, kNumStarters - 1, idx)]; for (auto& r : grid) for (auto& c : r) c = 0;
        for (auto& row : st.rows) if (row.piece >= 0) for (int b = 0; b < kMaxBars; ++b) for (int i = 0; i < kStepsPerBar && row.steps[i] != 0; ++i)
        { const char ch = row.steps[i]; if (b > 0 && row.piece >= nd::dCrash1 && row.piece != nd::dRide) continue; grid[row.piece][b * kStepsPerBar + i] = (uint8) (ch == 'X' ? 3 : ch == 'x' ? 2 : ch == 'o' ? 1 : 0); }
        if (bump) ++version;
    }
    void audition (int piece, int vel = 110) { if (piece < 0 || piece >= kPieces) return; int s1, n1, s2, n2; audFifo.prepareToWrite (1, s1, n1, s2, n2); if (n1 > 0) audBuf[s1] = (nd::kMidi[piece] << 8) | jlimit (1, 127, vel); audFifo.finishedWrite (n1); }

    // ---- plik MIDI
    static std::shared_ptr<MidiSeq> readMidi (InputStream& in, String& err)
    {
        MidiFile mf; if (! mf.readFrom (in)) { err = "Nie udało się odczytać pliku MIDI."; return {}; }
        const int tf = mf.getTimeFormat(); if (tf <= 0 || tf > 30000) { err = "Ten plik MIDI ma zapis czasu, którego automat nie obsługuje (SMPTE)."; return {}; }
        auto seq = std::make_shared<MidiSeq>(); double lastBeat = 0.0; bool gotTempo = false, gotSig = false;
        for (int t = 0; t < mf.getNumTracks() && t < 256; ++t)
        {
            const auto* tr = mf.getTrack (t); if (tr == nullptr) continue;
            for (int i = 0; i < tr->getNumEvents(); ++i)
            {
                const auto& m = tr->getEventPointer (i)->message; const double beat = m.getTimeStamp() / (double) tf; if (! std::isfinite (beat) || beat < 0.0 || beat > 100000.0) continue;
                if (m.isTempoMetaEvent() && ! gotTempo) { const double spq = m.getTempoSecondsPerQuarterNote(); if (spq > 0.05 && spq < 3.0) { seq->fileBpm = 60.0 / spq; gotTempo = true; } }
                else if (m.isTimeSignatureMetaEvent() && ! gotSig) { int num = 4, den = 4; m.getTimeSignatureInfo (num, den); if (num >= 1 && num <= 32 && den >= 1 && den <= 32) { seq->beatsPerBar = jlimit (1, 32, (int) std::lround (num * 4.0 / den)); gotSig = true; } }
                else if (m.isNoteOn() && m.getVelocity() > 0 && nd::pieceFromMidi (m.getNoteNumber()) >= 0 && (int) seq->ev.size() < kMaxEvents)
                { seq->ev.push_back ({ (int) std::lround (beat * kTicks), (uint8) m.getNoteNumber(), (uint8) m.getVelocity() }); lastBeat = jmax (lastBeat, beat); }
            }
        }
        if (seq->ev.empty()) { err = "W tym pliku MIDI nie ma nut perkusyjnych (standard General MIDI)."; return {}; }
        finishSeq (*seq, lastBeat); return seq;
    }
    static void finishSeq (MidiSeq& s, double lastBeat)
    {
        std::stable_sort (s.ev.begin(), s.ev.end(), [] (const Ev& a, const Ev& b) { return a.tick < b.tick; });
        const int bpb = jlimit (1, 32, s.beatsPerBar); const int barsN = jmax (1, (int) std::floor ((lastBeat + 0.02) / bpb) + 1); s.lenTicks = jlimit (kTicks, 2000000000 / 2, barsN * bpb * kTicks);
    }
    bool loadMidiFile (const File& f, String& err)
    {
        if (! f.existsAsFile() || ! (f.hasFileExtension ("mid") || f.hasFileExtension ("midi"))) { err = "To nie jest plik MIDI (.mid)."; return false; }
        if (f.getSize() > 4 * 1024 * 1024) { err = "Plik MIDI jest za duży (ponad 4 MB)."; return false; }
        FileInputStream in (f); if (! in.openedOk()) { err = "Nie udało się otworzyć pliku."; return false; }
        auto s = readMidi (in, err); if (s == nullptr) return false;
        setSeq (s); midiName = f.getFileName().substring (0, 120); mode = modeMidi; if (s->fileBpm > 0.0) bpm = (float) jlimit (40.0, 300.0, s->fileBpm); ++version; return true;
    }
    void setSeq (std::shared_ptr<MidiSeq> s) { const SpinLock::ScopedLockType l (seqLock); seqPending = std::move (s); seqDirty = true; seqUi = seqPending; }
    std::shared_ptr<MidiSeq> seqForUi() const { return seqUi; }
    bool hasMidi() const { return seqUi != nullptr && ! seqUi->ev.empty(); }
    // przeniesienie pliku MIDI do siatki (do 4 taktow 4/4, wyrownanie do szesnastek)
    bool midiToGrid()
    {
        auto s = seqUi; if (s == nullptr || s->ev.empty()) return false;
        clearGrid(); const int stepTicks = kTicks / 4; int maxStep = 0;
        for (auto& e : s->ev) { const int st = (int) std::lround ((double) e.tick / stepTicks); const int p = nd::pieceFromMidi (e.note); if (p < 0 || st < 0 || st >= kMaxSteps) continue; grid[p][st] = (uint8) (e.vel >= 118 ? 3 : e.vel >= 80 ? 2 : 1); maxStep = jmax (maxStep, st); }
        bars = maxStep < 16 ? 1 : maxStep < 32 ? 2 : 4; mode = modeGrid; ++version; return true;
    }
    bool saveGridAsMidi (const File& f) const
    {
        MidiMessageSequence sq; const int n = totalSteps(); const int stepTicks = kTicks / 4;
        sq.addEvent (MidiMessage::tempoMetaEvent ((int) std::lround (60000000.0 / jlimit (40.0, 300.0, (double) bpm.load()))), 0.0); sq.addEvent (MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
        for (int st = 0; st < n; ++st) for (int p = 0; p < kPieces; ++p) if (const int lv = step (p, st)) { sq.addEvent (MidiMessage::noteOn (10, nd::kMidi[p], (uint8) kVel[lv]), st * stepTicks); sq.addEvent (MidiMessage::noteOff (10, nd::kMidi[p]), st * stepTicks + stepTicks / 2); }
        sq.addEvent (MidiMessage::endOfTrack(), n * stepTicks); sq.updateMatchedPairs();
        MidiFile mf; mf.setTicksPerQuarterNote (kTicks); mf.addTrack (sq); f.deleteFile(); FileOutputStream out (f); return out.openedOk() && mf.writeTo (out);
    }

    // ---- wlasna wtyczka perkusyjna VST3 (tylko watek wiadomosci)
    bool loadPlugin (const String& path, String& err, const MemoryBlock* state = nullptr)
    {
        pluginError.clear(); pluginDetail.clear();
        if (! Trusted::pathLooksOk (path) || ! File (path).exists()) { err = "Nie znaleziono pliku wtyczki VST3."; pluginError = err; return false; }
        OwnedArray<PluginDescription> found; for (auto* f : fm.getFormats()) if (f->fileMightContainThisPluginType (path)) f->findAllTypesForFile (found, path);
        if (found.isEmpty()) { err = "Ten plik nie jest wtyczką VST3, którą da się wczytać."; pluginError = err; return false; }
        const PluginDescription* d = found[0]; for (auto* x : found) if (x->isInstrument) { d = x; break; }
        String e2; auto inst = fm.createPluginInstance (*d, fs, blockCap, e2);
        if (inst == nullptr) { err = "Wtyczka nie dała się uruchomić."; pluginError = err; pluginDetail = e2.substring (0, 200); return false; }
        setupPlugin (*inst); if (state != nullptr && state->getSize() > 0) inst->setStateInformation (state->getData(), (int) state->getSize());
        closePluginEditor();
        std::unique_ptr<AudioPluginInstance> old; { const SpinLock::ScopedLockType l (plugLock); old = std::move (plugin); plugin = std::move (inst); }
        old.reset(); pluginPath = path; pluginName = d->name.substring (0, 80); allNotesOff = true; ++version; return true;
    }
    void unloadPlugin() { closePluginEditor(); std::unique_ptr<AudioPluginInstance> old; { const SpinLock::ScopedLockType l (plugLock); old = std::move (plugin); } old.reset(); pluginPath.clear(); pluginName.clear(); source = srcBuiltIn; ++version; }
    bool hasPlugin() const { return plugin != nullptr; }
    void showPluginEditor (Component* near)
    {
        if (plugin == nullptr) return;
        if (plugWin == nullptr)
        {
            auto* ed = plugin->hasEditor() ? plugin->createEditorIfNeeded() : nullptr; if (ed == nullptr) return;
            struct W : DocumentWindow { W (const String& t) : DocumentWindow (t, Colour (0xff0a0e1a), DocumentWindow::closeButton) {} void closeButtonPressed() override { setVisible (false); } };
            plugWin = std::make_unique<W> (pluginName); plugWin->setUsingNativeTitleBar (true); plugWin->setContentNonOwned (ed, true); plugWin->setResizable (ed->isResizable(), false);
            if (near != nullptr) plugWin->centreAroundComponent (near, plugWin->getWidth(), plugWin->getHeight());
        }
        plugWin->setVisible (true); plugWin->toFront (true);
    }
    void closePluginEditor() { if (plugWin != nullptr) { plugWin->clearContentComponent(); plugWin.reset(); } if (plugin != nullptr) if (auto* ed = plugin->getActiveEditor()) delete ed; }

    // ---- zapis / odczyt (stan wtyczki)
    void save (XmlElement& x) const
    {
        String s; s << "1|" << (on.load() ? 1 : 0) << "|" << (sync.load() ? 1 : 0) << "|" << String (bpm.load(), 2) << "|" << String (vol.load(), 3) << "|" << kit.load() << "|" << String (roomMix.load(), 3) << "|" << mode.load()
          << "|" << bars.load() << "|" << String (swing.load(), 3) << "|" << source.load() << "|" << String (humanize.load(), 3) << "|" << (roomOn.load() ? 1 : 0);
        x.setAttribute ("drums", s);
        String g; for (int p = 0; p < kPieces; ++p) { if (p > 0) g << ","; for (int st = 0; st < kMaxSteps; ++st) g << (int) grid[p][st].load(); }
        x.setAttribute ("drumGrid", g);
        if (auto sq = seqUi) { std::string m = std::to_string (sq->lenTicks) + "|" + std::to_string (sq->beatsPerBar) + "|" + std::to_string ((int) std::lround (sq->fileBpm * 1000.0)) + "|"; m.reserve (m.size() + sq->ev.size() * 14);
                               for (auto& e : sq->ev) { m += std::to_string (e.tick); m += ':'; m += std::to_string ((int) e.note); m += ':'; m += std::to_string ((int) e.vel); m += ','; } x.setAttribute ("drumMidi", String (m)); x.setAttribute ("drumMidiName", midiName); }
        if (pluginPath.isNotEmpty()) { x.setAttribute ("drumPlugin", pluginPath); if (plugin != nullptr) { MemoryBlock mb; plugin->getStateInformation (mb); if (mb.getSize() > 0 && mb.getSize() < 3 * 1024 * 1024) x.setAttribute ("drumPluginState", mb.toBase64Encoding()); } }
    }
    // odczyt ustawien i rytmu - bezpieczny w kazdym watku; wtyczke VST3 wczytuje osobno loadSavedPlugin() w watku wiadomosci
    void load (const XmlElement& x)
    {
        const auto p = StringArray::fromTokens (eltfx::cleanSettingsText (x.getStringAttribute ("drums")), "|", "");
        auto num = [&] (int i, float def) { if (i >= p.size()) return def; const float v = p[i].getFloatValue(); return std::isfinite (v) ? v : def; };
        on = num (1, 0) > 0.5f; sync = num (2, 1) > 0.5f; bpm = jlimit (40.0f, 300.0f, num (3, 120)); vol = jlimit (0.0f, 1.5f, num (4, 0.8f)); kit = jlimit (0, nd::kNumKits - 1, (int) num (5, 2)); roomMix = jlimit (0.0f, 1.0f, num (6, 0.25f));
        mode = jlimit (0, 1, (int) num (7, 0)); bars = jlimit (1, kMaxBars, (int) num (8, 1)); if (bars.load() == 3) bars = 4; swing = jlimit (0.0f, 0.6f, num (9, 0)); source = jlimit (0, 1, (int) num (10, 0)); humanize = jlimit (0.0f, 1.0f, num (11, 0.15f)); roomOn = num (12, 1) > 0.5f;
        playing = false;
        if (x.hasAttribute ("drumGrid"))
        {
            const String g = eltfx::cleanSettingsText (x.getStringAttribute ("drumGrid")); const char* raw = g.toRawUTF8(); int pc = 0, st = 0; for (auto& r : grid) for (auto& c : r) c = 0;
            for (size_t i = 0; raw[i] != 0 && pc < kPieces; ++i) { const char ch = raw[i]; if (ch == ',') { ++pc; st = 0; } else if (ch >= '0' && ch <= '3' && st < kMaxSteps) grid[pc][st++] = (uint8) (ch - '0'); }
        }
        std::shared_ptr<MidiSeq> sq; midiName.clear();
        if (x.hasAttribute ("drumMidi"))
        {
            const String ms = x.getStringAttribute ("drumMidi"); const char* raw = ms.toRawUTF8(); const size_t len = std::strlen (raw);
            if (len < 600000)                                                 // reczny, ostrozny rozbior: tylko cyfry i separatory
            {
                long long cur = 0; bool any = false; std::vector<long long> f; auto s2 = std::make_shared<MidiSeq>(); int header = 0; long long hv[3] = { 4 * kTicks, 4, 0 }; double last = 0.0; bool bad = false;
                for (size_t i = 0; i <= len && ! bad; ++i)
                {
                    const char ch = i < len ? raw[i] : ',';
                    if (ch >= '0' && ch <= '9') { cur = jmin (cur * 10 + (ch - '0'), 4000000000LL); any = true; }
                    else if (ch == '|' && header < 3) { hv[header++] = cur; cur = 0; any = false; }
                    else if (ch == ':') { f.push_back (cur); cur = 0; any = false; }
                    else if (ch == ',') { if (any) f.push_back (cur); if (f.size() == 3 && header == 3 && (int) s2->ev.size() < kMaxEvents && f[0] <= 1000000000LL && f[1] <= 127 && f[2] >= 1 && f[2] <= 127 && nd::pieceFromMidi ((int) f[1]) >= 0)
                                          { s2->ev.push_back ({ (int) f[0], (uint8) f[1], (uint8) f[2] }); last = jmax (last, (double) f[0] / kTicks); } f.clear(); cur = 0; any = false; }
                    else bad = true;
                }
                if (! bad && ! s2->ev.empty()) { s2->beatsPerBar = jlimit (1, 32, (int) hv[1]); s2->fileBpm = jlimit (0.0, 1000.0, (double) hv[2] / 1000.0); finishSeq (*s2, last); if (hv[0] >= s2->lenTicks && hv[0] <= 1000000000LL) s2->lenTicks = (int) hv[0]; sq = s2; }
            }
            if (sq != nullptr) { const String nm = x.getStringAttribute ("drumMidiName"); if (CharPointer_UTF8::isValidString (nm.toRawUTF8(), (int) std::strlen (nm.toRawUTF8()))) midiName = nm.substring (0, 120); }
        }
        setSeq (sq); if (sq == nullptr && mode.load() == modeMidi) mode = modeGrid;
        savedPluginPath = x.getStringAttribute ("drumPlugin"); if (! CharPointer_UTF8::isValidString (savedPluginPath.toRawUTF8(), (int) std::strlen (savedPluginPath.toRawUTF8())) || ! Trusted::pathLooksOk (savedPluginPath)) savedPluginPath.clear();
        savedPluginState.reset(); if (savedPluginPath.isNotEmpty()) { const String b64 = x.getStringAttribute ("drumPluginState"); if (b64.length() < 5 * 1024 * 1024) savedPluginState.fromBase64Encoding (b64); }
        savedPluginPending = true; ++version;
    }
    // Wczytanie wtyczki zapisanej w projekcie - tylko jesli uzytkownik sam ja kiedys wybral na tym komputerze (lista zaufanych).
    // Zwraca false, gdy sciezka jest obca: wtedy okno pokazuje nazwe pliku i czeka na klikniecie uzytkownika.
    bool loadSavedPlugin()
    {
        if (! savedPluginPending) return true; savedPluginPending = false;
        if (savedPluginPath.isEmpty()) { if (plugin != nullptr) unloadPlugin(); return true; }
        if (savedPluginPath == pluginPath && plugin != nullptr) { if (savedPluginState.getSize() > 0) plugin->setStateInformation (savedPluginState.getData(), (int) savedPluginState.getSize()); return true; }
        if (! Trusted::has (savedPluginPath)) { waitingPath = savedPluginPath; pluginError = "Projekt prosi o wtyczkę, której jeszcze nie wybierałeś na tym komputerze. Kliknij „Wybierz wtyczkę VST3…”."; source = srcBuiltIn; ++version; return false; }
        String err; const bool ok = loadPlugin (savedPluginPath, err, &savedPluginState); if (! ok) source = srcBuiltIn; return ok;
    }
    String waitingPath; bool savedPluginPending = false;
    std::shared_ptr<std::atomic<bool>> alive { std::make_shared<std::atomic<bool>> (true) };

    nd::DrumsDSP dsp;
private:
    double loopBeats() const { if (mode.load() == modeMidi && seq != nullptr) return jmax (1.0, (double) seq->lenTicks / kTicks); return (double) totalSteps() * 0.25; }
    void hit (int note, int vel, int delay, int n)
    {
        delay = jlimit (0, n - 1, delay);
        if (source.load() == srcPlugin && plugin != nullptr) { midi.addEvent (MidiMessage::noteOn (10, note, (uint8) jlimit (1, 127, vel)), delay); if (offCount < 64) offNotes[offCount++] = note; }
        else dsp.trigger (note, vel, delay);
    }
    void schedule (double b0, double b1, double bps, int n)
    {
        if (! (b1 > b0) || bps <= 0.0) return;
        { const SpinLock::ScopedTryLockType l (seqLock); if (l.isLocked() && seqDirty) { std::swap (seq, seqPending); seqPending.reset(); seqDirty = false; } }
        if (mode.load() == modeMidi && seq != nullptr && ! seq->ev.empty())
        {
            const double len = jmax (1.0, (double) seq->lenTicks / kTicks); double start = std::fmod (b0, len); if (start < 0.0) start += len; double remaining = b1 - b0, offBeats = 0.0; int guard = 0;
            while (remaining > 1.0e-12 && ++guard < 100000)
            {
                const double seg = jmin (remaining, len - start); const int t0 = (int) std::ceil (start * kTicks - 1.0e-9), t1 = (int) std::ceil ((start + seg) * kTicks - 1.0e-9);
                auto it = std::lower_bound (seq->ev.begin(), seq->ev.end(), t0, [] (const Ev& e, int t) { return e.tick < t; });
                for (; it != seq->ev.end() && it->tick < t1; ++it) hit (it->note, it->vel, (int) ((offBeats + (double) it->tick / kTicks - start) / bps), n);
                offBeats += seg; remaining -= seg; start = 0.0; if (seg <= 0.0) break;
            }
            curStep = (int) (start * 4.0); return;
        }
        const int total = totalSteps(); const double sw = (double) swing.load() * 0.25;
        const long long k0 = (long long) std::floor (b0 * 4.0) - 1, k1 = (long long) std::ceil (b1 * 4.0);
        for (long long k = k0; k <= k1; ++k)
        {
            const double t = (double) k * 0.25 + ((k & 1) ? sw : 0.0); if (t < b0 || t >= b1) continue;
            const int idx = (int) (((k % total) + total) % total); const int delay = (int) ((t - b0) / bps);
            for (int p = 0; p < kPieces; ++p) if (const int lv = grid[p][idx].load (std::memory_order_relaxed)) hit (nd::kMidi[p], kVel[lv], delay, n);
        }
        const long long kc = (long long) std::floor (b0 * 4.0); curStep = (int) (((kc % total) + total) % total);
    }
    void pumpAudition()
    {
        int s1, n1, s2, n2; audFifo.prepareToRead (audFifo.getNumReady(), s1, n1, s2, n2);
        for (int i = 0; i < n1; ++i) hit (audBuf[s1 + i] >> 8, audBuf[s1 + i] & 255, 0, 1); for (int i = 0; i < n2; ++i) hit (audBuf[s2 + i] >> 8, audBuf[s2 + i] & 255, 0, 1); audFifo.finishedRead (n1 + n2);
    }
    void render (float* l, float* r, int n)
    {
        const float g = vol.load(); bool done = false;
        if (source.load() == srcPlugin)
        {
            const SpinLock::ScopedTryLockType lk (plugLock);
            if (lk.isLocked() && plugin != nullptr && plugBuf.getNumSamples() >= n)
            {
                plugBuf.clear(); AudioBuffer<float> view (plugBuf.getArrayOfWritePointers(), plugBuf.getNumChannels(), n); plugin->processBlock (view, midi);
                const int outs = jmin (plugin->getTotalNumOutputChannels(), plugBuf.getNumChannels()); const float* a = outs > 0 ? view.getReadPointer (0) : nullptr; const float* b = outs > 1 ? view.getReadPointer (1) : a;
                if (a != nullptr) for (int i = 0; i < n; ++i)
                {
                    float xl = a[i], xr = b[i]; if (! std::isfinite (xl)) xl = 0.0f; if (! std::isfinite (xr)) xr = 0.0f; xl = jlimit (-4.0f, 4.0f, xl) * g; xr = jlimit (-4.0f, 4.0f, xr) * g;
                    if (r != nullptr) { l[i] += xl; r[i] += xr; } else l[i] += 0.5f * (xl + xr);
                }
                done = true;
            }
        }
        if (! done || dsp.anyActive())
        {
            dsp.humanize = humanize.load(); dsp.roomOn = roomOn.load(); dsp.roomPreset = 1; dsp.roomMixOverride = roomMix.load() * 0.6f; dsp.master = 0.8f;
            dsp.render (tl.data(), tr.data(), n); dsp.finish (tl.data(), tr.data(), n);
            if (! done) for (int i = 0; i < n; ++i) { if (r != nullptr) { l[i] += tl[(size_t) i] * g; r[i] += tr[(size_t) i] * g; } else l[i] += 0.5f * (tl[(size_t) i] + tr[(size_t) i]) * g; }
        }
    }
    void setupPlugin (AudioPluginInstance& p)
    {
        p.enableAllBuses(); p.setRateAndBufferSizeDetails (fs, blockCap); p.prepareToPlay (fs, blockCap);
        plugBuf.setSize (jlimit (2, 64, jmax (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels())), blockCap); plugBuf.clear();
    }
    // Zestaw bebnow liczy sie ok. 1-2 s, dlatego robi to osobny, cichy watek: co 100 ms sprawdza, czy trzeba policzyc zestaw.
    void startWorker()
    {
        auto flag = alive;
        worker = std::thread ([this, flag]
        {
            while (flag->load())
            {
                const int k = kit.load(); bool need = false;
                if (on.load()) { const SpinLock::ScopedLockType l (bankLock); need = builtKit.load() != k && pendingKit != k; }
                if (need) { nd::Synth sy (48000.0); auto b = sy.build (k); if (! flag->load()) break; const SpinLock::ScopedLockType l (bankLock); pending = b; pendingKit = k; }
                else wake.wait (100);
            }
        });
    }
    void stopBuilder() { if (worker.joinable()) worker.join(); }

    double fs = 48000.0, pos = 0.0; int blockCap = 512, latency = 0, pendingKit = -1; std::atomic<int> builtKit { -1 };
    bool wasPlaying = false, wasOn = false, allNotesOff = false; std::vector<float> tl, tr; MidiBuffer midi; int offNotes[64] {}, offCount = 0;
    SpinLock bankLock, seqLock, plugLock; std::shared_ptr<nd::Bank> pending; std::thread worker; WaitableEvent wake;
    std::shared_ptr<MidiSeq> seq, seqPending, seqUi; bool seqDirty = false;
    AbstractFifo audFifo { 64 }; int audBuf[64] {};
    AudioPluginFormatManager fm; std::unique_ptr<AudioPluginInstance> plugin; AudioBuffer<float> plugBuf; std::unique_ptr<DocumentWindow> plugWin;
    String savedPluginPath; MemoryBlock savedPluginState;
};
} // namespace eltdrums
