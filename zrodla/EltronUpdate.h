// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRON 100 - sprawdzanie, czy jest nowa wersja. TYLKO za zgoda uzytkownika (pytanie przy pierwszym uruchomieniu).
// Program pobiera jeden maly plik tekstowy z numerem wersji ze strony programu na GitHubie. Niczego nie wysyla,
// niczego sam nie pobiera ani nie instaluje: pokazuje tylko informacje i przycisk otwierajacy strone pobierania.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "EltronLang.h"

namespace eltupd
{
using namespace juce;
inline const char* versionUrl()  { return "https://raw.githubusercontent.com/strzygaTV/e100-p/main/wersja.txt"; }
inline const char* downloadUrl() { return "https://github.com/strzygaTV/e100-p"; }

// "1.5.1" -> 10501; kazdy inny tekst (litery, za dlugi, zle liczby) -> -1
inline int parseVersion (const String& text)
{
    const String t = text.trim(); if (t.isEmpty() || t.length() > 12 || ! t.containsOnly ("0123456789.")) return -1;
    StringArray p; p.addTokens (t, ".", ""); if (p.size() != 3) return -1; int v = 0;
    for (auto& s : p) { if (s.isEmpty() || s.length() > 3) return -1; const int n = s.getIntValue(); if (n < 0 || n > 99) return -1; v = v * 100 + n; }
    return v;
}
inline bool isNewer (const String& remote, const String& local) { const int r = parseVersion (remote), l = parseVersion (local); return r > 0 && l > 0 && r > l; }

// Zgoda: plik aktualizacje.txt obok ustawien. -1 = jeszcze nie pytano, 0 = nie, 1 = tak.
inline File consentFile() { return eltlang::settingsFile().getSiblingFile ("aktualizacje.txt"); }
inline int  consent()     { const File f = consentFile(); if (! f.existsAsFile() || f.getSize() > 16) return -1; const String s = f.loadFileAsString().trim(); return s == "1" ? 1 : (s == "0" ? 0 : -1); }
inline void setConsent (bool yes) { consentFile().replaceWithText (yes ? "1" : "0"); }
inline bool& startupDone() { static bool d = false; return d; }               // jedno sprawdzenie na uruchomienie programu

// Pobranie numeru wersji w tle. Wynik (pusty = brak polaczenia) wraca na watku okna.
class Checker : private Thread
{
public:
    Checker() : Thread ("Eltron wersja") {}
    ~Checker() override { cancel(); }
    void start (std::function<void (String)> cb) { cancel(); done = std::move (cb); token = std::make_shared<int> (0); startThread(); }
    void cancel() { token.reset(); signalThreadShouldExit(); { const ScopedLock sl (lock); if (web != nullptr) web->cancel(); } stopThread (8000); }
private:
    void run() override
    {
        String got;
        { const ScopedLock sl (lock); web = std::make_unique<WebInputStream> (URL (versionUrl()), false); web->withConnectionTimeout (6000).withNumRedirectsToFollow (2); }
        if (! threadShouldExit() && web->connect (nullptr) && web->getStatusCode() == 200)
        {
            char buf[33] = {}; int n = 0;
            while (n < 32 && ! threadShouldExit()) { const int r = web->read (buf + n, 32 - n); if (r <= 0) break; n += r; }
            const String t = String::fromUTF8 (buf, n).trim(); if (parseVersion (t) > 0) got = t;      // przyjmujemy wylacznie poprawny numer wersji
        }
        { const ScopedLock sl (lock); web.reset(); }
        if (threadShouldExit()) return;
        std::weak_ptr<int> w = token; auto cb = done;
        MessageManager::callAsync ([w, cb, got] { if (! w.expired() && cb) cb (got); });
    }
    CriticalSection lock; std::unique_ptr<WebInputStream> web; std::function<void (String)> done; std::shared_ptr<int> token;
};
} // namespace eltupd
