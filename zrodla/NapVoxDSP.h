// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR Vox - efekt wokalowy: bramka szumow, HARMONIZER (przesuw wysokosci, glosy + podoktawa do growlu), VOCODER (nosna: pila/szum,
// sledzi wysokosc glosu albo stala nuta/akord), GLOWA (zestawy przesterowan pod wokal) i PACZKA (filtry-glosniki: 4x12, megafon, telefon, radio...).
// Silnik bez zaleznosci od JUCE. Autor pomyslu: Ron Cyanide / Fekalia Diabla. 
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstring>
#include <cstdint>

namespace nv
{
enum { pGateThr, pGateRel, pHarmOn, pDry, pSub, pH1St, pH1Lvl, pH2St, pH2Lvl, pSpread, pGrain,
       pVocOn, pVocMix, pVocMode, pVocNote, pVocChord, pVocTrans, pVocNoise, pVocFormant, pVocBw, pVocRel, pVocSib,
       pHead, pDrive, pLow, pMid, pHigh, pCab, pCabMic, pMix, pLevel, pRef,
       pRough, pComp, pChorus, pMidF, pDeEss, pCount };

static const float kPi = 3.14159265358979f;
static const float kRefHz[9] = { 440.0f, 432.0f, 415.0f, 425.0f, 435.0f, 438.0f, 442.0f, 444.0f, 448.0f };      // kamerton A4: standard, 432 ("kosmiczny"), barok 415 itd.
static inline float clampf (float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float refHz (float idx) { return kRefHz[(int) clampf (std::floor (idx + 0.5f), 0.0f, 8.0f)]; }

struct BQ                                                   // filtr biquad RBJ (forma transponowana II)
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set (float nb0, float nb1, float nb2, float na0, float na1, float na2) { b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0; }
    static void trig (double fs, float f, float& w, float& c, float& s) { w = 2.0f * kPi * clampf (f, 10.0f, (float) fs * 0.49f) / (float) fs; c = std::cos (w); s = std::sin (w); }
    void lp (double fs, float f, float q = 0.7071f) { float w, c, s; trig (fs, f, w, c, s); const float al = s / (2 * q); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
    void hp (double fs, float f, float q = 0.7071f) { float w, c, s; trig (fs, f, w, c, s); const float al = s / (2 * q); set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
    void bp (double fs, float f, float q) { float w, c, s; trig (fs, f, w, c, s); const float al = s / (2 * q); set (al, 0, -al, 1 + al, -2 * c, 1 - al); }
    void peak (double fs, float f, float db, float q) { float w, c, s; trig (fs, f, w, c, s); const float A = std::pow (10.0f, db / 40.0f), al = s / (2 * q); set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
    void lowShelf (double fs, float f, float db) { float w, c, s; trig (fs, f, w, c, s); const float A = std::pow (10.0f, db / 40.0f), sa = 2 * std::sqrt (A) * s / (2 * 0.7071f);
        set (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa), (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa); }
    void highShelf (double fs, float f, float db) { float w, c, s; trig (fs, f, w, c, s); const float A = std::pow (10.0f, db / 40.0f), sa = 2 * std::sqrt (A) * s / (2 * 0.7071f);
        set (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa), (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa); }
    inline float process (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
    float mag (double fs, float f) const { const float w = 2 * kPi * f / (float) fs, c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
        const float nr = b0 + b1 * c1 + b2 * c2, ni = -(b1 * s1 + b2 * s2), dr = 1 + a1 * c1 + a2 * c2, di = -(a1 * s1 + a2 * s2); return std::sqrt ((nr * nr + ni * ni) / std::max (1.0e-20f, dr * dr + di * di)); }
};

// ---- Paczki (symulacja glosnika/mikrofonu filtrami): wysokie/niskie odciecie + do 3 garbow
struct CabDef { const char* name; float hp, lp; float pf[3], pg[3], pq[3]; };
static const int kNumCabs = 8;
static const CabDef kCabs[kNumCabs] = {
    { "Bez paczki",                         0,    0,     { 0, 0, 0 },          { 0, 0, 0 },        { 1, 1, 1 } },
    { "Paczka 4x12 (ostra, metal)",         85,   5200,  { 130, 2600, 420 },   { 3.5f, 4.5f, -3 }, { 1.2f, 1.1f, 1.0f } },
    { "Paczka 2x12 (combo)",                100,  6000,  { 180, 1900, 4200 },  { 2.5f, 3.0f, 2 },  { 1.0f, 0.9f, 1.2f } },
    { "Paczka 1x12 (vintage)",              120,  4500,  { 220, 900, 2800 },   { 3.0f, 3.5f, 2 },  { 0.9f, 1.0f, 1.0f } },
    { "Megafon",                            600,  3400,  { 1500, 900, 2500 },  { 8.0f, 3.0f, 3 },  { 2.0f, 1.5f, 1.5f } },
    { "Telefon",                            320,  3300,  { 1100, 2200, 700 },  { 6.0f, 3.0f, 2 },  { 1.5f, 1.5f, 1.5f } },
    { "Radio AM",                           250,  4300,  { 1200, 2400, 600 },  { 4.0f, 2.0f, 2 },  { 1.2f, 1.2f, 1.2f } },
    { "Mikrofon dynamiczny (bullet)",       280,  4200,  { 1800, 900, 3200 },  { 6.0f, 2.0f, 3 },  { 1.5f, 1.2f, 1.5f } } };

static inline void designCab (BQ* f, int& n, double fs, int cab, float mic)
{
    n = 0; const auto& c = kCabs[std::max (0, std::min (kNumCabs - 1, cab))]; if (cab <= 0) return;
    f[n++].hp (fs, c.hp); f[n++].hp (fs, c.hp, 0.9f);
    for (int i = 0; i < 3; ++i) if (std::abs (c.pg[i]) > 0.01f) f[n++].peak (fs, c.pf[i], c.pg[i], c.pq[i]);
    const float lpf = c.lp * (0.6f + 0.8f * clampf (mic, 0.0f, 1.0f)); f[n++].lp (fs, lpf); f[n++].lp (fs, lpf, 0.6f);
}

struct Preset { const char* name; float v[pCount]; };
//                    gThr gRel hOn dry  sub  h1St  h1L  h2St  h2L  sprd grain  vOn vMix vMode vNote vChord vTr  vNoise vForm vBw  vRel vSib  head drive low mid high cab mic  mix  lvl
static const Preset kPresets[] = {
 { "Growl – death metal (podoktawa + hi-gain + 4x12)", { -52, 120, 1, 1.0f, 0.75f, 0, 0.0f, 0, 0.0f, 0.3f, 44, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 3, 7.0f, 3, -3, -2, 1, 0.5f, 1.0f, -15.5, 0, 0.3, 0.55, 0, 900, 0.25 } },
 { "Growl – klasyczny death (Corpsegrinder / Obituary)", { -50, 130, 1, 1.0, 0.6, 0, 0, 0, 0, 0.3, 44, 0, 0, 0, 45, 0, 0, 0.3, 0, 1, 30, 0.3, 2, 3.5, 3, 2, -3, 2, 0.5, 1.0, -14, 0, 0.35, 0.6, 0.0, 900, 0.3 } },
 { "Growl – Immolation (głęboki, rezonujący, średni dół)", { -50, 140, 1, 1.0, 0.45, -5, 0.2, 0, 0, 0.35, 46, 0, 0, 0, 45, 0, 0, 0.3, 0, 1, 30, 0.3, 2, 2.5, 4, 2, -2, 3, 0.45, 1.0, -13, 0, 0.25, 0.7, 0.1, 700, 0.25 } },
 { "Gardłowy / slam (pig squeal, bardzo nisko)", { -48, 160, 1, 0.6, 0.95, -19, 0.5, 0, 0, 0.4, 48, 0, 0, 0, 45, 0, 0, 0.3, 0, 1, 30, 0.3, 4, 5.0, 5, 1, -5, 1, 0.45, 1.0, -17, 0, 0.6, 0.8, 0.0, 600, 0.4 } },
 { "Black metal – skrzek (rasp, chrypa)", { -48, 90, 1, 1.0, 0.0, 12, 0.12, 0, 0, 0.5, 36, 0, 0, 0, 45, 0, 0, 0.3, 0, 1, 30, 0.3, 5, 6.0, -6, 3, 3, 2, 0.7, 1.0, -23, 0, 0.45, 0.55, 0.0, 2600, 0.6 } },
 { "Hardcore / thrash – krzyk (przód w środku)", { -52, 100, 0, 1.0, 0.0, 0, 0, 0, 0, 0.3, 40, 0, 0, 0, 45, 0, 0, 0.3, 0, 1, 30, 0.3, 2, 3.0, -2, 4, 1, 2, 0.5, 1.0, -13, 0, 0.1, 0.75, 0.15, 1800, 0.35 } },
 { "Deathcore – growl + wysoki krzyk (warstwy)", { -50, 120, 1, 0.9, 0.7, 12, 0.35, 0, 0, 0.6, 44, 0, 0, 0, 45, 0, 0, 0.3, 0, 1, 30, 0.3, 3, 5.0, 3, 1, 2, 1, 0.5, 1.0, -18, 0, 0.4, 0.8, 0.1, 1200, 0.4 } },
 { "King Diamond – falset + demon (dubel)", { -55, 180, 1, 1.0, 0.25, 12, 0.28, -5, 0.18, 0.8, 40, 0, 0, 0, 45, 0, 0, 0.3, 0, 1, 30, 0.3, 2, 1.5, -3, 2, 4, 0, 0.5, 0.9, -8, 0, 0.0, 0.65, 0.55, 3200, 0.55 } },
 { "Halford / Dio – czysty heavy (moc)", { -55, 160, 0, 1.0, 0.0, 0, 0, 0, 0, 0.3, 40, 0, 0, 0, 45, 0, 0, 0.3, 0, 1, 30, 0.3, 1, 1.5, -2, 2, 3, 0, 0.5, 1.0, 1, 0, 0.0, 0.7, 0.2, 3000, 0.5 } },
 { "Doom – żałobny growl (niski, długi zanik)", { -54, 300, 1, 0.9, 0.7, -7, 0.15, 0, 0, 0.4, 50, 0, 0, 0, 45, 0, 0, 0.3, 0, 1, 30, 0.3, 2, 2.5, 4, 0, -4, 3, 0.4, 1.0, -15, 0, 0.3, 0.6, 0.1, 800, 0.3 } },
 { "Growl – głęboki (dwie podoktawy + fuzz)", { -52, 120, 1, 0.6f, 0.9f, -19, 0.55f, 0, 0.0f, 0.4f, 48, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 4, 6.0f, 4, -2, -3, 1, 0.45f, 1.0f, -17, 0, 0.35, 0.6, 0, 800, 0.25 } },
 { "Wokal black metal (rzężenie: radio AM + tranzystor)", { -50, 100, 1, 1.0f, 0.0f, 12, 0.25f, 0, 0.0f, 0.5f, 36, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 5, 8.0f, -6, 2, 3, 6, 0.6f, 1.0f, -21, 0, 0.4, 0.5, 0, 2400, 0.5 } },
 { "Wokal doom (podoktawa + fuzz + 1x12)", { -52, 160, 1, 0.8f, 0.6f, 0, 0.0f, 0, 0.0f, 0.3f, 50, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 4, 5.0f, 4, 0, -3, 3, 0.4f, 1.0f, -19.5, 0, 0.25, 0.55, 0, 800, 0.25 } },
 { "Demon (−12, −19, +0,15 st – dubel)", { -52, 150, 1, 0.5f, 0.8f, -19, 0.45f, 0.15f, 0.4f, 0.8f, 46, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 0, 0.0f, 0, 0, 0, 0, 0.5f, 1.0f, 1, 0, 0.1, 0.4, 0.15, 750, 0.2 } },
 { "Chór: tercja i kwinta w górę (+4, +7)", { -55, 150, 1, 1.0f, 0.0f, 4, 0.55f, 7, 0.5f, 0.9f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 0, 0.0f, 0, 0, 0, 0, 0.5f, 0.85f, 0.5, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Podwojenie wokalu (±0,12 st)", { -55, 150, 1, 1.0f, 0.0f, 0.12f, 0.5f, -0.12f, 0.5f, 1.0f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 0, 0.0f, 0, 0, 0, 0, 0.5f, 0.9f, 0.5, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Oktawa w górę (cienki duch)", { -55, 150, 1, 0.8f, 0.0f, 12, 0.35f, 0, 0.0f, 0.5f, 36, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 0, 0.0f, 0, 0, 0, 0, 0.5f, 0.9f, 2, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Robot – vocoder (podąża za głosem)", { -55, 150, 0, 0.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 1, 1, 0, 45, 0, 0, 0.3f, 0, 1, 20, 0.5f, 0, 0.0f, 0, 0, 0, 0, 0.5f, 1.0f, -0.5, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Vocoder – chór akordowy (A-moll, stała nuta)", { -55, 150, 0, 0.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 1, 1, 1, 45, 3, 0, 0.15f, 0, 1, 25, 0.5f, 0, 0.0f, 0, 0, 0, 0, 0.5f, 1.0f, -0.5, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Vocoder – demon (kwinta, niski, szum)", { -52, 150, 1, 0.0f, 0.5f, 0, 0.0f, 0, 0.0f, 0.3f, 44, 1, 0.9f, 0, 45, 2, -12, 0.45f, -3, 1.2f, 20, 0.6f, 3, 4.0f, 2, -2, 0, 1, 0.5f, 1.0f, -14.5, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Megafon", { -55, 150, 0, 1.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 6, 5.0f, 0, 0, 0, 4, 0.5f, 1.0f, -16.5, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Telefon", { -55, 150, 0, 1.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 1, 1.0f, 0, 0, 0, 5, 0.5f, 1.0f, -4, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Radio AM (krótkofalówka)", { -55, 150, 0, 1.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 5, 3.0f, 0, 0, 0, 6, 0.5f, 1.0f, -16, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Harmonijka / mikrofon bullet (blues)", { -55, 150, 0, 1.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 2, 4.0f, 1, 1, 0, 7, 0.5f, 1.0f, -13, 0, 0.0, 0.0, 0, 750, 0.0 } },
 { "Wokal punk (crunch + 2x12)", { -55, 150, 0, 1.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 2, 4.5f, 1, 1, 2, 2, 0.5f, 1.0f, -12, 0, 0.0, 0.45, 0, 1500, 0.3 } },
 { "Głowa hi-gain + 4x12 (wokal ekstremalny)", { -52, 120, 0, 1.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 3, 7.5f, 3, -3, -2, 1, 0.5f, 1.0f, -14.5, 0, 0.0, 0.45, 0, 1500, 0.3 } },
 { "Głowa tranzystorowa (styl Eltron) + 1x12", { -55, 150, 0, 1.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 5, 5.5f, 5, 0, 1, 3, 0.5f, 1.0f, -17, 0, 0.0, 0.45, 0, 1500, 0.3 } },
 { "Sucho (wyłączony)", { -55, 150, 0, 1.0f, 0.0f, 0, 0.0f, 0, 0.0f, 0.3f, 40, 0, 0, 0, 45, 0, 0, 0.3f, 0, 1, 30, 0.3f, 0, 0.0f, 0, 0, 0, 0, 0.5f, 0.0f, 0, 0, 0.0, 0.0, 0, 750, 0.0 } },
};
static const int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));

//------------------------------------------------------------------------------------------------  silnik
class VoxDSP
{
public:
    static constexpr int kBands = 20, kChunk = 256;

    void prepare (double sr)
    {
        fs = sr; dl.assign ((size_t) pow2 ((int) (fs * 0.4)), 0.0f); dlMask = (int) dl.size() - 1; dryDl.assign (dl.size(), 0.0f);
        pk.assign ((size_t) pow2 ((int) (fs * 0.08)) , 0.0f); pkMask = (int) pk.size() - 1; chBuf.assign ((size_t) pow2 ((int) (fs * 0.06)), 0.0f); chMask = (int) chBuf.size() - 1; chW = 0; reset(); dirty = true;
    }
    void reset()
    {
        std::fill (dl.begin(), dl.end(), 0.0f); std::fill (dryDl.begin(), dryDl.end(), 0.0f); std::fill (pk.begin(), pk.end(), 0.0f); w = 0; pkW = 0;
        for (auto& v : ph) { v = 0.0f; }
        ph[1] = 0.5f; ph[3] = 0.5f; ph[5] = 0.5f; envG = 0.0f; gGain = 0.0f; f0 = 110.0f; f0t = 110.0f; voiced = 0.0f; decimAcc = 0.0f; decimN = 0; sinceTrack = 0;
        for (auto& b : mA) { b.reset(); }
        for (auto& b : mB) { b.reset(); }
        for (auto& b : cA) { b.reset(); }
        for (auto& b : cB) { b.reset(); }
        for (auto& e : env) { e = 0.0f; }
        for (int c = 0; c < 2; ++c) { for (auto& b : head[c]) b.reset(); for (auto& b : cab[c]) b.reset(); hpIn[c] = 0; dcX[c] = dcY[c] = 0; for (auto& v : os[c]) v = 0; }
        sibHp.reset(); sibHp2.reset(); raspBp.reset(); raspBp2.reset(); for (int c = 0; c < 2; ++c) { dsHp[c].reset(); dsHp2[c].reset(); dsLp[c].reset(); dsLp2[c].reset(); dsEnv[c] = 0; dsEnvF[c] = 0; } std::fill (chBuf.begin(), chBuf.end(), 0.0f); cEnv = 0; gateOpen = false; holdC = 0; rPh = 0; rWander = 0; oscPh[0] = oscPh[1] = oscPh[2] = 0; rnd = 22222u; envHF = 0;
    }
    void setParams (const float* p) { if (std::memcmp (cur, p, sizeof (float) * pCount) != 0) { std::memcpy (cur, p, sizeof (float) * pCount); dirty = true; } }
    float detectedPitch() const { return voiced > 0.5f ? f0t : 0.0f; }
    void process (float* l, float* r, int n) { for (int pos = 0; pos < n; pos += kChunk) chunk (l + pos, r + pos, std::min (kChunk, n - pos)); }

private:
    static float softLimit (float x) { const float a = std::abs (x); return a <= 0.8f ? x : (x > 0 ? 1.0f : -1.0f) * (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f)); }
    static int pow2 (int v) { int p = 1; while (p < v) p <<= 1; return p; }
    float noise() { rnd = rnd * 1664525u + 1013904223u; return (float) (int32_t) rnd * (1.0f / 2147483648.0f); }
    static float cubic (const float* b, int mask, int i0, float f)
    {
        const float y0 = b[(i0 - 1) & mask], y1 = b[i0 & mask], y2 = b[(i0 + 1) & mask], y3 = b[(i0 + 2) & mask];
        const float c0 = y1, c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + c0;
    }
    void update()
    {
        dirty = false;
        grain = clampf (cur[pGrain], 20.0f, 90.0f) * 0.001f * (float) fs; gateThr = std::pow (10.0f, cur[pGateThr] / 20.0f); gateRelC = std::exp (-1.0f / (clampf (cur[pGateRel], 10.0f, 800.0f) * 0.001f * (float) fs));
        // vocoder: pasma logarytmiczne 90 Hz .. 7,5 kHz; filtry nosnej przesuniete o formant
        const float shift = std::pow (2.0f, cur[pVocFormant] / 12.0f), q = 5.5f * clampf (cur[pVocBw], 0.4f, 2.5f);
        for (int b = 0; b < kBands; ++b)
        {
            const float fc = 90.0f * std::pow (7500.0f / 90.0f, (float) b / (kBands - 1)), fcs = clampf (fc * shift, 60.0f, 14000.0f);
            mA[b].bp (fs, fc, q); mB[b].bp (fs, fc, q); cA[b].bp (fs, fcs, q); cB[b].bp (fs, fcs, q);
        }
        envA = 1.0f - std::exp (-1.0f / (0.004f * (float) fs)); envR = 1.0f - std::exp (-1.0f / (clampf (cur[pVocRel], 3.0f, 200.0f) * 0.001f * (float) fs));
        sibHp.hp (fs, 5500.0f); sibHp2.hp (fs, 5500.0f);
        // glowa (ton) i paczka
        for (int c = 0; c < 2; ++c)
        {
            head[c][0].hp (fs, 90.0f); head[c][1].lowShelf (fs, 140.0f, cur[pLow]); head[c][2].peak (fs, clampf (cur[pMidF], 250.0f, 4000.0f), cur[pMid], 0.8f); head[c][3].highShelf (fs, 3500.0f, cur[pHigh]);
            int n; designCab (cab[c], n, fs, (int) (cur[pCab] + 0.5f), cur[pCabMic]); nCab = n;
        }
        cAtk = 1.0f - std::exp (-1.0f / (0.003f * (float) fs)); cRel = 1.0f - std::exp (-1.0f / (0.09f * (float) fs)); holdN = (int) (0.02f * (float) fs);
        raspBp.bp (fs, 2200.0f, 0.7f); raspBp2.bp (fs, 900.0f, 0.8f); for (int c = 0; c < 2; ++c) { dsHp[c].hp (fs, 5200.0f); dsHp2[c].hp (fs, 5200.0f); dsLp[c].lp (fs, 5200.0f); dsLp2[c].lp (fs, 5200.0f); }
        pre.lp (fs, 7500.0f); dcA = 1.0f - 2.0f * kPi * 20.0f / (float) fs;
    }
    // przesuw wysokosci: dwie glowice odczytu z oknem Hanna
    float shiftVoice (int v, float x, float st)
    {
        (void) x; const float ratio = std::pow (2.0f, st / 12.0f), inc = (1.0f - ratio) / grain; float out = 0.0f;
        for (int h = 0; h < 2; ++h)
        {
            float& p = ph[v * 2 + h]; const float d = p * grain + 2.0f; float rp = (float) w - d; const int i0 = (int) std::floor (rp); const float fr = rp - (float) i0;
            const float s = std::sin (kPi * p); out += cubic (dl.data(), dlMask, i0, fr) * s * s;
            p += inc; if (p >= 1.0f) p -= 1.0f; if (p < 0.0f) p += 1.0f;
        }
        return out;
    }
    void trackPitch ()
    {
        // autokorelacja na sygnale zdecymowanym 4x (okno 640 prob. = 53 ms przy 48 kHz), lagi odpowiadajace 65..650 Hz
        const int N = 512, step = 4; const double fd = fs / step; const int lmin = std::max (4, (int) (fd / 650.0)), lmax = std::min (N / 2 - 1, (int) (fd / 65.0));
        const int total = N + lmax; static thread_local float x[1024]; for (int i = 0; i < total; ++i) x[i] = pk[(size_t) ((pkW - total + i) & pkMask)];
        double en = 0; for (int i = lmax; i < total; ++i) en += (double) x[i] * x[i];
        if (en / N < 1.0e-6) { voiced += (0.0f - voiced) * 0.3f; return; }
        float best = 0.0f; int bl = 0; static thread_local float rr[512]; std::fill (rr, rr + 512, 0.0f);
        for (int l = lmin; l <= lmax; ++l)
        {
            double c = 0, e1 = 0; for (int i = lmax; i < total; ++i) { c += (double) x[i] * x[i - l]; e1 += (double) x[i - l] * x[i - l]; }
            rr[l] = (float) (c / std::sqrt (std::max (1.0e-12, en * e1))); if (rr[l] > best) { best = rr[l]; bl = l; }
        }
        if (best < 0.55f) { voiced += (0.0f - voiced) * 0.3f; return; }
        for (int l = lmin + 1; l < lmax; ++l) if (rr[l] > 0.9f * best && rr[l] >= rr[l - 1] && rr[l] >= rr[l + 1]) { bl = l; break; }          // najkrotszy mocny szczyt (unikamy bledow o oktawe)
        float lag = (float) bl; if (bl > lmin && bl < lmax) { const float a = rr[bl - 1], b = rr[bl], c = rr[bl + 1], den = a - 2 * b + c; if (std::abs (den) > 1.0e-9f) lag += 0.5f * (a - c) / den; }
        const float f = (float) fd / lag; f0t = f0t * 0.5f + f * 0.5f; voiced += (1.0f - voiced) * 0.5f;
    }
    float deEss (int c, float x, float amt)           // dynamiczne tlumienie pasma powyzej 5,2 kHz (syk, ostry przester), gdy jego udzial w sygnale jest za duzy; dziala niezaleznie od poziomu
    {
        const float hf = dsHp2[c].process (dsHp[c].process (x)), lf = dsLp2[c].process (dsLp[c].process (x));       // dzielnik Linkwitza-Rileya 4. rzedu: LP + HP = plaska suma
        const float ah = std::abs (hf), af = std::abs (x); dsEnv[c] += (ah - dsEnv[c]) * (ah > dsEnv[c] ? 0.05f : 0.002f); dsEnvF[c] += (af - dsEnvF[c]) * (af > dsEnvF[c] ? 0.05f : 0.002f);
        const float ratio = dsEnv[c] / (dsEnvF[c] + 1.0e-5f), red = dsEnvF[c] > 0.004f ? amt * clampf ((ratio - 0.10f) / 0.35f, 0.0f, 1.0f) : 0.0f;
        return lf + hf * (1.0f - 0.85f * red);
    }
    float headStage (int c, float x)
    {
        const int type = (int) (cur[pHead] + 0.5f); if (type <= 0) return x;
        const float d = clampf (cur[pDrive], 0.0f, 10.0f); const float y = head[c][0].process (x);
        const float up[2] = { 0.5f * (os[c][0] + y), y }; os[c][0] = y; float v1[2];
        for (int k = 0; k < 2; ++k)
        {
            float v = up[k], g;
            switch (type)
            {
                case 1: g = 1.0f + d * 0.4f; v = std::tanh (v * g * 1.2f) / std::sqrt (g); break;                                   // czysty
                case 2: g = 1.0f + d * 3.0f; v = (std::tanh (v * g + 0.12f) - 0.12f) * 0.8f; break;                                // crunch (asymetria)
                case 3: g = 1.0f + d * 9.0f; v = std::tanh (v * g * 0.5f); v = std::tanh (v * (3.0f + d * 1.2f) + 0.05f) * 0.75f; break; // hi-gain: dwa stopnie
                case 4: g = 1.0f + d * 12.0f; v *= g; v = (v > 0.0f ? std::min (v, 0.55f) : std::max (v, -0.9f)) * 1.2f; break;     // fuzz asymetryczny
                case 5: g = 1.0f + d * 6.0f; v *= g; v = v / (1.0f + std::abs (v)) * 1.3f; break;                                  // tranzystor: miekko-twarde obciecie
                default: g = 1.0f + d * 8.0f; v = clampf (v * g, -0.6f, 0.6f) * 1.4f; break;                                       // megafon: twarde obciecie
            }
            v1[k] = v;
        }
        float out = 0.25f * osPrev[c] + 0.5f * v1[0] + 0.25f * v1[1]; osPrev[c] = v1[1];                                           // decymacja 2x
        out = head[c][1].process (out); out = head[c][2].process (out); out = head[c][3].process (out);
        const float y2 = out - dcX[c] + 0.995f * dcY[c]; dcX[c] = out; dcY[c] = y2; return y2 * 0.7f;
    }

    void chunk (float* L, float* R, int n)
    {
        if (dirty) update();
        compAmt = clampf (cur[pComp], 0.0f, 1.0f); compThr = -12.0f - 22.0f * compAmt; compRatio = 2.0f + 6.0f * compAmt; compMakeup = -compThr * (1.0f - 1.0f / compRatio) * 0.3f;
        const float rough = clampf (cur[pRough], 0.0f, 1.0f), chor = clampf (cur[pChorus], 0.0f, 1.0f), dees = clampf (cur[pDeEss], 0.0f, 1.0f);
        const bool harmOn = cur[pHarmOn] > 0.5f, vocOn = cur[pVocOn] > 0.5f; const float mix = clampf (cur[pMix], 0.0f, 1.0f), lvl = std::pow (10.0f, cur[pLevel] / 20.0f);
        const int dd = (int) (grain * 0.5f); const int cabType = (int) (cur[pCab] + 0.5f);
        const float sp = clampf (cur[pSpread], 0.0f, 1.0f);
        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R[i], mono = 0.5f * (inL + inR);
            // --- bramka
            const float a = std::abs (mono); envG = a > envG ? a : envG * 0.9995f;
            if (envG > gateThr) { gateOpen = true; holdC = holdN; } else if (holdC > 0) --holdC; else if (envG < gateThr * 0.6f) gateOpen = false;      // histereza + podtrzymanie: bez trzepotania na growlach
            if (gateOpen) gGain += 0.01f * (1.0f - gGain); else gGain *= gateRelC;
            float xg = cur[pGateThr] > -69.0f ? mono * gGain : mono;
            if (compAmt > 0.001f)                                                                                             // kompresor wokalu (miekkie kolano) przed harmonizerem i przesterem
            {
                const float ac = std::abs (xg); cEnv += (ac - cEnv) * (ac > cEnv ? cAtk : cRel); const float lv = 20.0f * std::log10 (std::max (cEnv, 1.0e-6f)), over = lv - compThr;
                const float gr = over <= -3.0f ? 0.0f : over >= 3.0f ? over * (1.0f - 1.0f / compRatio) : (over + 3.0f) * (over + 3.0f) / 12.0f * (1.0f - 1.0f / compRatio);
                xg *= std::pow (10.0f, (compMakeup - gr) / 20.0f);
            }
            // --- zapis do bufora (nadprobkowany dla sledzenia wysokosci)
            dl[(size_t) (w & dlMask)] = xg; decimAcc += xg; if (++decimN >= 4) { pk[(size_t) (pkW & pkMask)] = decimAcc * 0.25f; ++pkW; decimAcc = 0; decimN = 0; }
            float yl = 0.0f, yr = 0.0f;
            if (harmOn)
            {
                const float dryD = dl[(size_t) ((w - dd) & dlMask)];
                const float s0 = cur[pSub] > 0.001f ? shiftVoice (0, xg, -12.0f) * cur[pSub] : 0.0f;
                const float s1 = cur[pH1Lvl] > 0.001f ? shiftVoice (1, xg, cur[pH1St]) * cur[pH1Lvl] : 0.0f;
                const float s2 = cur[pH2Lvl] > 0.001f ? shiftVoice (2, xg, cur[pH2St]) * cur[pH2Lvl] : 0.0f;
                const float c0 = dryD * cur[pDry] + s0;
                yl = c0 + s1 + s2 * (1.0f - sp); yr = c0 + s1 * (1.0f - sp) + s2;                                           // glos 1 w lewo, glos 2 w prawo (rozpietosc sp)
            }
            else { yl = yr = xg; }
            ++w;
            // --- vocoder
            if (vocOn) { const float v = vocoderStep (xg) * cur[pVocMix]; yl += v; yr += v; }
            if (++sinceTrack >= 128) { sinceTrack = 0; if (vocOn) trackPitch(); }
            // --- szorstkosc (growl/rasp): modulacja amplitudy ~50 Hz (jak drgania falszywych fald glosowych) + chrypa szumowa w rytmie glosu
            if (rough > 0.001f)
            {
                rWander += (noise() - rWander) * 0.0004f; rPh += (46.0f + 22.0f * rWander) / (float) fs; if (rPh >= 1.0f) rPh -= 1.0f;
                const float m = 0.5f - 0.5f * std::cos (6.2831853f * rPh), gAm = 1.0f - rough * 0.8f * (1.0f - std::pow (m, 0.7f));
                const float rasp = (raspBp.process (noise()) + 0.6f * raspBp2.process (noise())) * std::min (1.0f, envG * 8.0f) * rough * 0.9f;
                yl = yl * gAm + rasp; yr = yr * gAm + rasp;
            }
            // --- podwojenie / chorus: dwie modulowane linie opoznienia (13 i 21 ms), po jednej na kanal
            if (chor > 0.001f)
            {
                chBuf[(size_t) (chW & chMask)] = 0.5f * (yl + yr);
                lfo1 += 0.32f / (float) fs; if (lfo1 >= 1.0f) lfo1 -= 1.0f; lfo2 += 0.43f / (float) fs; if (lfo2 >= 1.0f) lfo2 -= 1.0f;
                const float d1 = (0.0135f + 0.0028f * std::sin (6.2831853f * lfo1)) * (float) fs, d2 = (0.0210f + 0.0035f * std::sin (6.2831853f * lfo2 + 1.7f)) * (float) fs;
                auto tap = [&] (float d) { const float rp = (float) chW - d; const int i0 = (int) std::floor (rp); const float fr = rp - (float) i0; return chBuf[(size_t) (i0 & chMask)] * (1.0f - fr) + chBuf[(size_t) ((i0 + 1) & chMask)] * fr; };
                const float v1 = tap (d1), v2 = tap (d2); yl += chor * (0.75f * v1 + 0.30f * v2); yr += chor * (0.75f * v2 + 0.30f * v1); ++chW;
            }
            // --- glowa + paczka
            float ol = headStage (0, yl), orr = headStage (1, yr);
            if (dees > 0.001f) { ol = deEss (0, ol, dees); orr = deEss (1, orr, dees); }
            if (cabType > 0) { for (int k = 0; k < nCab; ++k) { ol = cab[0][k].process (ol); orr = cab[1][k].process (orr); } }
            L[i] = softLimit ((inL * (1.0f - mix) + ol * mix) * lvl); R[i] = softLimit ((inR * (1.0f - mix) + orr * mix) * lvl);
        }
    }

    float vocoderStep (float x)
    {
        // sledzenie wysokosci -> czestotliwosc nosnej; w trybie stalym: nuta MIDI
        float tf = cur[pVocMode] > 0.5f ? refHz (cur[pRef]) * std::pow (2.0f, (cur[pVocNote] - 69.0f) / 12.0f) : f0t * std::pow (2.0f, cur[pVocTrans] / 12.0f);
        tf = clampf (tf, 30.0f, 1500.0f); f0 += (tf - f0) * 0.002f;
        const float vtarget = cur[pVocMode] > 0.5f ? 1.0f : (voiced > 0.5f ? 1.0f : 0.0f); vg += (vtarget - vg) * 0.01f;
        static const float chordSt[5][3] = { { 0, 0, 0 }, { 0, 12, 0 }, { 0, 7, 12 }, { 0, 3, 7 }, { 0, 4, 7 } }; const int chord = (int) clampf (cur[pVocChord] + 0.5f, 0.0f, 4.0f);
        float saw = 0.0f; const int nv = chord == 0 ? 1 : 3;
        for (int k = 0; k < nv; ++k) { const float f = f0 * std::pow (2.0f, chordSt[chord][k] / 12.0f), dt = f / (float) fs; oscPh[k] += dt; if (oscPh[k] >= 1.0f) oscPh[k] -= 1.0f;
            float s = 2.0f * oscPh[k] - 1.0f; const float t = oscPh[k]; if (t < dt) { const float u = t / dt; s -= (u + u - u * u - 1.0f); } else if (t > 1.0f - dt) { const float u = (t - 1.0f) / dt; s -= (u * u + u + u + 1.0f); }
            saw += s; }
        saw *= 0.5f / (float) nv * (nv > 1 ? 1.6f : 1.0f);
        const float nz = noise() * 0.7f; const float nmix = clampf (cur[pVocNoise], 0.0f, 1.0f);
        const float carrier = (saw * vg + nz * (1.0f - vg)) * (1.0f - nmix) + nz * nmix;
        float out = 0.0f;
        for (int b = 0; b < kBands; ++b)
        {
            float m = mB[b].process (mA[b].process (x)); const float am = std::abs (m); env[b] += (am - env[b]) * (am > env[b] ? envA : envR);
            out += cB[b].process (cA[b].process (carrier)) * env[b];
        }
        // sybilanty: energia powyzej 5,5 kHz w modulatorze -> szum
        const float hf = sibHp2.process (sibHp.process (x)); const float ah = std::abs (hf); envHF += (ah - envHF) * (ah > envHF ? envA : envR);
        out += noise() * envHF * 2.5f * clampf (cur[pVocSib], 0.0f, 1.0f);
        return out * 14.0f;
    }

    double fs = 48000.0; float cur[pCount] {}; bool dirty = true;
    std::vector<float> dl, dryDl, pk; int dlMask = 0, pkMask = 0, w = 0, pkW = 0; float ph[6] { 0, 0.5f, 0, 0.5f, 0, 0.5f }, grain = 2000.0f;
    float envG = 0, gGain = 0, gateThr = 0.002f, gateRelC = 0.999f;
    BQ mA[kBands], mB[kBands], cA[kBands], cB[kBands]; float env[kBands] {}, envA = 0.01f, envR = 0.001f, envHF = 0; BQ sibHp, sibHp2;
    float f0 = 110.0f, f0t = 110.0f, voiced = 0.0f, vg = 0.0f, oscPh[3] {}, decimAcc = 0; int decimN = 0, sinceTrack = 0; uint32_t rnd = 22222u;
    float compAmt = 0, compThr = -20, compRatio = 3, compMakeup = 0, cEnv = 0, cAtk = 0.01f, cRel = 0.001f; bool gateOpen = false; int holdC = 0, holdN = 960;
    float rPh = 0, rWander = 0, lfo1 = 0, lfo2 = 0.37f; BQ raspBp, raspBp2, dsHp[2], dsHp2[2], dsLp[2], dsLp2[2]; float dsEnv[2] {}, dsEnvF[2] {}; std::vector<float> chBuf; int chMask = 0, chW = 0;
    BQ head[2][4], cab[2][12], pre; int nCab = 0; float hpIn[2] {}, dcX[2] {}, dcY[2] {}, dcA = 0.99f, os[2][3] {}, osv[2][2] {}, osPrev[2] {};
};
} // namespace nv
