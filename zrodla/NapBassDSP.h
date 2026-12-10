// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR Bass - zamienia zwykla gitare w gitare basowa: przesuw w dol wg strojenia gitary i basu, oktawer analogowy (bez opoznienia),
// sub z detekcji wysokosci, kompresor, glowa basowa (DI / lampa / tranzystor / fuzz / metal z dzieleniem pasma "blend"), korektor 4-pasmowy i paczki basowe.
// Przeznaczony do gry pojedynczymi dzwiekami (detekcja wysokosci nie dziala na akordach). Silnik bez zaleznosci od JUCE.
// Autor pomyslu: Ron Cyanide / Fekalia Diabla. 
#pragma once
#include "NapVoxDSP.h"

namespace nb
{
using nv::BQ; using nv::clampf; using nv::kPi;
enum { pGuitar, pBass, pTrim, pDry, pAnalog, pShift, pSub, pComp, pHead, pDrive, pBlend, pLowEq, pLoMid, pHiMid, pTreble, pCab, pCabMic, pMix, pLevel, pRefG, pRefB, pCount };

static const int kGuitarLow[7] = { 40, 39, 38, 37, 36, 35, 33 };       // E2, D#2, D2 (drop D), C#2, C2, B1, A1  (najnizsza struna gitary)
static const int kBassLow[7]   = { 28, 27, 26, 25, 24, 23, 21 };       // E1, D#1, D1 (drop D), C#1, C1, B0 (bas 5-strunowy), A0
static inline float shiftSemis (const float* p) { return (float) kBassLow[(int) clampf (std::floor (p[pBass] + 0.5f), 0.0f, 6.0f)] - (float) kGuitarLow[(int) clampf (std::floor (p[pGuitar] + 0.5f), 0.0f, 6.0f)] + std::floor (p[pTrim] + 0.5f) + 12.0f * std::log2 (nv::refHz (p[pRefB]) / nv::refHz (p[pRefG])); }

struct BCab { const char* name; float hp, lp; float pf[3], pg[3], pq[3]; };
static const int kNumCabs = 8;
static const BCab kCabs[kNumCabs] = {
    { "DI (bezpośrednio, bez paczki)",          30,  12000, { 0, 0, 0 },           { 0, 0, 0 },         { 1, 1, 1 } },
    { "Paczka 8x10 (klasyczna, głęboka)",       40,  5500,  { 90, 400, 2200 },     { 3.0f, -3.5f, 2.0f }, { 1.0f, 1.2f, 1.0f } },
    { "Paczka 4x10 (szybka, wyraźna)",          50,  6000,  { 100, 800, 3000 },    { 2.0f, 2.0f, 3.0f },  { 1.0f, 1.0f, 1.2f } },
    { "Paczka 1x15 (vintage, ciepła)",          40,  3800,  { 80, 700, 1800 },     { 4.0f, -2.0f, 1.0f }, { 1.0f, 1.0f, 1.0f } },
    { "Paczka 2x15 (gruba)",                    35,  4200,  { 60, 450, 1500 },     { 4.0f, 1.0f, 1.0f },  { 1.0f, 1.0f, 1.0f } },
    { "Paczka 4x12 (gitarowo-basowa)",          70,  5500,  { 150, 1800, 4000 },   { 3.0f, 4.0f, 1.0f },  { 1.0f, 1.0f, 1.0f } },
    { "Paczka 1x18 (sub)",                      28,  2200,  { 55, 250, 1200 },     { 6.0f, -3.0f, -2.0f },{ 1.0f, 1.0f, 1.0f } },
    { "Zestaw hi-fi z głośnikiem wysokotonowym",45,  10000, { 100, 3500, 800 },    { 1.5f, 3.0f, -1.0f }, { 1.0f, 1.0f, 1.0f } } };
static inline void designBassCab (BQ* f, int& n, double fs, int cab, float mic)
{
    n = 0; const auto& c = kCabs[std::max (0, std::min (kNumCabs - 1, cab))];
    f[n++].hp (fs, c.hp); f[n++].hp (fs, c.hp, 0.9f);
    for (int i = 0; i < 3; ++i) if (std::abs (c.pg[i]) > 0.01f) f[n++].peak (fs, c.pf[i], c.pg[i], c.pq[i]);
    const float lpf = c.lp * (0.65f + 0.7f * clampf (mic, 0.0f, 1.0f)); f[n++].lp (fs, lpf); f[n++].lp (fs, lpf, 0.6f);
}

struct Preset { const char* name; float v[pCount]; };
//                         gtr bas trim dry  anlg  shft  sub   comp head drv  blnd  low lomid himid treb cab mic  mix  lvl
static const Preset kPresets[] = {
 { "Bas z gitary – standard (E2 → E1, −12)",            { 0, 0, 0, 0.0f, 0.35f, 1.0f, 0.25f, 0.45f, 1, 3.0f, 0.25f,  2, 0, 0, 1,  1, 0.5f, 1.0f, -8.5 } },
 { "Bas z gitary – drop D (D2 → D1)",                   { 2, 2, 0, 0.0f, 0.35f, 1.0f, 0.25f, 0.45f, 1, 3.0f, 0.25f,  2, 0, 0, 1,  1, 0.5f, 1.0f, -8.5 } },
 { "Bas 5-strunowy (gitara B1 → bas B0)",               { 5, 5, 0, 0.0f, 0.30f, 1.0f, 0.35f, 0.45f, 1, 3.0f, 0.20f,  3, 0, -1, 0,  2, 0.5f, 1.0f, -5.5 } },
 { "Bas palcowy – ciepła lampa (8x10)",                 { 0, 0, 0, 0.0f, 0.25f, 1.0f, 0.30f, 0.50f, 2, 3.5f, 0.25f,  3, 1, -2, -2, 1, 0.45f, 1.0f, -10 } },
 { "Bas vintage – 1x15 (miękki, flat-wound)",           { 0, 0, 0, 0.0f, 0.20f, 1.0f, 0.20f, 0.60f, 1, 2.0f, 0.10f,  3, 2, -3, -4, 3, 0.35f, 1.0f, -5.5 } },
 { "Bas rockowy – tranzystor + 4x10 (grit)",            { 0, 0, 0, 0.0f, 0.30f, 1.0f, 0.20f, 0.50f, 3, 5.0f, 0.45f,  2, 0, 3, 2,  2, 0.55f, 1.0f, -12 } },
 { "Bas metalowy – clank, 4x10 + blend",                { 1, 1, 0, 0.0f, 0.25f, 1.0f, 0.20f, 0.55f, 5, 6.5f, 0.55f,  3, -3, 4, 3,  2, 0.6f, 1.0f, -13.5 } },
 { "Bas death – drop B, sub + dist (4x12)",             { 5, 5, 0, 0.0f, 0.30f, 1.0f, 0.45f, 0.55f, 5, 8.0f, 0.60f,  4, -3, 3, 1,  5, 0.55f, 1.0f, -11 } },
 { "Bas fuzz (rock'n'roll)",                            { 0, 0, 0, 0.0f, 0.30f, 1.0f, 0.20f, 0.40f, 4, 7.0f, 0.60f,  2, 1, 2, 0,  4, 0.5f, 1.0f, -19 } },
 { "Bas slap (scoop + kompresja)",                      { 0, 0, 0, 0.0f, 0.15f, 1.0f, 0.15f, 0.65f, 2, 2.5f, 0.20f,  5, -5, 3, 6,  2, 0.6f, 1.0f, -5 } },
 { "Bas punk – palec/kostka, overdrive",                { 0, 0, 0, 0.0f, 0.20f, 1.0f, 0.15f, 0.55f, 3, 4.5f, 0.50f,  1, 0, 4, 3,  2, 0.6f, 1.0f, -11.5 } },
 { "Bas syntezatorowy – sub (sinus) + 2x15",            { 0, 0, 0, 0.0f, 0.10f, 0.4f, 0.85f, 0.45f, 0, 0.0f, 0.00f,  1, 0, -2, -3, 4, 0.4f, 1.0f, -5 } },
 { "Bas DI czysty (studio, kompresja)",                 { 0, 0, 0, 0.0f, 0.20f, 1.0f, 0.20f, 0.60f, 0, 0.0f, 0.00f,  0, 0, 0, 0,  0, 0.5f, 1.0f, 0 } },
 { "Sucho (wyłączony)",                                 { 0, 0, 0, 1.0f, 0.00f, 0.0f, 0.00f, 0.00f, 0, 0.0f, 0.00f,  0, 0, 0, 0,  0, 0.5f, 0.0f, 0 } },
};
static const int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));

