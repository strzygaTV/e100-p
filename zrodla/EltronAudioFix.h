// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR: automatyczne otwieranie karty dzwiekowej z zapasowymi ustawieniami (wspolne dla programu i osobnego programu Eltron 100).
// Probuje kolejnych typow sterownika, czestotliwosci i buforow, az karta sie otworzy; gdy nic nie dziala, przywraca poprzednie ustawienia
// i oddaje prawdziwy tekst bledu. (c) Ron Cyanide / FEKALIA DIABLA. Licencja: GNU GPL v3 + warunki dodatkowe (LICENSE, LICENCJA_WARUNKI_DODATKOWE.txt).
#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include "EltronLang.h"

// Dziennik osobnego programu: <AppData>/NAPIERDALATOR Eltron 100/dziennik.txt. Zapisuje, ktora karte i ustawienie program probowal otworzyc,
// zeby po awarii bylo widac, na czym padl. Znacznik "uruchamianie" zostaje na dysku, gdy program zamknal sie w trakcie otwierania karty.
namespace eltlog
{
using namespace juce;
inline File dir() { auto d = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("NAPIERDALATOR Eltron 100"); d.createDirectory(); return d; }
inline File file() { return dir().getChildFile ("dziennik.txt"); }
inline File marker() { return dir().getChildFile ("uruchamianie.znacznik"); }
inline bool& enabled() { static bool e = false; return e; }
inline void add (const String& line)
{
    if (! enabled()) return; static CriticalSection cs; const ScopedLock sl (cs); auto f = file(); if (f.getSize() > 300000) f.deleteFile();
    FileOutputStream o (f); if (o.openedOk()) { o.setPosition (f.getSize()); o.writeText (Time::getCurrentTime().toString (true, true, true, true) + "  " + line + "\r\n", false, false, nullptr); o.flush(); }
}
inline void arm (const String& why) { if (! enabled()) return; marker().replaceWithText (why); }
inline File noAsioFile() { return dir().getChildFile ("bez_asio.znacznik"); }      // po awarii przy otwieraniu karty automat omija ASIO (recznie nadal mozna je wybrac)
inline void disarm() { if (enabled()) marker().deleteFile(); }
inline void crashHandler (void*) { add ("AWARIA PROGRAMU. Slad:"); add (SystemStats::getStackBacktrace()); }
}

