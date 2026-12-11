// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR - Eltron 100: efekty pedalboardu (kostki przed i za wzmacniaczem) + limiter na koncu toru.
// Przed wzmacniaczem: kompresor, overdrive, "szwedzka pila". Za wzmacniaczem: chorus, delay, poglos, limiter.
// Wszystko domyslnie wylaczone = brzmienie bez zmian. (c) Ron Cyanide / FEKALIA DIABLA. Licencja: GNU GPL v3 + warunki dodatkowe (LICENSE, LICENCJA_WARUNKI_DODATKOWE.txt).
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <string>
#include <vector>
#include <cmath>

namespace eltfx
{
// Tekst ustawien z projektu albo presetu moze byc uszkodzony (zle bajty zamiast liter) - wtedy rozbior tekstu potrafil popsuc pamiec.
// Przepuszczamy tylko znaki, z ktorych sklada sie poprawny zapis (cyfry i separatory), najwyzej 16 tys. znakow.
inline juce::String cleanSettingsText (const juce::String& in)
{
    const char* raw = in.toRawUTF8(); std::string out; if (raw == nullptr) return {};
    for (size_t i = 0; raw[i] != 0 && out.size() < 16384; ++i) { const char c = raw[i]; if ((c >= '0' && c <= '9') || c == '|' || c == ',' || c == ':' || c == '.' || c == '-' || c == '+' || c == 'e' || c == 'E') out.push_back (c); }
    return juce::String (out);
}

using namespace juce;
enum PedalId { pdComp = 0, pdOd, pdSaw, pdChorus, pdDelay, pdReverb, pdLimiter,
               pdMetal, pdDist, pdEq7, pdNs, pdOct, pdBlues, pdFuzz, pdWah, pdSlow, pdHarm,          // przed wzmacniaczem
               pdFlanger, pdPhaser, pdTrem, pdSuperCh, pdVib, pdSpace,                                 // za wzmacniaczem
               pdCount };
static const int kMaxKnobs = 8;
struct PedalDef { const char* name; const char* hint; int nKnobs; const char* knob[kMaxKnobs]; float def[kMaxKnobs]; bool pre; juce::uint32 colour; bool onBoard; };
// Kostki "w stylu" znanych efektow podlogowych: wlasne nazwy i wyglad, brzmienie to interpretacja, nie kopia ukladu.
static const PedalDef kPedals[pdCount] = {
    { "KOMPRESOR",     "Wyrównuje głośność uderzeń i wydłuża wybrzmiewanie",          3, { "Sustain", "Atak", "Poziom" },          { 5.0f, 5.0f, 5.0f },    true,  0xff2f6fb5, true },
    { "OVERDRIVE",     "Zielony przester przed piecem: zaciska dół, pcha środek",      3, { "Drive", "Ton", "Poziom" },             { 3.0f, 5.0f, 6.0f },    true,  0xff3f9a48, true },
    { "SZWEDZKA PIŁA", "Kostka w stylu HM-2: wszystko na maksa = piła ze Sztokholmu",  4, { "Dist", "Dół", "Góra", "Poziom" },      { 10.0f, 10.0f, 10.0f, 4.0f }, true, 0xffd07a18, true },
    { "CHORUS",        "Rozmywa i poszerza dźwięk (czyste partie, solówki)",           3, { "Tempo", "Głębia", "Miks" },            { 3.0f, 5.0f, 4.0f },    false, 0xff3aa6b8, true },
    { "DELAY",         "Echo: powtórzenia dźwięku",                                    3, { "Czas", "Powtórki", "Miks" },           { 4.5f, 3.5f, 3.0f },    false, 0xff8a5cc7, true },
    { "POGŁOS",        "Przestrzeń pomieszczenia wokół gitary",                        3, { "Rozmiar", "Tłumienie", "Miks" },       { 5.0f, 5.0f, 2.5f },    false, 0xff5b6fd6, true },
    { "LIMITER",       "Ostatni w torze: pilnuje, żeby sygnał nie przekroczył sufitu", 3, { "Podbicie", "Sufit", "Powrót" },        { 0.0f, 9.0f, 4.0f },    false, 0xffc23a2e, true },
    { "STREFA METALU", "W stylu MT-2: gęsty przester z mocnym korektorem środka",      6, { "Dist", "Dół", "Środek", "Częst.", "Góra", "Poziom" }, { 7.0f, 6.5f, 3.5f, 5.0f, 6.0f, 5.0f }, true, 0xff2a2a2e, false },
    { "DISTORTION",    "W stylu DS-1: klasyczny, ostry przester",                      3, { "Dist", "Ton", "Poziom" },              { 6.0f, 5.0f, 5.0f },    true,  0xffd9662a, false },
    { "KOREKTOR 7 PASM", "W stylu GE-7: siedem suwaków, np. podbij środek przed piecem", 8, { "100", "200", "400", "800", "1k6", "3k2", "6k4", "Poz." }, { 5, 5, 5, 5, 5, 5, 5, 5 }, true, 0xffb9b9b2, false },
    { "TŁUMIK SZUMÓW", "W stylu NS-2: prosta bramka z dwiema gałkami",                 2, { "Próg", "Zanik" },                      { 4.0f, 3.0f },          true,  0xff6a6f78, false },
    { "OKTAWER",       "W stylu OC-2: oktawa i dwie oktawy w dół (graj pojedyncze dźwięki)", 3, { "Okt. 1", "Okt. 2", "Czysty" },   { 6.0f, 0.0f, 8.0f },    true,  0xff7a4a2a, false },
    { "BLUES DRIVE",   "W stylu BD-2: lekki, dynamiczny przester pod solówki",         3, { "Gain", "Ton", "Poziom" },              { 5.0f, 5.0f, 5.0f },    true,  0xff2a55b0, false },
    { "FUZZ",          "W stylu FZ-2: brudny, bzyczący przester do doomu",             3, { "Fuzz", "Ton", "Poziom" },              { 7.0f, 4.0f, 5.0f },    true,  0xff8a8f2a, false },
    { "AUTO-WAH",      "W stylu AW-3: kaczka sterowana siłą uderzenia",                3, { "Czułość", "Częst.", "Ostrość" },       { 6.0f, 3.0f, 5.0f },    true,  0xffc9a227, false },
    { "SMYCZEK",       "W stylu SG-1: dźwięk narasta powoli, bez ataku kostki",        2, { "Czułość", "Narastanie" },              { 5.0f, 4.0f },          true,  0xff4a4a50, false },
    { "HARMONIZER",    "W stylu PS-6: druga gitara w wybranym interwale",              2, { "Miks", "Poziom" },                     { 5.0f, 5.0f },          true,  0xff2f8f8a, false },
    { "FLANGER",       "W stylu BF-2: odrzutowiec na intra i przejścia",               4, { "Manual", "Głębia", "Tempo", "Rezon." }, { 4.0f, 6.0f, 3.0f, 5.0f }, false, 0xff7a3fb0, false },
    { "PHASER",        "W stylu PH-1: wirujące przesuwanie fazy",                      3, { "Tempo", "Głębia", "Rezon." },          { 3.0f, 7.0f, 4.0f },    false, 0xff3f9a48, false },
    { "TREMOLO",       "W stylu TR-2: falowanie głośności",                            3, { "Tempo", "Głębia", "Kształt" },         { 5.0f, 6.0f, 2.0f },    false, 0xff3f7a3a, false },
    { "SUPER CHORUS",  "W stylu CH-1: szeroki chorus stereo",                          4, { "Tempo", "Głębia", "Ton", "Miks" },     { 3.5f, 5.0f, 6.0f, 5.0f }, false, 0xff3a8fd0, false },
    { "VIBRATO",       "W stylu VB-2: falowanie wysokości dźwięku",                    2, { "Tempo", "Głębia" },                    { 5.0f, 4.0f },          false, 0xff2a6a9a, false },
    { "ECHO TAŚMOWE",  "W stylu RE-2: taśmowe echo z głowicami i pogłosem sprężynowym", 4, { "Czas", "Powtórki", "Echo", "Pogłos" }, { 4.0f, 4.0f, 4.0f, 2.5f }, false, 0xff2a2f2a, false } };
static const int kNumPre = 13, kNumPost = 9;

// Rodzaje poglosu i echa (wybierane na kostce)
struct ReverbType { const char* name; float roomBase, roomScale, dampBase, preMs, hp, lp, width, gain; };
static const ReverbType kReverbTypes[] = {
    { "Studio nagraniowe (pokój)",     0.18f, 0.035f, 0.55f,  8.0f, 180.0f, 7000.0f, 0.9f, 1.00f },
    { "Płyta lat 70 (plate)",          0.55f, 0.040f, 0.12f,  0.0f, 260.0f, 9500.0f, 1.0f, 0.85f },
    { "Sprężyna (stary piec)",         0.45f, 0.030f, 0.40f,  0.0f, 380.0f, 4200.0f, 0.3f, 0.95f },
    { "Duża hala",                     0.74f, 0.022f, 0.32f, 25.0f, 150.0f, 6500.0f, 1.0f, 0.80f },
    { "Katedra",                       0.90f, 0.009f, 0.18f, 45.0f, 120.0f, 5000.0f, 1.0f, 0.75f },
    { "Sala prób / piwnica",           0.28f, 0.030f, 0.80f,  3.0f, 220.0f, 3800.0f, 0.7f, 1.10f } };
static const int kNumReverbTypes = (int) (sizeof (kReverbTypes) / sizeof (kReverbTypes[0]));
static const char* const kDelayTypes[] = { "Cyfrowe (czyste)", "Taśmowe lat 70 (ciepłe, pływa)", "Slapback (krótkie, rockabilly)" };
static const int kNumDelayTypes = 3;
static const char* const kHarmTypes[] = { "Oktawa w dół", "Kwarta w dół", "Mała tercja w górę", "Wielka tercja w górę", "Kwarta w górę", "Kwinta w górę", "Oktawa w górę", "Rozstrojenie (dubel)" };
static const float kHarmSemis[] = { -12.0f, -5.0f, 3.0f, 4.0f, 5.0f, 7.0f, 12.0f, 0.14f };
static const int kNumHarmTypes = 8;
static const char* const kSpaceTypes[] = { "1 głowica", "2 głowice", "3 głowice" };
static int numTypes (int pedal) { return pedal == pdReverb ? kNumReverbTypes : pedal == pdDelay ? kNumDelayTypes : pedal == pdHarm ? kNumHarmTypes : pedal == pdSpace ? 3 : 0; }
static const char* typeName (int pedal, int t)
{
    t = jlimit (0, jmax (0, numTypes (pedal) - 1), t);
    return pedal == pdReverb ? kReverbTypes[t].name : pedal == pdDelay ? kDelayTypes[t] : pedal == pdHarm ? kHarmTypes[t] : pedal == pdSpace ? kSpaceTypes[t] : "";
}

class Settings
{
public:
    std::atomic<bool> on[pdCount], placed[pdCount]; std::atomic<float> v[pdCount][kMaxKnobs]; std::atomic<int> orderPre[kNumPre], orderPost[kNumPost], type[pdCount], version { 1 }; std::atomic<float> limGr { 0.0f };
    Settings() { resetAll(); }
    void resetAll()
    {
        int a = 0, b = 0;
        for (int i = 0; i < pdCount; ++i)
        {
            on[i] = false; type[i] = 0; placed[i] = kPedals[i].onBoard; for (int k = 0; k < kMaxKnobs; ++k) v[i][k] = kPedals[i].def[k];
            if (i != pdLimiter) { if (kPedals[i].pre) orderPre[a++] = i; else orderPost[b++] = i; }
        }
        ++version;
    }
    void set (int pedal, int knob, float val) { if (pedal < 0 || pedal >= pdCount || knob < 0 || knob >= kMaxKnobs) return; v[pedal][knob] = jlimit (0.0f, 10.0f, std::isfinite (val) ? val : kPedals[pedal].def[knob]); ++version; }
    void setType (int pedal, int t) { type[pedal] = jlimit (0, jmax (0, numTypes (pedal) - 1), t); ++version; }
    void setOn (int pedal, bool b) { on[pedal] = b; if (b) placed[pedal] = true; ++version; }
    void setPlaced (int pedal, bool b) { if (pedal == pdLimiter) return; placed[pedal] = b; if (! b) on[pedal] = false; ++version; }      // kostka na desce albo w szufladzie
    bool anyOn() const { for (auto& o : on) if (o.load()) return true; return false; }
    void move (int pedal, int dir)                                   // zmiana kolejnosci w swojej grupie: zamiana z najblizsza kostka lezaca na desce
    {
        if (pedal == pdLimiter) return; const bool pre = kPedals[pedal].pre; auto* ord = pre ? orderPre : orderPost; const int cnt = pre ? kNumPre : kNumPost;
        int pos = -1; for (int i = 0; i < cnt; ++i) if (ord[i].load() == pedal) pos = i; if (pos < 0) return;
        int np = pos + dir; while (np >= 0 && np < cnt && ! placed[ord[np].load()].load()) np += dir; if (np < 0 || np >= cnt) return;
        const int other = ord[np].load(); ord[np] = pedal; ord[pos] = other; ++version;
    }
    String toString() const
    {
        String s ("2|"); for (int i = 0; i < kNumPre; ++i) s << (i ? "," : "") << orderPre[i].load(); s << "|"; for (int i = 0; i < kNumPost; ++i) s << (i ? "," : "") << orderPost[i].load();
        for (int i = 0; i < pdCount; ++i) { s << "|" << i << ":" << (on[i].load() ? 1 : 0) << ":" << (placed[i].load() ? 1 : 0) << ":" << type[i].load() << ":"; for (int k = 0; k < kPedals[i].nKnobs; ++k) s << (k ? "," : "") << String (v[i][k].load(), 2); }
        return s;
    }
    void fromString (const String& t)
    {
        resetAll(); const auto p = StringArray::fromTokens (cleanSettingsText (t), "|", ""); if (p.size() < 4) return;
        auto ord = [] (const StringArray& ids, std::atomic<int>* dst, int cnt, bool pre)             // kolejnosc: podane kostki (tylko poprawne, bez powtorzen), potem reszta grupy
        {
            std::vector<int> out; for (auto& q : ids) { const int id = q.getIntValue(); if (! q.containsOnly ("0123456789") || q.isEmpty() || id < 0 || id >= pdCount || id == pdLimiter || kPedals[id].pre != pre) continue; if (std::find (out.begin(), out.end(), id) == out.end()) out.push_back (id); }
            for (int i = 0; i < pdCount; ++i) if (i != pdLimiter && kPedals[i].pre == pre && std::find (out.begin(), out.end(), i) == out.end()) out.push_back (i);
            for (int i = 0; i < cnt; ++i) dst[i] = out[(size_t) i];
        };
        if (p[0] == "1")                                                                             // zapis z wersji 0.9.11: 7 kostek, kolejnosc jako "012" i "345"
        {
            if (p.size() < 3 + 7) return; auto digits = [] (const String& o) { StringArray a; for (int i = 0; i < o.length(); ++i) a.add (o.substring (i, i + 1)); return a; };
            ord (digits (p[1]), orderPre, kNumPre, true); ord (digits (p[2]), orderPost, kNumPost, false);
            for (int i = 0; i < 7; ++i) { const auto q = StringArray::fromTokens (p[3 + i], ",", ""); if (q.size() < 5) continue; on[i] = q[0].getIntValue() != 0; for (int k = 0; k < 4; ++k) { const float f = q[1 + k].getFloatValue(); v[i][k] = jlimit (0.0f, 10.0f, std::isfinite (f) ? f : kPedals[i].def[k]); } }
            if (p.size() > 10) { const auto q = StringArray::fromTokens (p[10], ",", ""); for (int i = 0; i < jmin (q.size(), 7); ++i) type[i] = jlimit (0, jmax (0, numTypes (i) - 1), q[i].getIntValue()); }
            ++version; return;
        }
        if (p[0] != "2") return;
        ord (StringArray::fromTokens (p[1], ",", ""), orderPre, kNumPre, true); ord (StringArray::fromTokens (p[2], ",", ""), orderPost, kNumPost, false);
        for (int n = 3; n < p.size(); ++n)
        {
            const auto q = StringArray::fromTokens (p[n], ":", ""); if (q.size() < 5) continue; const int id = q[0].getIntValue(); if (id < 0 || id >= pdCount || ! q[0].containsOnly ("0123456789")) continue;
            on[id] = q[1].getIntValue() != 0; placed[id] = id == pdLimiter || q[2].getIntValue() != 0 || on[id].load(); type[id] = jlimit (0, jmax (0, numTypes (id) - 1), q[3].getIntValue());
            const auto vals = StringArray::fromTokens (q[4], ",", ""); for (int k = 0; k < jmin (vals.size(), kPedals[id].nKnobs); ++k) { const float f = vals[k].getFloatValue(); v[id][k] = jlimit (0.0f, 10.0f, std::isfinite (f) ? f : kPedals[id].def[k]); }
        }
        ++version;
    }
};

class Board
{
public:
    void prepare (double sr)
    {
        fs = sr; chor[0].prep (sr * 0.05); chor[1].prep (sr * 0.05); dly[0].prep (sr * 1.05); dly[1].prep (sr * 1.05);
        reverb.setSampleRate (sr); spring.setSampleRate (sr); for (auto& b : rvPre) b.assign ((size_t) (sr * 0.06) + 8, 0.0f); for (auto& b : rvTmp) b.assign (512, 0.0f); spTmp.assign (512, 0.0f);
        harm.prep (sr * 0.12); for (auto& d : fl) d.prep (sr * 0.03); for (auto& d : sch) d.prep (sr * 0.04); for (auto& d : vib) d.prep (sr * 0.03); for (auto& d : tape) d.prep (sr * 1.2);
        reset();
    }
    void reset()
    {
        cEnv = 0; odHp = odHpX = odLp = 0; sawSat = {}; for (auto& b : sawF) b = {}; for (auto& c : chor) c.clear(); for (auto& d : dly) d.clear();
        lfo = 0; dlp[0] = dlp[1] = 0; limEnv = 0; reverb.reset(); spring.reset(); for (auto& b : rvPre) std::fill (b.begin(), b.end(), 0.0f); for (auto& b : rvF) b = {}; rvW = 0; wow = 0; seen = -1; sawDc = {};
        for (auto& b : mzF) b = {}; mzS1 = mzS2 = {}; mzDc = {}; dsHp = {}; dsS = {}; dsDc = {}; dsLp = dsLp2 = 0; for (auto& b : geF) b = {}; nsEnv = 0; nsG = 1; nsOpen = true;
        for (auto& b : ocF) b = {}; ocEnv = 0; ocPos = false; ocFf1 = ocFf2 = false; bdHp = {}; bdS = {}; bdLp = 0; fzHp = {}; fzS1 = fzS2 = {}; fzDc = {}; fzLp = fzLp2 = 0;
        awEnv = 0; awLp = awBp = 0; sgEnv = 0; sgG = 1; sgArmed = false; harm.clear(); hPh = 0; hLp = 0;
        for (auto& d : fl) d.clear(); for (auto& d : sch) d.clear(); for (auto& d : vib) d.clear(); for (auto& d : tape) d.clear(); flLfo = phLfo = trLfo = scLfo = vbLfo = tpWow = 0; flFb[0] = flFb[1] = 0;
        for (auto& c : phZ) for (auto& z : c) z = 0; phFb[0] = phFb[1] = 0; scLp[0] = scLp[1] = 0; tpLp[0] = tpLp[1] = 0; for (auto& b : spF) b = {};
    }
    // ---- przed wzmacniaczem (mono, czysta gitara po bramce)
    void processPre (float* x, int n, Settings& s)
    {
        sync (s); if (! anyPre) return;
        for (int k = 0; k < kNumPre; ++k) { const int id = pre[k]; if (! onC[id]) continue; switch (id)
        {
            case pdComp: for (int i = 0; i < n; ++i)
                {
                    const float a = std::abs (x[i]); cEnv = a > cEnv ? a + (cEnv - a) * cAtk : a + (cEnv - a) * cRel;
                    const float db = Decibels::gainToDecibels (cEnv, -100.0f), over = db - cThr; x[i] *= (over > 0.0f ? Decibels::decibelsToGain (-over * 0.75f) : 1.0f) * cMake;
                } break;
            case pdOd: for (int i = 0; i < n; ++i)
                {   // styl "zielonej kostki": przester tylko na pasmie powyzej ~720 Hz, czysty sygnal dodany z powrotem, potem filtr tonu
                    const float in = x[i], hp = in - odHpX + odHpR * odHp; odHpX = in; odHp = hp;
                    const float y = in + std::tanh (hp * odGain) * 0.7f; odLp += odLpA * (y - odLp); x[i] = odLp * odLevel;
                } break;
            case pdSaw: for (int i = 0; i < n; ++i)
                {   // styl HM-2: mocne obciecie, potem charakterystyczny korektor (dol ~90 Hz, gorny srodek ~1 kHz i 1,3 kHz)
                    float y = sawDc.run (sawSat.run (x[i] * sawGain)); for (auto& b : sawF) y = b.run (y); x[i] = y * sawLevel;
                } break;
            case pdMetal: for (int i = 0; i < n; ++i)
                {   // styl MT-2: filtr przed przesterem (bez dolu, garb ~900 Hz), dwa stopnie obciecia, potem korektor: dol, przestrajany srodek, gora
                    float y = mzF[1].run (mzF[0].run (x[i])); y = mzS1.run (y * mzGain); y = mzDc.run (mzS2.run (y * 3.0f));
                    y = mzF[5].run (mzF[4].run (mzF[3].run (mzF[2].run (y)))); x[i] = y * mzLevel;
                } break;
            case pdDist: for (int i = 0; i < n; ++i)
                {   // styl DS-1: twarde, lekko niesymetryczne obciecie, galka tonu miesza ciemny i jasny tor
                    float y = dsDc.run (dsS.run (dsHp.run (x[i]) * dsGain + 0.12f)); dsLp += dsLpA * (y - dsLp); dsLp2 += dsLpB * (y - dsLp2);
                    x[i] = (dsLp * (1.0f - dsTone) + (y - dsLp2) * dsTone * 1.3f) * dsLevel;
                } break;
            case pdEq7: for (int i = 0; i < n; ++i) { float y = x[i]; for (auto& b : geF) y = b.run (y); x[i] = y * geLevel; } break;
            case pdNs: for (int i = 0; i < n; ++i)
                {
                    const float a = std::abs (x[i]); nsEnv = a > nsEnv ? a : a + (nsEnv - a) * nsEnvRel; if (nsOpen) { if (nsEnv < nsThr * 0.63f) nsOpen = false; } else if (nsEnv > nsThr) nsOpen = true;
                    const float tg = nsOpen ? 1.0f : 0.0f; nsG = tg > nsG ? tg + (nsG - tg) * nsAtk : tg + (nsG - tg) * nsRel; x[i] *= nsG;
                } break;
            case pdOct: for (int i = 0; i < n; ++i)
                {   // styl OC-2: sygnal po filtrze dolnoprzepustowym, przerzutniki dziela czestotliwosc przez 2 i 4, a wynik odwraca biegunowosc sygnalu
                    const float in = x[i], xl = ocF[1].run (ocF[0].run (in)); const float a = std::abs (xl); ocEnv = a > ocEnv ? a : a + (ocEnv - a) * ocRel; const float h = 0.2f * ocEnv + 1.0e-5f;
                    if (ocPos) { if (xl < -h) ocPos = false; } else if (xl > h) { ocPos = true; ocFf1 = ! ocFf1; if (ocFf1) ocFf2 = ! ocFf2; }
                    const float o1 = ocF[2].run (ocFf1 ? xl : -xl), o2 = ocF[3].run (ocFf2 ? xl : -xl); x[i] = in * ocDry + o1 * ocL1 + o2 * ocL2;
                } break;
            case pdBlues: for (int i = 0; i < n; ++i)
                {   // styl BD-2: miekkie obciecie w calym pasmie, czysty sygnal zostaje pod spodem (reaguje na sile uderzenia)
                    const float in = bdHp.run (x[i]); const float y = 0.75f * bdS.run (in * bdGain) + 0.35f * in; bdLp += bdLpA * (y - bdLp); x[i] = bdLp * bdLevel;
                } break;
            case pdFuzz: for (int i = 0; i < n; ++i)
                {   // styl FZ-2: bardzo duze wzmocnienie, dwa stopnie obciecia (prawie prostokat), wyciety srodek
                    float y = fzS1.run (fzHp.run (x[i]) * fzGain + 0.25f); y = fzDc.run (fzS2.run (y * 4.0f)); fzLp += fzLpA * (y - fzLp); fzLp2 += fzLpB * (y - fzLp2);
                    x[i] = (fzLp * (1.0f - fzTone) * 1.4f + (y - fzLp2) * fzTone * 1.2f) * fzLevel;
                } break;
            case pdWah: for (int i = 0; i < n; ++i)
                {   // styl AW-3: obwiednia uderzenia przestraja filtr pasmowy (filtr o zmiennych stanach)
                    const float in = x[i], a = std::abs (in); awEnv = a > awEnv ? a + (awEnv - a) * awAtk : a + (awEnv - a) * awRel;
                    const float fc = jmin (awMax, awBase * (1.0f + awSens * awEnv)), f = 2.0f * std::sin (3.14159265f * fc / (float) fs);
                    awLp += f * awBp; const float hp = in - awLp - awDamp * awBp; awBp += f * hp; if (! (std::abs (awBp) < 50.0f)) awLp = awBp = 0.0f; x[i] = 0.25f * awLp + awOut * awBp;
                } break;
            case pdSlow: for (int i = 0; i < n; ++i)
                {   // styl SG-1: kazde nowe uderzenie zaczyna od ciszy i narasta
                    const float a = std::abs (x[i]); sgEnv = a > sgEnv ? a + (sgEnv - a) * 0.5f : a + (sgEnv - a) * sgRel;
                    if (sgEnv < sgThr * 0.5f) { sgArmed = true; sgG += (0.0f - sgG) * sgFall; } else if (sgEnv > sgThr || ! sgArmed) { if (sgArmed) { sgArmed = false; sgG = jmin (sgG, 0.02f); } sgG = jmin (1.0f, sgG + sgStep); }
                    x[i] *= sgG;
                } break;
            case pdHarm: for (int i = 0; i < n; ++i)
                {   // styl PS-6: dwa "okna" czytajace linie opoznienia z inna predkoscia, plynnie przenikane
                    const float in = x[i]; harm.push (in); hPh += hInc; if (hPh >= 1.0f) hPh -= 1.0f; if (hPh < 0.0f) hPh += 1.0f; float p2 = hPh + 0.5f; if (p2 >= 1.0f) p2 -= 1.0f;
                    const float w1 = 0.5f - 0.5f * std::cos (6.2831853f * hPh), w2 = 1.0f - w1; const float wet = harm.tap (2.0f + hPh * hWin) * w1 + harm.tap (2.0f + p2 * hWin) * w2;
                    hLp += hLpA * (wet - hLp); x[i] = (in + hLp * hMix) * hLevel;
                } break;
            default: break;
        } }
    }
    // ---- za wzmacniaczem (l, r; r moze byc nullptr)
    void processPost (float* l, float* r, int n, Settings& s)
    {
        sync (s); if (! anyPost) return; const int nch = r != nullptr ? 2 : 1; const float isr = 1.0f / (float) fs;
        for (int k = 0; k < kNumPost; ++k) { const int id = post[k]; if (! onC[id]) continue; switch (id)
        {
            case pdChorus: for (int i = 0; i < n; ++i)
                {
                    lfo += chRate * isr; if (lfo >= 1.0f) lfo -= 1.0f;
                    for (int c = 0; c < nch; ++c)
                    {
                        float* ch = c == 0 ? l : r; const float in = ch[i]; chor[c].push (in);
                        const float dl = (0.012f + chDepth * 0.5f * (1.0f + std::sin (6.2831853f * (lfo + (c == 1 ? 0.25f : 0.0f))))) * (float) fs; ch[i] = in + chor[c].tap (dl) * chMix;
                    }
                } break;
            case pdDelay:
                {
                    const float dnF = jlimit (2.0f, (float) dly[0].size() - 4.0f, dTime * (float) fs);
                    for (int i = 0; i < n; ++i)
                    {
                        wow += 0.7f * isr; if (wow >= 1.0f) wow -= 1.0f;
                        const float dl = dTape ? dnF * (1.0f + 0.0035f * std::sin (6.2831853f * wow)) : dnF;                  // tasma lekko "plywa"
                        for (int c = 0; c < nch; ++c)
                        {
                            float* ch = c == 0 ? l : r; const float in = ch[i]; const float echo = dly[c].tap (dl);
                            dlp[c] += dLpA * (echo - dlp[c]); const float fb = dTape ? std::tanh (dlp[c] * 1.4f) * 0.714f : dlp[c];           // tasma: powtorki ciemniejsze i lekko przesterowane
                            dly[c].push (in + fb * dFb); ch[i] = in + (dTape ? dlp[c] : echo) * dMix;
                        }
                    }
                } break;
            case pdReverb:
                {
                    // poglos liczony osobno ("mokry"): opoznienie wstepne -> poglos -> filtry rodzaju -> domiksowanie do czystego sygnalu
                    const int psz = (int) rvPre[0].size(); const bool st = r != nullptr;
                    for (int o = 0; o < n; o += 512)
                    {
                        const int m = jmin (512, n - o); float* w0 = rvTmp[0].data(); float* w1 = rvTmp[1].data();
                        for (int i = 0; i < m; ++i)
                        {
                            rvPre[0][(size_t) rvW] = l[o + i]; rvPre[1][(size_t) rvW] = st ? r[o + i] : l[o + i]; int rp = rvW - rvPreN; if (rp < 0) rp += psz;
                            w0[i] = rvPre[0][(size_t) rp]; w1[i] = rvPre[1][(size_t) rp]; if (++rvW >= psz) rvW = 0;
                        }
                        reverb.processStereo (w0, w1, m);
                        for (int i = 0; i < m; ++i)
                        {
                            const float a = rvF[2].run (rvF[0].run (w0[i])) * rvMix, b = rvF[3].run (rvF[1].run (w1[i])) * rvMix;
                            if (st) { l[o + i] += a; r[o + i] += b; } else l[o + i] += 0.5f * (a + b);
                        }
                    }
                } break;
            case pdFlanger: for (int i = 0; i < n; ++i)
                {   // styl BF-2: bardzo krotkie, plywajace opoznienie ze sprzezeniem zwrotnym
                    flLfo += flRate * isr; if (flLfo >= 1.0f) flLfo -= 1.0f;
                    for (int c = 0; c < nch; ++c)
                    {
                        float* ch = c == 0 ? l : r; const float in = ch[i]; const float m = 0.5f + 0.5f * std::sin (6.2831853f * (flLfo + (c == 1 ? 0.25f : 0.0f)));
                        const float wet = fl[c].tap ((flBase + flDepth * m) * (float) fs); fl[c].push (in + std::tanh (wet * flRes)); flFb[c] = wet; ch[i] = 0.75f * (in + wet);
                    }
                } break;
            case pdPhaser: for (int i = 0; i < n; ++i)
                {   // styl PH-1: cztery filtry wszechprzepustowe przestrajane wolnym generatorem
                    phLfo += phRate * isr; if (phLfo >= 1.0f) phLfo -= 1.0f;
                    for (int c = 0; c < nch; ++c)
                    {
                        float* ch = c == 0 ? l : r; const float in = ch[i]; const float m = 0.5f + 0.5f * std::sin (6.2831853f * (phLfo + (c == 1 ? 0.15f : 0.0f)));
                        const float fc = 220.0f * std::pow (phSpan, m), t = std::tan (3.14159265f * jmin (fc, 0.4f * (float) fs) * isr), a = (t - 1.0f) / (t + 1.0f);
                        float y = in + phFb[c] * phRes; for (auto& z : phZ[c]) { const float o = a * y + z; z = y - a * o; y = o; } phFb[c] = std::tanh (y); ch[i] = 0.6f * (in + y * phMix);
                    }
                } break;
            case pdTrem: for (int i = 0; i < n; ++i)
                {
                    trLfo += trRate * isr; if (trLfo >= 1.0f) trLfo -= 1.0f; const float sh = std::tanh (std::sin (6.2831853f * trLfo) * trK) * trKn, g = (1.0f - trDepth * (0.5f + 0.5f * sh)) * (1.0f + 0.35f * trDepth);
                    l[i] *= g; if (r != nullptr) r[i] *= g;
                } break;
            case pdSuperCh: for (int i = 0; i < n; ++i)
                {   // styl CH-1: lewy i prawy kanal plywaja w przeciwne strony = szeroko
                    scLfo += scRate * isr; if (scLfo >= 1.0f) scLfo -= 1.0f; const float sn = std::sin (6.2831853f * scLfo);
                    for (int c = 0; c < nch; ++c)
                    {
                        float* ch = c == 0 ? l : r; const float in = ch[i]; sch[c].push (in); const float wet = sch[c].tap ((0.009f + scDepth * (c == 1 ? -sn : sn)) * (float) fs);
                        scLp[c] += scLpA * (wet - scLp[c]); ch[i] = in + scLp[c] * scMix;
                    }
                } break;
            case pdVib: for (int i = 0; i < n; ++i)
                {
                    vbLfo += vbRate * isr; if (vbLfo >= 1.0f) vbLfo -= 1.0f; const float d = (0.005f + vbDepth * std::sin (6.2831853f * vbLfo)) * (float) fs;
                    for (int c = 0; c < nch; ++c) { float* ch = c == 0 ? l : r; vib[c].push (ch[i]); ch[i] = vib[c].tap (d); }
                } break;
            case pdSpace:
                {   // styl RE-2: tasma z 1-3 glowicami (co 1x, 2x, 3x czasu), ciemne i lekko przesterowane powtorki + poglos sprezynowy
                    for (int o = 0; o < n; o += 512)
                    {
                        const int m = jmin (512, n - o); float* sp = spTmp.data();
                        for (int i = 0; i < m; ++i)
                        {
                            tpWow += 0.55f * isr; if (tpWow >= 1.0f) tpWow -= 1.0f; const float wv = 1.0f + 0.004f * std::sin (6.2831853f * tpWow); float mono = 0.0f;
                            for (int c = 0; c < nch; ++c)
                            {
                                float* ch = c == 0 ? l : r; const float in = ch[o + i]; const float t1 = tpTime * wv * (float) fs; float echo = tape[c].tap (t1), last = echo;
                                if (tpHeads > 1) { last = tape[c].tap (2.0f * t1); echo += 0.8f * last; } if (tpHeads > 2) { last = tape[c].tap (3.0f * t1); echo += 0.65f * last; }
                                tpLp[c] += tpLpA * (last - tpLp[c]); tape[c].push (in + std::tanh (tpLp[c] * 1.3f) * 0.77f * tpFb); ch[o + i] = in + echo * tpMix; mono += in + echo * tpMix * 0.5f;
                            }
                            sp[i] = spF[0].run (mono / (float) nch);
                        }
                        if (tpRev > 0.0005f) { spring.processMono (sp, m); for (int i = 0; i < m; ++i) { const float w = spF[1].run (sp[i]) * tpRev; l[o + i] += w; if (r != nullptr) r[o + i] += w; } }
                    }
                } break;
            default: break;
        } }
    }
    // ---- limiter: ostatni w torze (po korektorze)
    static float ceilDb (float knob) { return -12.1f + 1.2f * knob; }                 // galka "Sufit" 0..10 -> -12.1 .. -0.1 dBFS
    void processLimiter (float* l, float* r, int n, Settings& s)
    {
        sync (s); if (! onC[pdLimiter]) { s.limGr.store (0.0f, std::memory_order_relaxed); return; }
        float minG = 1.0f;
        for (int i = 0; i < n; ++i)
        {
            const float a = jmax (std::abs (l[i]), r != nullptr ? std::abs (r[i]) : 0.0f) * limIn; limEnv = a > limEnv ? a : a + (limEnv - a) * limRel;
            const float g = limEnv > limCeil ? limCeil / limEnv : 1.0f; if (g < minG) minG = g;
            l[i] = jlimit (-limCeil, limCeil, l[i] * limIn * g); if (r != nullptr) r[i] = jlimit (-limCeil, limCeil, r[i] * limIn * g);
        }
        s.limGr.store (Decibels::gainToDecibels (minG, -60.0f), std::memory_order_relaxed);
    }
private:
    struct BQ { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; float run (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
                void peak (double sr, double f, double db, double q) { f = jmin (f, sr * 0.45); const double A = std::pow (10.0, db / 40.0), w = 6.283185307 * f / sr, al = std::sin (w) / (2.0 * q), c = std::cos (w), a0 = 1.0 + al / A;
                    b0 = (float) ((1.0 + al * A) / a0); b1 = (float) (-2.0 * c / a0); b2 = (float) ((1.0 - al * A) / a0); a1 = (float) (-2.0 * c / a0); a2 = (float) ((1.0 - al / A) / a0); }
                void lowPass (double sr, double f) { const double w = 6.283185307 * jmin (f, sr * 0.45) / sr, al = std::sin (w) / 1.414, c = std::cos (w), a0 = 1.0 + al;
                    b0 = (float) ((1.0 - c) / 2.0 / a0); b1 = (float) ((1.0 - c) / a0); b2 = b0; a1 = (float) (-2.0 * c / a0); a2 = (float) ((1.0 - al) / a0); }
                void highPass (double sr, double f) { const double w = 6.283185307 * jmin (f, sr * 0.45) / sr, al = std::sin (w) / 1.414, c = std::cos (w), a0 = 1.0 + al;
                    b0 = (float) ((1.0 + c) * 0.5 / a0); b1 = (float) (-(1.0 + c) / a0); b2 = b0; a1 = (float) (-2.0 * c / a0); a2 = (float) ((1.0 - al) / a0); } };
    static float lnCosh (float v) { const float a = std::abs (v); return a + std::log1p (std::exp (-2.0f * a)) - 0.69314718f; }
    struct Sat { float prev = 0; float run (float v) { const float dv = v - prev; const float y = std::abs (dv) < 1.0e-4f ? std::tanh (0.5f * (v + prev)) : (lnCosh (v) - lnCosh (prev)) / dv; prev = v; return y; } };   // tanh z wygladzaniem (mniej aliasingu)
    struct Dc { float x1 = 0, y1 = 0; float run (float x) { const float y = x - x1 + 0.9995f * y1; x1 = x; y1 = y; return y; } };
    struct DL { std::vector<float> b; int w = 0; void prep (double n) { b.assign ((size_t) jmax (16.0, n) + 8, 0.0f); w = 0; } void clear() { std::fill (b.begin(), b.end(), 0.0f); w = 0; } int size() const { return (int) b.size(); }
                void push (float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
                float tap (float d) const { const int sz = (int) b.size(); d = jlimit (1.0f, (float) sz - 3.0f, d); float rp = (float) w - d; if (rp < 0.0f) rp += (float) sz; const int i0 = (int) rp; const float fr = rp - (float) i0;
                                            return b[(size_t) (i0 % sz)] * (1.0f - fr) + b[(size_t) ((i0 + 1) % sz)] * fr; } };
    static float lpA (float hz, float sr) { return 1.0f - std::exp (-6.2831853f * jmin (hz, 0.45f * sr) / sr); }
    void sync (Settings& s)
    {
        const int ver = s.version.load(); if (ver == seen) return; seen = ver; const float sr = (float) fs;
        anyPre = anyPost = false; for (int i = 0; i < pdCount; ++i) { onC[i] = s.on[i].load() && (i == pdLimiter || s.placed[i].load()); if (onC[i] && i != pdLimiter) { if (kPedals[i].pre) anyPre = true; else anyPost = true; } }
        for (int i = 0; i < kNumPre; ++i) pre[i] = jlimit (0, pdCount - 1, s.orderPre[i].load()); for (int i = 0; i < kNumPost; ++i) post[i] = jlimit (0, pdCount - 1, s.orderPost[i].load());
        auto V = [&s] (int p, int k) { return s.v[p][k].load(); }; auto dB = [] (float d) { return Decibels::decibelsToGain (d); };
        // kompresor: sustain = nizszy prog + wiecej makijazu; atak 1..30 ms
        cThr = -12.0f - 3.2f * V (pdComp, 0); cMake = dB (V (pdComp, 0) * 1.6f + (V (pdComp, 2) - 5.0f) * 2.4f);
        cAtk = std::exp (-1.0f / ((0.001f + 0.003f * V (pdComp, 1)) * sr)); cRel = std::exp (-1.0f / (0.15f * sr));
        // overdrive
        odGain = 2.0f + 7.0f * V (pdOd, 0); odHpR = 1.0f - 6.2831853f * 720.0f / sr; odLpA = lpA (900.0f + 520.0f * V (pdOd, 1), sr); odLevel = dB ((V (pdOd, 2) - 5.0f) * 3.0f - 3.0f);
        // pila
        sawGain = 4.0f + 16.0f * V (pdSaw, 0); sawF[0].peak (fs, 90.0, (V (pdSaw, 1) - 5.0f) * 3.0, 0.9); sawF[1].peak (fs, 1000.0, (V (pdSaw, 2) - 5.0f) * 3.2, 1.3); sawF[2].peak (fs, 1350.0, (V (pdSaw, 2) - 5.0f) * 1.6, 1.6);
        sawF[3].lowPass (fs, 7500.0); sawLevel = dB ((V (pdSaw, 3) - 5.0f) * 3.0f - 16.0f);
        // strefa metalu
        mzF[0].highPass (fs, 95.0); mzF[1].peak (fs, 900.0, 9.0, 0.7); mzGain = 5.0f * std::pow (40.0f, V (pdMetal, 0) * 0.1f);
        mzF[2].peak (fs, 105.0, (V (pdMetal, 1) - 5.0f) * 3.0, 0.8); mzF[3].peak (fs, 200.0 * std::pow (25.0, V (pdMetal, 3) * 0.1), (V (pdMetal, 2) - 5.0f) * 3.0, 1.0); mzF[4].peak (fs, 5000.0, (V (pdMetal, 4) - 5.0f) * 3.0, 0.6); mzF[5].lowPass (fs, 9000.0);
        mzLevel = dB ((V (pdMetal, 5) - 5.0f) * 3.0f - 15.0f);
        // distortion, blues, fuzz
        dsHp.highPass (fs, 70.0); dsGain = 3.0f * std::pow (30.0f, V (pdDist, 0) * 0.1f); dsLpA = lpA (900.0f, sr); dsLpB = lpA (1500.0f, sr); dsTone = 0.1f * V (pdDist, 1); dsLevel = dB ((V (pdDist, 2) - 5.0f) * 3.0f - 9.0f);
        bdHp.highPass (fs, 40.0); bdGain = std::pow (25.0f, V (pdBlues, 0) * 0.1f); bdLpA = lpA (1200.0f * std::pow (6.0f, V (pdBlues, 1) * 0.1f), sr); bdLevel = dB ((V (pdBlues, 2) - 5.0f) * 3.0f - 3.0f);
        fzHp.highPass (fs, 35.0); fzGain = 20.0f * std::pow (20.0f, V (pdFuzz, 0) * 0.1f); fzLpA = lpA (420.0f, sr); fzLpB = lpA (1800.0f, sr); fzTone = 0.1f * V (pdFuzz, 1); fzLevel = dB ((V (pdFuzz, 2) - 5.0f) * 3.0f - 17.0f);
        // korektor 7 pasm
        { const double f[7] = { 100, 200, 400, 800, 1600, 3200, 6400 }; for (int i = 0; i < 7; ++i) geF[i].peak (fs, f[i], (V (pdEq7, i) - 5.0f) * 3.0, 1.4); geLevel = dB ((V (pdEq7, 7) - 5.0f) * 3.0f); }
        // tlumik szumow
        nsThr = dB (-75.0f + 4.5f * V (pdNs, 0)); nsEnvRel = std::exp (-1.0f / (0.02f * sr)); nsAtk = std::exp (-1.0f / (0.001f * sr)); nsRel = std::exp (-1.0f / ((0.005f + 0.02f * V (pdNs, 1)) * sr));
        // oktawer
        ocF[0].lowPass (fs, 380.0); ocF[1].lowPass (fs, 380.0); ocF[2].lowPass (fs, 320.0); ocF[3].lowPass (fs, 190.0); ocRel = std::exp (-1.0f / (0.03f * sr)); ocL1 = 0.28f * V (pdOct, 0); ocL2 = 0.34f * V (pdOct, 1); ocDry = 0.125f * V (pdOct, 2);
        // auto-wah
        awAtk = std::exp (-1.0f / (0.004f * sr)); awRel = std::exp (-1.0f / (0.14f * sr)); awSens = 6.0f * V (pdWah, 0); awBase = 250.0f * std::pow (6.0f, V (pdWah, 1) * 0.1f); awMax = jmin (3800.0f, sr / 7.0f);
        awDamp = 1.0f / (1.0f + 0.9f * V (pdWah, 2)); awOut = 0.9f + 0.9f * awDamp;
        // smyczek
        sgThr = dB (-62.0f + 4.0f * V (pdSlow, 0)); sgRel = std::exp (-1.0f / (0.03f * sr)); sgFall = 1.0f - std::exp (-1.0f / (0.02f * sr)); sgStep = 1.0f / ((0.05f + 0.1f * V (pdSlow, 1)) * sr);
        // harmonizer
        { const float semi = kHarmSemis[jlimit (0, kNumHarmTypes - 1, s.type[pdHarm].load())], ratio = std::pow (2.0f, semi / 12.0f); hWin = 0.045f * sr; hInc = (1.0f - ratio) / hWin;
          hMix = 0.2f * V (pdHarm, 0); hLevel = dB ((V (pdHarm, 1) - 5.0f) * 2.4f - 0.3f * V (pdHarm, 0)); hLpA = lpA (5500.0f, sr); }
        // chorus, delay, poglos
        chRate = 0.15f + 0.45f * V (pdChorus, 0); chDepth = 0.0004f + 0.0007f * V (pdChorus, 1); chMix = 0.09f * V (pdChorus, 2);
        { const int dt = s.type[pdDelay].load(); dTape = dt == 1; const float lpHz = dt == 0 ? 9000.0f : dt == 1 ? 2400.0f : 4500.0f; dLpA = lpA (lpHz, sr);
          dTime = dt == 2 ? 0.06f + 0.012f * V (pdDelay, 0) : 0.05f + 0.095f * V (pdDelay, 0); dFb = jmin (dt == 2 ? 0.3f : 0.85f, (dt == 2 ? 0.03f : 0.085f) * V (pdDelay, 1)); dMix = 0.08f * V (pdDelay, 2); }
        { const auto& rt = kReverbTypes[jlimit (0, kNumReverbTypes - 1, s.type[pdReverb].load())]; const float dk = V (pdReverb, 1);
          juce::Reverb::Parameters rp; rp.roomSize = jmin (0.99f, rt.roomBase + rt.roomScale * V (pdReverb, 0)); rp.damping = jlimit (0.0f, 1.0f, rt.dampBase * 0.5f + 0.05f * dk); rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.width = rt.width; reverb.setParameters (rp);
          rvPreN = jlimit (0, (int) rvPre[0].size() - 2, (int) (rt.preMs * 0.001f * sr)); rvMix = 0.045f * V (pdReverb, 2) * rt.gain;
          const double lp = jmin (0.45 * fs, (double) rt.lp * (1.3 - 0.06 * dk)); rvF[0].highPass (fs, rt.hp); rvF[1].highPass (fs, rt.hp); rvF[2].lowPass (fs, lp); rvF[3].lowPass (fs, lp); }
        // flanger, phaser, tremolo, super chorus, vibrato
        flBase = 0.0005f + 0.00055f * V (pdFlanger, 0); flDepth = flBase * 0.09f * V (pdFlanger, 1) + 0.0002f * V (pdFlanger, 1); flRate = 0.05f * std::pow (100.0f, V (pdFlanger, 2) * 0.1f); flRes = 0.092f * V (pdFlanger, 3);
        phRate = 0.05f * std::pow (160.0f, V (pdPhaser, 0) * 0.1f); phSpan = 1.5f + 1.6f * V (pdPhaser, 1); phMix = 1.0f; phRes = 0.085f * V (pdPhaser, 2);
        trRate = std::pow (15.0f, V (pdTrem, 0) * 0.1f); trDepth = 0.1f * V (pdTrem, 1); trK = 1.0f + 1.5f * V (pdTrem, 2); trKn = 1.0f / std::tanh (trK);
        scRate = 0.1f * std::pow (60.0f, V (pdSuperCh, 0) * 0.1f); scDepth = 0.0003f + 0.00042f * V (pdSuperCh, 1); scLpA = lpA (2000.0f * std::pow (5.0f, V (pdSuperCh, 2) * 0.1f), sr); scMix = 0.1f * V (pdSuperCh, 3);
        vbRate = 2.0f + 0.8f * V (pdVib, 0); vbDepth = 0.0003f * V (pdVib, 1) / (0.5f + 0.25f * vbRate);
        // echo tasmowe + sprezyna
        tpHeads = 1 + jlimit (0, 2, s.type[pdSpace].load()); tpTime = 0.07f + 0.026f * V (pdSpace, 0); tpFb = jmin (0.9f, 0.09f * V (pdSpace, 1)); tpMix = 0.08f * V (pdSpace, 2); tpRev = 0.03f * V (pdSpace, 3); tpLpA = lpA (2300.0f, sr);
        { juce::Reverb::Parameters rp; rp.roomSize = 0.62f; rp.damping = 0.45f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.width = 0.2f; spring.setParameters (rp); spF[0].highPass (fs, 380.0); spF[1].lowPass (fs, 4200.0); }
        // limiter: wzmocnienie 0..+18 dB, sufit -12..0 dB (galka 10 = 0 dB), powrot 20..500 ms
        limIn = dB (1.8f * V (pdLimiter, 0)); limCeil = dB (ceilDb (V (pdLimiter, 1))); limRel = 1.0f - std::exp (-1.0f / ((0.02f + 0.048f * V (pdLimiter, 2)) * sr));
    }
    double fs = 48000.0; int seen = -1, pre[kNumPre] {}, post[kNumPost] {}; bool onC[pdCount] {}, anyPre = false, anyPost = false;
    float cEnv = 0, cThr = -28, cMake = 1, cAtk = 0.99f, cRel = 0.999f, odHp = 0, odHpX = 0, odHpR = 0.9f, odLp = 0, odLpA = 0.3f, odGain = 20, odLevel = 1, sawGain = 100, sawLevel = 0.3f;
    float lfo = 0, chRate = 1, chDepth = 0.003f, chMix = 0.4f, dTime = 0.4f, dFb = 0.3f, dMix = 0.25f, dlp[2] {}, limEnv = 0, limIn = 1, limCeil = 0.89f, limRel = 0.001f;
    BQ sawF[4], rvF[4], mzF[6], geF[7], ocF[4], spF[2], dsHp, bdHp, fzHp; Sat sawSat, mzS1, mzS2, dsS, bdS, fzS1, fzS2; Dc sawDc, mzDc, dsDc, fzDc;
    DL chor[2], dly[2], harm, fl[2], sch[2], vib[2], tape[2]; std::vector<float> rvPre[2], rvTmp[2], spTmp; juce::Reverb reverb, spring; int rvW = 0, rvPreN = 0, tpHeads = 1; float rvMix = 0.1f, dLpA = 0.45f, wow = 0; bool dTape = false;
    float mzGain = 50, mzLevel = 0.2f, dsGain = 20, dsLp = 0, dsLp2 = 0, dsLpA = 0.1f, dsLpB = 0.2f, dsTone = 0.5f, dsLevel = 0.3f, geLevel = 1, nsEnv = 0, nsG = 1, nsThr = 0.001f, nsEnvRel = 0.99f, nsAtk = 0.9f, nsRel = 0.999f; bool nsOpen = true;
    float ocEnv = 0, ocRel = 0.999f, ocL1 = 1, ocL2 = 0, ocDry = 1; bool ocPos = false, ocFf1 = false, ocFf2 = false;
    float bdGain = 5, bdLp = 0, bdLpA = 0.3f, bdLevel = 0.7f, fzGain = 100, fzLp = 0, fzLp2 = 0, fzLpA = 0.05f, fzLpB = 0.2f, fzTone = 0.4f, fzLevel = 0.15f;
    float awEnv = 0, awLp = 0, awBp = 0, awAtk = 0.9f, awRel = 0.999f, awSens = 30, awBase = 400, awMax = 3500, awDamp = 0.2f, awOut = 1, sgEnv = 0, sgG = 1, sgThr = 0.01f, sgRel = 0.999f, sgFall = 0.01f, sgStep = 0.0001f; bool sgArmed = false;
    float hPh = 0, hInc = 0, hWin = 2000, hMix = 1, hLevel = 1, hLp = 0, hLpA = 0.5f;
    float flLfo = 0, flBase = 0.002f, flDepth = 0.002f, flRate = 0.3f, flRes = 0.5f, flFb[2] {}, phLfo = 0, phRate = 0.5f, phSpan = 10, phMix = 1, phRes = 0.3f, phZ[2][4] {}, phFb[2] {};
    float trLfo = 0, trRate = 5, trDepth = 0.6f, trK = 1, trKn = 1.3f, scLfo = 0, scRate = 0.6f, scDepth = 0.002f, scLp[2] {}, scLpA = 0.5f, scMix = 0.5f, vbLfo = 0, vbRate = 5, vbDepth = 0.001f;
    float tpWow = 0, tpTime = 0.17f, tpFb = 0.4f, tpMix = 0.3f, tpRev = 0.07f, tpLp[2] {}, tpLpA = 0.3f;
};
} // namespace eltfx