class BassDSP
{
public:
    static constexpr int kChunk = 256;
    void prepare (double sr)
    {
        fs = sr; dl.assign ((size_t) pow2 ((int) (fs * 0.3)), 0.0f); dlMask = (int) dl.size() - 1; pk.assign ((size_t) pow2 ((int) (fs * 0.08)), 0.0f); pkMask = (int) pk.size() - 1; reset(); dirty = true;
    }
    void reset()
    {
        std::fill (dl.begin(), dl.end(), 0.0f); std::fill (pk.begin(), pk.end(), 0.0f); w = pkW = 0; ph[0] = 0.0f; ph[1] = 0.5f; f0t = 80.0f; voiced = 0; decAcc = 0; decN = 0; sinceTrack = 0;
        ffLp = 0; ffState = 1; ffPrev = 0; envA = envS = 0; subPh = 0; cEnv = 0; cGain = 1; xo1 = xo2 = xo3 = xo4 = BQ(); for (int c = 0; c < 2; ++c) { for (auto& b : eq[c]) b.reset(); for (auto& b : cab[c]) b.reset(); lowF[c].reset(); lowF2[c].reset(); hiF[c].reset(); hiF2[c].reset(); dcX[c] = dcY[c] = dcOx[c] = dcOy[c] = 0; os[c] = osP[c] = 0; adPrev[c] = 0; }
    }
    void setParams (const float* p) { if (std::memcmp (cur, p, sizeof (float) * pCount) != 0) { std::memcpy (cur, p, sizeof (float) * pCount); dirty = true; } }
    float shiftNow() const { return shiftSemis (cur); }
    float detectedPitch() const { return voiced > 0.5f ? f0t : 0.0f; }
    bool alwaysTrack = true;                                   // false = sledzenie wysokosci tylko gdy gra sub (wtyczka Eltron: prawdziwy bas, oszczednosc procesora)
    void process (float* l, float* r, int n) { for (int pos = 0; pos < n; pos += kChunk) chunk (l + pos, r + pos, std::min (kChunk, n - pos)); }

private:
    static int pow2 (int v) { int p = 1; while (p < v) p <<= 1; return p; }
    static float softLimit (float x) { const float a = std::abs (x); return a <= 0.8f ? x : (x > 0 ? 1.0f : -1.0f) * (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f)); }
    static float cubic (const float* b, int mask, int i0, float f)
    {
        const float y0 = b[(i0 - 1) & mask], y1 = b[i0 & mask], y2 = b[(i0 + 1) & mask], y3 = b[(i0 + 2) & mask];
        return (((0.5f * (y3 - y0) + 1.5f * (y1 - y2)) * f + (y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3)) * f + 0.5f * (y2 - y0)) * f + y1;
    }
    void update()
    {
        dirty = false; grain = 0.070f * (float) fs;
        const float sh = shiftSemis (cur); ratio = std::pow (2.0f, sh / 12.0f);
        for (int c = 0; c < 2; ++c)
        {
            eq[c][0].hp (fs, 28.0f); eq[c][1].lowShelf (fs, 90.0f, cur[pLowEq]); eq[c][2].peak (fs, 280.0f, cur[pLoMid], 0.9f); eq[c][3].peak (fs, 1300.0f, cur[pHiMid], 0.9f); eq[c][4].highShelf (fs, 4000.0f, cur[pTreble]);
            int n; designBassCab (cab[c], n, fs, (int) (cur[pCab] + 0.5f), cur[pCabMic]); nCab = n;
            lowF[c].lp (fs, 220.0f, 0.5f); lowF2[c].lp (fs, 220.0f, 0.5f); hiF[c].hp (fs, 220.0f, 0.5f); hiF2[c].hp (fs, 220.0f, 0.5f);       // zwrotnica Linkwitza-Rileya 220 Hz
        }
        ffLp1.lp (fs, 500.0f, 0.7f); sqLp.lp (fs, 200.0f, 0.6f); sqLp2.lp (fs, 200.0f, 0.6f);
        compA = std::exp (-1.0f / (0.010f * (float) fs)); compR = std::exp (-1.0f / (0.150f * (float) fs));
        envAtk = 1.0f - std::exp (-1.0f / (0.002f * (float) fs)); envRel = 1.0f - std::exp (-1.0f / (0.080f * (float) fs));
    }
    float shiftVoice (float)
    {
        const float inc = (1.0f - ratio) / grain; float out = 0.0f;
        for (int h = 0; h < 2; ++h)
        {
            float& p = ph[h]; const float d = p * grain + 2.0f; const float rp = (float) w - d; const int i0 = (int) std::floor (rp); const float fr = rp - (float) i0;
            const float s = std::sin (kPi * p); out += cubic (dl.data(), dlMask, i0, fr) * s * s; p += inc; if (p >= 1.0f) p -= 1.0f; if (p < 0.0f) p += 1.0f;
        }
        return out;
    }
    void trackPitch()
    {
        const int N = 512, step = 4; const double fd = fs / step; const int lmin = std::max (4, (int) (fd / 900.0)), lmax = std::min (N / 2 - 1, (int) (fd / 70.0)); const int total = N + lmax;
        static thread_local float x[1024]; for (int i = 0; i < total; ++i) x[i] = pk[(size_t) ((pkW - total + i) & pkMask)];
        double en = 0; for (int i = lmax; i < total; ++i) en += (double) x[i] * x[i]; if (en / N < 1.0e-6) { voiced += (0.0f - voiced) * 0.3f; return; }
        float best = 0; int bl = 0; static thread_local float rr[512]; std::fill (rr, rr + 512, 0.0f);
        for (int l = lmin; l <= lmax; ++l) { double c = 0, e1 = 0; for (int i = lmax; i < total; ++i) { c += (double) x[i] * x[i - l]; e1 += (double) x[i - l] * x[i - l]; } rr[l] = (float) (c / std::sqrt (std::max (1.0e-12, en * e1))); if (rr[l] > best) { best = rr[l]; bl = l; } }
        if (best < 0.6f) { voiced += (0.0f - voiced) * 0.3f; return; }
        for (int l = lmin + 1; l < lmax; ++l) if (rr[l] > 0.9f * best && rr[l] >= rr[l - 1] && rr[l] >= rr[l + 1]) { bl = l; break; }
        float lag = (float) bl; if (bl > lmin && bl < lmax) { const float a = rr[bl - 1], b = rr[bl], c = rr[bl + 1], den = a - 2 * b + c; if (std::abs (den) > 1.0e-9f) lag += 0.5f * (a - c) / den; }
        f0t = f0t * 0.5f + ((float) fd / lag) * 0.5f; voiced += (1.0f - voiced) * 0.5f;
    }
    // Twarde obciecie z wygladzaniem antyaliasingowym (ADAA 1. rzedu): srednia z funkcji pierwotnej miedzy probkami - duzo mniej cyfrowych "smieci" w gorze
    static float clipInt (float v, float lo, float hi) { return v > hi ? hi * v - 0.5f * hi * hi : (v < lo ? lo * v - 0.5f * lo * lo : 0.5f * v * v); }
    float hardClipAA (int c, float v, float lo, float hi)
    {
        const float pv = adPrev[c], dv = v - pv; adPrev[c] = v;
        return std::abs (dv) < 1.0e-5f ? clampf (0.5f * (v + pv), lo, hi) : (clipInt (v, lo, hi) - clipInt (pv, lo, hi)) / dv;
    }
    float driveStage (int c, int type, float d, float x)
    {
        if (type <= 0) return std::tanh (x * (1.0f + d * 0.2f)) / (1.0f + d * 0.1f);
        const float up[2] = { 0.5f * (os[c] + x), x }; os[c] = x; float v1[2];
        for (int k = 0; k < 2; ++k)
        {
            float v = up[k], g;
            switch (type)
            {
                case 1: g = 1.0f + d * 2.2f; v = (std::tanh (v * g + 0.10f) - 0.10f) * 0.85f; break;                                   // lampa: miekka asymetria
                case 2: g = 1.0f + d * 4.0f; v *= g; v = v / (1.0f + std::abs (v)) * 1.25f; break;                                   // tranzystor
                case 3: g = 1.0f + d * 6.0f; v *= g; v = std::tanh (v * 1.4f) * 0.9f; break;                                         // tranzystor twardy
                case 4: g = 1.0f + d * 9.0f; v = hardClipAA (c, v * g, -0.85f, 0.5f) * 1.3f; break;       // fuzz
                default: g = 1.0f + d * 6.0f; v = hardClipAA (c, v * g, -0.55f, 0.55f) * 1.5f; break;                                       // metal: twarde obciecie
            }
            v1[k] = v;
        }
        const float out = 0.25f * osP[c] + 0.5f * v1[0] + 0.25f * v1[1]; osP[c] = v1[1]; return out;
    }
    void chunk (float* L, float* R, int n)
    {
        if (dirty) update();
        const float dry = cur[pDry], an = cur[pAnalog], sh = cur[pShift], sb = cur[pSub], comp = cur[pComp], d = cur[pDrive], blend = cur[pBlend]; const int head = (int) (cur[pHead] + 0.5f), cabT = (int) (cur[pCab] + 0.5f);
        const bool needPitch = alwaysTrack || sb > 0.0005f;
        const float mix = clampf (cur[pMix], 0.0f, 1.0f), lvl = std::pow (10.0f, cur[pLevel] / 20.0f); const float thrDb = -8.0f - 22.0f * comp, makeup = std::pow (10.0f, (comp * 12.0f) / 20.0f * 0.7f);
        for (int i = 0; i < n; ++i)
        {
            float inL = L[i], inR = R[i]; if (! (std::abs (inL) <= 8.0f)) inL = 0.0f; if (! (std::abs (inR) <= 8.0f)) inR = 0.0f;       // zabezpieczenie przed smieciami z hosta (NaN itp.)
            const float mono = 0.5f * (inL + inR);
            dl[(size_t) (w & dlMask)] = mono; decAcc += mono; if (++decN >= 4) { pk[(size_t) (pkW & pkMask)] = decAcc * 0.25f; ++pkW; decAcc = 0; decN = 0; }
            if (needPitch && ++sinceTrack >= 128) { sinceTrack = 0; trackPitch(); }                 // sledzenie wysokosci tylko gdy gra sub (oszczednosc procesora przy prawdziwym basie)
            // --- obwiednia wejscia (do oktawera i suba)
            const float am = std::abs (mono); envA += (am - envA) * (am > envA ? envAtk : envRel);
            // --- oktawer analogowy: przerzutnik na przejsciach przez zero sygnalu po dolnoprzepustowym, kwadrat -> filtr -> obwiednia
            const float lpv = ffLp1.process (mono); const float hy = 0.04f * envA + 1.0e-5f;
            if (lpv < -hy) ffPrev = 1.0f; else if (ffPrev > 0.5f && lpv > hy) { ffState = -ffState; ffPrev = 0.0f; }
            const float sq = sqLp2.process (sqLp.process (ffState * std::min (1.0f, envA * 6.0f)));
            // --- sub (sinus z detekcji wysokosci, przesuniety wg strojenia)
            float subv = 0.0f; { const float f = clampf (f0t * ratio, 20.0f, 400.0f); subPh += f / (float) fs; if (subPh >= 1.0f) subPh -= 1.0f; envS += ((voiced > 0.5f ? envA : 0.0f) - envS) * (voiced > 0.5f ? envAtk : envRel); subv = std::sin (2.0f * kPi * subPh) * envS * 1.6f; }
            float sig = mono * dry + sq * an * 1.4f + subv * sb;
            if (sh > 0.001f) sig += shiftVoice (mono) * sh; else { for (int h = 0; h < 2; ++h) { ph[h] += 0; } }
            ++w;
            // --- kompresor (wartosc skuteczna w dB, 4:1, makijaz)
            const float lev = std::abs (sig); cEnv = lev > cEnv ? lev + (cEnv - lev) * compA : lev + (cEnv - lev) * compR; const float cdb = 20.0f * std::log10 (std::max (1.0e-6f, cEnv));
            const float gr = cdb > thrDb ? -(cdb - thrDb) * (1.0f - 1.0f / 4.0f) : 0.0f; const float cg = std::pow (10.0f, gr / 20.0f); sig = comp > 0.001f ? sig * cg * makeup : sig;
            // --- glowa: podzial pasma 220 Hz, gorne pasmo przez przester, blend
            float ol[2];
            for (int c = 0; c < 2; ++c)
            {
                const float lo = lowF2[c].process (lowF[c].process (sig)), hi = hiF2[c].process (hiF[c].process (sig));
                float drv = head > 0 ? driveStage (c, head, d, (lo * 0.6f + hi) * 1.0f) : lo + hi;           // przester na pelnym paśmie, ale blend miesza z czystym dołem
                float y = lo * (1.0f - blend * 0.0f) * (head > 0 ? (1.0f - blend) : 1.0f) + drv * (head > 0 ? blend : 0.0f) + hi * (head > 0 ? (1.0f - blend) : 0.0f);
                if (head <= 0) y = drv;
                for (auto& b : eq[c]) y = b.process (y);
                const float y2 = y - dcX[c] + 0.995f * dcY[c]; dcX[c] = y; dcY[c] = y2; y = y2;
                for (int k = 0; k < nCab; ++k) y = cab[c][k].process (y);
                ol[c] = y;
            }
            (void) cabT;
            float oo[2] = { (inL * (1.0f - mix) + ol[0] * mix) * lvl, (inR * (1.0f - mix) + ol[1] * mix) * lvl };
            for (int c = 0; c < 2; ++c) { const float y = oo[c] - dcOx[c] + 0.9985f * dcOy[c]; dcOx[c] = oo[c]; dcOy[c] = y; oo[c] = y; }       // blokada skladowej stalej na wyjsciu
            L[i] = softLimit (oo[0]); R[i] = softLimit (oo[1]);
        }
    }
    double fs = 48000.0; float cur[pCount] {}; bool dirty = true;
    std::vector<float> dl, pk; int dlMask = 0, pkMask = 0, w = 0, pkW = 0; float ph[2] { 0, 0.5f }, grain = 3000, ratio = 0.5f;
    float f0t = 80, voiced = 0, decAcc = 0; int decN = 0, sinceTrack = 0;
    BQ ffLp1, sqLp, sqLp2, xo1, xo2, xo3, xo4; float ffLp = 0, ffState = 1, ffPrev = 0, envA = 0, envS = 0, subPh = 0, envAtk = 0.01f, envRel = 0.001f;
    float cEnv = 0, cGain = 1, compA = 0.99f, compR = 0.999f;
    BQ eq[2][5], cab[2][12], lowF[2], lowF2[2], hiF[2], hiF2[2]; int nCab = 0; float dcX[2] {}, dcY[2] {}, dcOx[2] {}, dcOy[2] {}, os[2] {}, osP[2] {}, adPrev[2] {};
};
} // namespace nb