namespace eltaudio
{
using namespace juce;
struct Outcome { bool ok = false; String type, device, inDevice, errors; double sampleRate = 0; int buffer = 0; double latencyMs = 0; int tries = 0; };

// keywords: fragmenty nazwy szukanej karty (puste = karta domyslna / obecnie wybrana). allowTypes: puste = wszystkie.
static Outcome openBest (AudioDeviceManager& dm, const StringArray& keywords, bool safeFirst = false)
{
    Outcome res; const String oldType = dm.getCurrentAudioDeviceType(); AudioDeviceManager::AudioDeviceSetup old; dm.getAudioDeviceSetup (old);
    auto pick = [&] (const StringArray& names, const String& current, int defIdx) -> String
    {
        if (names.isEmpty()) return {};
        for (auto& k : keywords) for (auto& n : names) if (n.containsIgnoreCase (k)) return n;
        if (keywords.size() > 0) return {};
        if (current.isNotEmpty() && names.contains (current)) return current;
        return names[jlimit (0, names.size() - 1, defIdx)];
    };
    const char* fast[] = { "ASIO", "Windows Audio (Exclusive Mode)", "Windows Audio (Low Latency Mode)", "Windows Audio", "DirectSound", nullptr };
    const char* safe[] = { "Windows Audio (Low Latency Mode)", "Windows Audio", "DirectSound", "Windows Audio (Exclusive Mode)", "ASIO", nullptr };       // osobny program: najpierw tryby, ktore nie zabieraja karty innym programom
    const char** order = safeFirst ? safe : fast;
    Array<AudioIODeviceType*> types; for (int i = 0; order[i] != nullptr; ++i) for (auto* ty : dm.getAvailableDeviceTypes()) if (ty->getTypeName() == order[i]) types.add (ty);
    for (auto* ty : dm.getAvailableDeviceTypes()) types.addIfNotAlreadyThere (ty);
    if (eltlog::enabled() && eltlog::noAsioFile().existsAsFile()) for (int i = types.size(); --i >= 0;) if (types[i]->getTypeName() == "ASIO") types.remove (i);
                                     // inne systemy (CoreAudio, ALSA, JACK)
    struct Try { double sr; int buf; }; const Try plan[] = { { 48000.0, 64 }, { 48000.0, 128 }, { 48000.0, 256 }, { 0.0, 0 }, { 44100.0, 256 }, { 0.0, 512 } };
    for (auto* ty : types)
    {
        ty->scanForDevices(); const auto outs = ty->getDeviceNames (false), ins = ty->getDeviceNames (true);
        const String out = pick (outs, old.outputDeviceName, ty->getDefaultDeviceIndex (false)); String in = pick (ins, old.inputDeviceName, ty->getDefaultDeviceIndex (true));
        if (out.isEmpty()) continue; if (in.isEmpty() && keywords.size() > 0 && ! ty->hasSeparateInputsAndOutputs()) in = out;
        const String tn = ty->getTypeName(); const bool shared = tn == "Windows Audio" || tn == "DirectSound";
        for (auto& t : plan)
        {
            if (shared && t.buf == 64) continue;                                                                   // tryb wspoldzielony i tak nie zejdzie tak nisko
            dm.setCurrentAudioDeviceType (tn, true);
            AudioDeviceManager::AudioDeviceSetup s; dm.getAudioDeviceSetup (s); s.outputDeviceName = out; s.inputDeviceName = in; s.sampleRate = t.sr; s.bufferSize = t.buf; s.useDefaultInputChannels = s.useDefaultOutputChannels = true;
            eltlog::add ("proba: " + tn + " | wyjscie: " + out + " | wejscie: " + in + " | " + String (t.sr) + " Hz | bufor " + String (t.buf)); eltlog::arm ("otwieranie: " + tn + " / " + out);
            ++res.tries; String err = dm.setAudioDeviceSetup (s, true); auto* d = dm.getCurrentAudioDevice();
            eltlog::add (err.isEmpty() && d != nullptr ? "   -> otwarta: " + String (d->getCurrentSampleRate()) + " Hz, bufor " + String (d->getCurrentBufferSizeSamples()) : "   -> blad: " + err);
            if (err.isEmpty() && d != nullptr && d->isOpen())
            {
                res.ok = true; res.type = tn; res.device = out; res.inDevice = in; res.sampleRate = d->getCurrentSampleRate(); res.buffer = d->getCurrentBufferSizeSamples();
                res.latencyMs = 1000.0 * (d->getInputLatencyInSamples() + d->getOutputLatencyInSamples()) / jmax (1.0, res.sampleRate); return res;
            }
            if (err.isEmpty()) err = "?"; const String line = tn + ", " + out + (t.sr > 0 ? ", " + String (t.sr / 1000.0, 1) + " kHz" : String()) + (t.buf > 0 ? ", " + String (t.buf) : String()) + ": " + err;
            if (! res.errors.contains (tn + ", " + out) || res.errors.length() < 600) res.errors << line << "\n";
        }
    }
    // nic sie nie otworzylo: wracamy do tego, co bylo (zeby nie zostawic programu bez dzwieku, jesli wczesniej gral)
    eltlog::add ("zadna proba sie nie udala, wracam do poprzednich ustawien (" + oldType + " / " + old.outputDeviceName + ")");
    if (oldType.isNotEmpty()) dm.setCurrentAudioDeviceType (oldType, true); dm.setAudioDeviceSetup (old, true);
    return res;
}
// Osobny program: najpierw szuka interfejsu audio dla gitary (wejscie i wyjscie na tej samej karcie), dopiero potem bierze domyslne urzadzenia Windows.
static Outcome openInterfaceFirst (AudioDeviceManager& dm)
{
    const StringArray known { "air 192", "air192", "m-audio", "m-track", "focusrite", "scarlett", "behringer", "umc", "u-phoria", "steinberg", "ur22", "ur12", "presonus", "audiobox", "motu", "audient", "evo ", "rubix", "komplete audio", "line 6", "tascam", "zoom", "ssl 2", "volt", "usb audio" };
   #if JUCE_ASIO
    const bool safeFirst = false;                                               // wersja z ASIO: najpierw ASIO (sterownik karty), bo daje najmniejsze opoznienie
   #else
    const bool safeFirst = true;
   #endif
    auto a = openBest (dm, known, safeFirst); if (a.ok) return a;
   #if JUCE_ASIO
    { auto z = openBest (dm, { "asio4all", "flexasio" }, false); if (z.ok) return z; a.errors += z.errors; a.tries += z.tries; }      // darmowe sterowniki ASIO dla kazdej karty
   #endif
    auto b = openBest (dm, {}, safeFirst); if (! b.ok) { b.errors = a.errors + b.errors; b.tries += a.tries; } return b;
}
static String describe (const Outcome& r, bool foundAny)
{
    if (r.ok) return eltlang::tr ("Skonfigurowano kartę: ") + r.device + " (" + r.type + ")\n" + eltlang::tr ("Wejście (gitara): ") + (r.inDevice.isEmpty() ? String ("-") : r.inDevice) + "\n" + eltlang::tr ("Wyjście (słuchawki / głośniki): ") + r.device + "\n" + String (r.sampleRate / 1000.0, 1) + " kHz, " + eltlang::tr ("bufor ") + String (r.buffer) + eltlang::tr (" próbek\nOpóźnienie karty (wejście + wyjście): ") + String (r.latencyMs, 1) + " ms\n\n"
                     + eltlang::tr ("Jeśli słyszysz trzaski, zwiększ bufor w ustawieniach dźwięku (np. 128 albo 256).") + "\n\n"
                     + eltlang::tr ("Nie słychać gitary, choć stroik reaguje? Słuchawki muszą być wpięte do tej samej karty, co wyjście powyżej. Na karcie przekręć gałkę Monitor Mix w stronę USB i podkręć głośność słuchawek.");
    String s = foundAny ? eltlang::tr ("Nie udało się otworzyć karty dźwiękowej. Przywrócono poprzednie ustawienia.") : eltlang::tr ("Nie znaleziono karty dźwiękowej.");
    s << "\n\n" << eltlang::tr ("Co sprawdzić:\n1. Zamknij inne programy, które używają tej karty (program do nagrywania, przeglądarka z filmem, panel sterownika).\n2. Windows: Ustawienia > Prywatność i zabezpieczenia > Mikrofon > włącz dostęp dla aplikacji klasycznych.\n3. W ustawieniach dźwięku Windows ustaw dla wejścia i wyjścia karty tę samą częstotliwość (np. 48000 Hz).\n4. Odłącz i podłącz kabel USB karty, potem spróbuj ponownie.");
    if (r.errors.isNotEmpty()) s << "\n\n" << eltlang::tr ("Co odpowiedział sterownik:") << "\n" << r.errors.substring (0, 900);
    return s;
}
} // namespace eltaudio
