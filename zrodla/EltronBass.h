// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR - Eltron 100: tryb BAS (prawdziwa gitara basowa wpieta w wejscie).
// Silnik = modul basowy (NapBassDSP.h), ale BEZ oktawera, suba i przesuwania wysokosci:
// kompresor -> glowa basowa (przester + blend z czystym dolem) -> korektor 4-pasmowy -> paczka basowa.
// (c) Ron Cyanide / FEKALIA DIABLA. Licencja: GNU GPL v3 + warunki dodatkowe (LICENSE, LICENCJA_WARUNKI_DODATKOWE.txt).
#pragma once
#include "NapBassDSP.h"
#include <cmath>
#include <vector>
#include <algorithm>

namespace eltbass
{
static const char* const kHeadNames[6] = { "Głowa basowa: DI (czysty)", "Głowa basowa: Lampa (ciepła)", "Głowa basowa: Tranzystor", "Głowa basowa: Tranzystor – twardy", "Głowa basowa: Fuzz", "Głowa basowa: Metal (twarde cięcie)" };
static const int kCabSpeakers[nb::kNumCabs] = { 0, 8, 4, 1, 2, 4, 1, 2 };

struct Params { int head = 1, cab = 1; float drive = 3, blend = 2.5f, comp = 4.5f, low = 2, loMid = 0, hiMid = 0, treble = 1, mic = 5, levelDb = 0, gate = 2; };

struct Preset { const char* name; int head; float drive, blend, comp, low, loMid, hiMid, treble; int cab; float mic, levelDb, gate; };
//                                                         glowa drv  blend comp  low lomid himid treb paczka mikr poziom bramka
static const Preset kPresets[] = {
    { "BAS: Death metal – kostka, clank (4x10)",             5, 6.5f, 5.5f, 5.5f,  3, -3,  4,  3,  2, 6.0f,  -8.5f, 2.5f },
    { "BAS: Death – nisko i brudno (4x12)",                  5, 8.0f, 6.0f, 5.5f,  4, -3,  3,  1,  5, 5.5f,  -8.5f, 3.0f },
    { "BAS: Szwedzki fuzz (2x15)",                           4, 7.0f, 6.0f, 4.0f,  2,  1,  2,  0,  4, 5.0f,  -6.5f, 3.0f },
    { "BAS: Thrash – palce, twardy tranzystor (8x10)",       3, 5.5f, 4.5f, 5.5f,  2, -1,  4,  2,  1, 6.0f,  -6.0f, 2.5f },
    { "BAS: Rock – tranzystor, grit (4x10)",                 2, 5.0f, 4.5f, 5.0f,  2,  0,  3,  2,  2, 5.5f,  -6.5f, 2.0f },
    { "BAS: Punk – kostka, overdrive (4x10)",                3, 4.5f, 5.0f, 5.5f,  1,  0,  4,  3,  2, 6.0f,  -8.0f, 2.0f },
    { "BAS: Ciepła lampa (8x10)",                            1, 3.5f, 2.5f, 5.0f,  3,  1, -2, -2,  1, 4.5f,  3.0f, 1.5f },
    { "BAS: Vintage – miękki (1x15)",                        1, 2.0f, 1.0f, 6.0f,  3,  2, -3, -4,  3, 3.5f,  7.5f, 1.5f },
    { "BAS: Czysty DI + kompresor (do nagrań)",              0, 0.0f, 0.0f, 6.0f,  0,  0,  0,  0,  0, 5.0f,  5.5f, 1.0f } };
static const int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));

// Charakterystyka paczki basowej (dB) - do wykresu w oknie
static inline std::vector<float> cabCurveDb (int cab, float mic01, const std::vector<double>& freqs, double fs)
{
    nv::BQ f[12]; int n = 0; nb::designBassCab (f, n, fs, cab, mic01); std::vector<float> out;
    for (double fr : freqs)
    {
        const double w = 2.0 * 3.14159265358979 * fr / fs, c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w); double m = 1.0;
        for (int k = 0; k < n; ++k)
        {
            const double nr = f[k].b0 + f[k].b1 * c1 + f[k].b2 * c2, ni = -(f[k].b1 * s1 + f[k].b2 * s2), dr = 1.0 + f[k].a1 * c1 + f[k].a2 * c2, di = -(f[k].a1 * s1 + f[k].a2 * s2);
            m *= std::sqrt ((nr * nr + ni * ni) / std::max (1.0e-20, dr * dr + di * di));
        }
        out.push_back ((float) (20.0 * std::log10 (std::max (1.0e-6, m))));
    }
    return out;
}

