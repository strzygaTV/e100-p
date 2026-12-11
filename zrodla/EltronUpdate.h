// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRON 100 - nowe wersje. TYLKO za zgoda uzytkownika (pytanie przy pierwszym uruchomieniu). Trzy poziomy zgody:
//   0 = nic (program nie laczy sie z internetem), 1 = sprawdz i powiadom, 2 = sprawdz, pobierz i zainstaluj.
// Program pobiera pliki wylacznie ze strony programu na GitHubie (staly adres, https) i niczego nie wysyla.
// Paczka jest instalowana tylko wtedy, gdy jej suma SHA-256 zgadza sie z suma podana na stronie.
// Kazdy blad po drodze = nic nie jest zmieniane, zostaje zwykla informacja z przyciskiem "Pobierz".
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_cryptography/juce_cryptography.h>
#include "EltronLang.h"

namespace eltupd
{
using namespace juce;
inline const char* versionUrl()  { return "https://raw.githubusercontent.com/strzygaTV/e100-p/main/wersja.txt"; }
inline const char* downloadUrl() { return "https://github.com/strzygaTV/e100-p"; }
inline const char* sumUrl()      { return "https://raw.githubusercontent.com/strzygaTV/e100-p/main/wersja_suma.txt"; }
inline const char* zipUrl()      { return "https://raw.githubusercontent.com/strzygaTV/e100-p/main/NAPIERDALATOR_Eltron100.zip"; }
inline const char* kTop()        { return "NAPIERDALATOR_Eltron100"; }                       // glowny folder w paczce
inline const char* kExeInZip()   { return "Osobny program/NAPIERDALATOR Eltron 100.exe"; }
inline const char* kVstInZip()   { return "Wtyczka VST3/NAPIERDALATOR.vst3/Contents/x86_64-win/NAPIERDALATOR.vst3"; }

// "1.5.1" -> 10501; kazdy inny tekst (litery, za dlugi, zle liczby) -> -1
inline int parseVersion (const String& text)
{
    const String t = text.trim(); if (t.isEmpty() || t.length() > 12 || ! t.containsOnly ("0123456789.")) return -1;
    StringArray p; p.addTokens (t, ".", ""); if (p.size() != 3) return -1; int v = 0;
    for (auto& s : p) { if (s.isEmpty() || s.length() > 3) return -1; const int n = s.getIntValue(); if (n < 0 || n > 99) return -1; v = v * 100 + n; }
    return v;
}
inline bool isNewer (const String& remote, const String& local) { const int r = parseVersion (remote), l = parseVersion (local); return r > 0 && l > 0 && r > l; }

// Zgoda: plik aktualizacje.txt obok ustawien. -1 = jeszcze nie pytano, 0 = nie, 1 = sprawdzaj i powiadamiaj, 2 = instaluj samodzielnie.
inline File consentFile() { return eltlang::settingsFile().getSiblingFile ("aktualizacje.txt"); }
inline int  consent()     { const File f = consentFile(); if (! f.existsAsFile() || f.getSize() > 16) return -1; const String s = f.loadFileAsString().trim(); return s == "2" ? 2 : (s == "1" ? 1 : (s == "0" ? 0 : -1)); }
inline void setConsent (int level) { consentFile().replaceWithText (String (jlimit (0, 2, level))); }

// suma SHA-256 ze strony: dokladnie 64 znaki 0-9a-f, nic wiecej
inline String parseSum (const String& text) { const String t = text.trim().toLowerCase(); return (t.length() == 64 && t.containsOnly ("0123456789abcdef")) ? t : String(); }
inline String sha256 (const MemoryBlock& mb) { return SHA256 (mb.getData(), mb.getSize()).toHexString().toLowerCase(); }
inline File workDir() { return eltlang::settingsFile().getSiblingFile ("aktualizacja"); }
// nazwa pliku w paczce: tylko zwykla sciezka wzgledna (bez "..", dysku, poczatkowego ukosnika)
inline bool entryOk (const String& n) { return n.isNotEmpty() && n.length() < 260 && ! n.contains ("..") && ! n.containsChar (':') && ! n.startsWithChar ('/') && ! n.startsWithChar ('\\') && ! n.containsChar ('\\'); }
// Rozpakowanie paczki do pustego folderu. Limity: 300 plikow, 64 MB na plik, 200 MB razem.
inline bool unpack (const File& zip, const File& dest)
{
    ZipFile z (zip); const int n = z.getNumEntries(); if (n <= 0 || n > 300) return false; int64 total = 0;
    for (int i = 0; i < n; ++i) { const auto* e = z.getEntry (i); if (e == nullptr || ! entryOk (e->filename) || e->isSymbolicLink || e->uncompressedSize < 0 || e->uncompressedSize > 64 * 1024 * 1024) return false; total += e->uncompressedSize; }
    if (total > 200 * 1024 * 1024) return false;
    dest.deleteRecursively(); if (! dest.createDirectory()) return false;
    for (int i = 0; i < n; ++i) if (z.uncompressEntry (i, dest, true).failed()) { dest.deleteRecursively(); return false; }
    return true;
}
// Podmiana pliku programu: stary dostaje koncowke .stare (Windows pozwala przemianowac dzialajacy program), nowy wchodzi na jego miejsce.
// Gdy cos sie nie uda, stary plik wraca na miejsce. Zwraca true tylko po pelnym sukcesie.
inline bool swapFile (const File& target, const File& fresh)
{
    if (! target.existsAsFile() || ! fresh.existsAsFile() || fresh.getSize() < 1024) return false;
    const File old = target.getSiblingFile (target.getFileName() + ".stare"); old.deleteFile();
    if (! target.moveFileTo (old)) return false;
    if (fresh.copyFileTo (target) && target.getSize() == fresh.getSize()) return true;
    target.deleteFile(); old.moveFileTo (target); return false;
}
inline void cleanOld (const File& self) { if (self.existsAsFile()) self.getSiblingFile (self.getFileName() + ".stare").deleteFile(); }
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

// Pobranie i instalacja nowej wersji w tle (tylko przy zgodzie na poziomie 2 albo po kliknieciu uzytkownika).
class Installer : private Thread
{
public:
    enum Result { failed, installed, needAdmin };
    Installer() : Thread ("Eltron aktualizacja") {}
    ~Installer() override { cancel(); }
    bool busy() const { return isThreadRunning(); }
    // self = plik dzialajacego programu (.exe) albo wtyczki (.vst3); cb (wynik, folder z rozpakowana paczka)
    void start (const String& version, const File& selfFile, std::function<void (Result, File)> cb)
    { cancel(); ver = version; self = selfFile; done = std::move (cb); token = std::make_shared<int> (0); startThread(); }
    void cancel() { token.reset(); signalThreadShouldExit(); { const ScopedLock sl (lock); if (web != nullptr) web->cancel(); } stopThread (15000); }
private:
    bool fetch (const char* url, MemoryBlock& out, int maxBytes)
    {
        out.reset(); { const ScopedLock sl (lock); web = std::make_unique<WebInputStream> (URL (url), false); web->withConnectionTimeout (8000).withNumRedirectsToFollow (3); }
        bool ok = false;
        if (! threadShouldExit() && web->connect (nullptr) && web->getStatusCode() == 200)
        {
            HeapBlock<char> buf (65536); ok = true;
            while (! threadShouldExit()) { const int r = web->read (buf, 65536); if (r < 0) { ok = false; break; } if (r == 0) { if (web->isExhausted()) break; Thread::sleep (5); continue; }
                                           if ((int) out.getSize() + r > maxBytes) { ok = false; break; } out.append (buf, (size_t) r); }
        }
        { const ScopedLock sl (lock); web.reset(); }
        return ok && ! threadShouldExit() && out.getSize() > 0;
    }
    Result work (File& dir)
    {
        if (parseVersion (ver) <= 0) return failed;
        MemoryBlock sumB, zipB; if (! fetch (sumUrl(), sumB, 200)) return failed;
        const String want = parseSum (sumB.toString()); if (want.isEmpty()) return failed;
        if (! fetch (zipUrl(), zipB, 64 * 1024 * 1024) || sha256 (zipB) != want) return failed;      // paczka musi sie zgadzac z suma ze strony
        const File wd = workDir(); wd.createDirectory(); const File zip = wd.getChildFile ("paczka.zip"); if (! zip.replaceWithData (zipB.getData(), zipB.getSize())) return failed;
        dir = wd.getChildFile (ver); const bool un = unpack (zip, dir); zip.deleteFile(); if (! un || threadShouldExit()) return failed;
        const File top = dir.getChildFile (kTop()); const bool plug = self.hasFileExtension ("vst3");
        const File fresh = top.getChildFile (plug ? kVstInZip() : kExeInZip()); if (! fresh.existsAsFile()) return failed;
        if (swapFile (self, fresh))
        {
            if (plug) { const File mi = top.getChildFile ("Wtyczka VST3/NAPIERDALATOR.vst3/Contents/Resources/moduleinfo.json"), dst = self.getParentDirectory().getParentDirectory().getChildFile ("Resources/moduleinfo.json"); if (mi.existsAsFile() && dst.existsAsFile()) mi.copyFileTo (dst); }
            return installed;
        }
        return (plug && top.getChildFile ("ZAINSTALUJ_WTYCZKE.bat").existsAsFile()) ? needAdmin : failed;   // folder wtyczek wymaga zgody administratora
    }
    void run() override
    {
        File dir; const Result r = work (dir); if (threadShouldExit()) return;
        std::weak_ptr<int> w = token; auto cb = done;
        MessageManager::callAsync ([w, cb, r, dir] { if (! w.expired() && cb) cb (r, dir); });
    }
    CriticalSection lock; std::unique_ptr<WebInputStream> web; std::function<void (Result, File)> done; std::shared_ptr<int> token; String ver; File self;
};
} // namespace eltupd
