// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR - Eltron 100: jezyk (polski / angielski) i wybor skorki. Tlumaczenie = slownik "tekst polski -> angielski".
// (c) Ron Cyanide / FEKALIA DIABLA. Licencja: GNU GPL v3 + warunki dodatkowe (LICENSE, LICENCJA_WARUNKI_DODATKOWE.txt).
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <unordered_map>
#include <string>

namespace eltlang
{
enum { langPl = 0, langEn = 1 };
enum { skinEltron = 0, skinModern = 1 };
inline int& langRef() { static int l = langPl; return l; }
inline int& skinRef() { static int s = skinEltron; return s; }
inline int lang() { return langRef(); }
inline int skin() { return skinRef(); }
inline bool& loadedRef() { static bool b = false; return b; }
inline juce::StringArray& misses() { static juce::StringArray m; return m; }          // (testy) teksty bez tlumaczenia

struct Pair { const char* pl; const char* en; };
static const Pair kDict[] = {
#include "EltronLangEn.inc"
};
inline juce::String tr (const char* pl)
{
    if (pl == nullptr) return {};
    if (lang() == langPl) return juce::String::fromUTF8 (pl);
    static const std::unordered_map<std::string, const char*> map = [] { std::unordered_map<std::string, const char*> m; for (auto& p : kDict) m[p.pl] = p.en; return m; }();
    const auto it = map.find (pl); if (it != map.end()) return juce::String::fromUTF8 (it->second);
    misses().addIfNotAlreadyThere (juce::String::fromUTF8 (pl)); return juce::String::fromUTF8 (pl);
}
inline juce::String tr (const juce::String& pl) { return tr (pl.toRawUTF8()); }

// Ustawienia wspolne dla wszystkich okien wtyczki: <AppData>/NAPIERDALATOR Eltron 100/ustawienia.xml
inline juce::File settingsFile() { auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("NAPIERDALATOR Eltron 100"); d.createDirectory(); return d.getChildFile ("ustawienia.xml"); }
inline void load()
{
    if (loadedRef()) return; loadedRef() = true;
    { const auto e = juce::SystemStats::getEnvironmentVariable ("ELTRON_LANG", {}); if (e.isNotEmpty()) { langRef() = e.startsWithIgnoreCase ("en") ? langEn : langPl; skinRef() = juce::SystemStats::getEnvironmentVariable ("ELTRON_SKIN", "0").getIntValue() == 1 ? skinModern : skinEltron; return; } }   // (testy)
    if (auto x = juce::parseXML (settingsFile())) { langRef() = juce::jlimit (0, 1, x->getIntAttribute ("lang", langPl)); skinRef() = juce::jlimit (0, 1, x->getIntAttribute ("skin", skinEltron)); return; }
    langRef() = juce::SystemStats::getUserLanguage().startsWithIgnoreCase ("pl") ? langPl : langEn;      // pierwsze uruchomienie: jezyk systemu (polski Windows = polski, kazdy inny = angielski)
}
inline void save() { juce::XmlElement x ("USTAWIENIA"); x.setAttribute ("lang", lang()); x.setAttribute ("skin", skin()); x.writeTo (settingsFile()); }
} // namespace eltlang