// Tor basowy: bramka szumow -> modul basowy (bez oktawera) -> opoznienie rowne opoznieniu toru gitarowego (host widzi stale opoznienie)
class Chain
{
public:
    Params p;
    void prepare (double sr, int delaySamples)
    {
        fs = sr; dsp.alwaysTrack = false; dsp.prepare (sr); delay = std::max (0, delaySamples); dl[0].assign ((size_t) delay + 1, 0.0f); dl[1].assign ((size_t) delay + 1, 0.0f); dw = 0;
        env = 0; gain = 1; hold = 0; open = true; hpZ = 0; hpX = 0;
        atk = 1.0f - std::exp (-1.0f / (0.001f * (float) fs)); rel = 1.0f - std::exp (-1.0f / (0.090f * (float) fs)); envRel = std::exp (-1.0f / (0.020f * (float) fs));
    }
    void reset() { prepare (fs, delay); }
    void process (float* l, float* r, int n)                   // l i r: oba kanaly (wejscie mono powielone)
    {
        float v[nb::pCount] {};
        v[nb::pDry] = 1.0f; v[nb::pAnalog] = 0.0f; v[nb::pShift] = 0.0f; v[nb::pSub] = 0.0f;             // BEZ oktawera: sama prawdziwa gitara basowa
        v[nb::pComp] = nv::clampf (p.comp * 0.1f, 0.0f, 1.0f); v[nb::pHead] = (float) std::max (0, std::min (5, p.head)); v[nb::pDrive] = nv::clampf (p.drive, 0.0f, 10.0f);
        v[nb::pBlend] = nv::clampf (p.blend * 0.1f, 0.0f, 1.0f); v[nb::pLowEq] = p.low; v[nb::pLoMid] = p.loMid; v[nb::pHiMid] = p.hiMid; v[nb::pTreble] = p.treble;
        v[nb::pCab] = (float) std::max (0, std::min (nb::kNumCabs - 1, p.cab)); v[nb::pCabMic] = nv::clampf (p.mic * 0.1f, 0.0f, 1.0f); v[nb::pMix] = 1.0f; v[nb::pLevel] = p.levelDb;
        dsp.setParams (v);
        // bramka: prog -78 dB (galka 0,1) ... -42 dB (galka 10); zamyka sie 4 dB nizej, podtrzymanie 80 ms (bas dlugo wybrzmiewa); galka 0 = wylaczona
        const bool gateOn = p.gate > 0.05f; const float thr = std::pow (10.0f, (-78.0f + 3.6f * p.gate) / 20.0f), thrClose = thr * 0.63f; const int holdN = (int) (0.080 * fs);
        for (int i = 0; i < n; ++i)
        {
            if (! (std::abs (l[i]) <= 8.0f)) l[i] = 0.0f; if (! (std::abs (r[i]) <= 8.0f)) r[i] = 0.0f;           // zabezpieczenie: smieci z hosta (NaN itp.)
            const float m = 0.5f * (l[i] + r[i]); const float hp = m - hpX + 0.992f * hpZ; hpX = m; hpZ = hp;      // detektor bez skladowej stalej
            const float a = std::abs (hp); env = a > env ? a : env * envRel;
            if (env >= thr) { open = true; hold = holdN; } else if (env < thrClose) { if (hold > 0) --hold; else open = false; }
            const float tgt = (! gateOn || open) ? 1.0f : 0.0f; gain += (tgt - gain) * (tgt > gain ? atk : rel);
            l[i] *= gain; r[i] *= gain;
        }
        dsp.process (l, r, n);
        if (delay > 0) for (int i = 0; i < n; ++i)
        {
            const size_t sz = dl[0].size(); const float ol = dl[0][(size_t) dw], orr = dl[1][(size_t) dw]; dl[0][(size_t) dw] = l[i]; dl[1][(size_t) dw] = r[i]; l[i] = ol; r[i] = orr;
            if (++dw >= (int) sz - 1) dw = 0;
        }
    }
private:
    nb::BassDSP dsp; double fs = 48000.0; int delay = 0, dw = 0, hold = 0; std::vector<float> dl[2];
    float env = 0, gain = 1, atk = 0.02f, rel = 0.001f, envRel = 0.999f, hpZ = 0, hpX = 0; bool open = true;
};
} // namespace eltbass
