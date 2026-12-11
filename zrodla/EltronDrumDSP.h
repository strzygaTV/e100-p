// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRON 100 - silnik bebnow automatu perkusyjnego: syntezowane zestawy (modele bebnow i blach), warstwy glosnosci, round-robin,
// glosy z duszeniem hi-hata, wbudowany poglos pomieszczenia.
#pragma once
#include "EltronRoomDSP.h"
#include <vector>
#include <array>
#include <cstring>
#include <memory>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace nd
{
enum { dKick, dSnare, dSide, dClap, dHatC, dHatP, dHatO, dTom1, dTom2, dTom3, dTom4, dCrash1, dCrash2, dRide, dChina, dCount };
static const int kMidi[dCount] = { 36, 38, 37, 39, 42, 44, 46, 50, 47, 45, 43, 49, 57, 51, 52 };
static const char* const kNames[dCount] = { "Stopa", "Werbel", "Drewienko (side stick)", "Klaps (clap)", "Hi-hat zamknięty", "Hi-hat pedał", "Hi-hat otwarty", "Tom 1 (wysoki)",
                                            "Tom 2", "Tom 3", "Tom floor", "Crash 1", "Crash 2", "Ride", "China" };
static const char* const kShort[dCount] = { "STOPA", "WERBEL", "SIDE", "CLAP", "HH ZAMK", "HH PEDAŁ", "HH OTW", "TOM 1", "TOM 2", "TOM 3", "FLOOR", "CRASH 1", "CRASH 2", "RIDE", "CHINA" };
static inline int pieceFromMidi (int n)
{
    switch (n)
    {
        case 35: case 36: return dKick;                    case 38: case 40: return dSnare;           case 37: return dSide;       case 39: return dClap;
        case 42: return dHatC;                             case 44: return dHatP;                     case 46: return dHatO;
        case 50: case 48: return n == 50 ? dTom1 : dTom2;  case 47: return dTom2;                     case 45: return dTom3;       case 43: case 41: return dTom4;
        case 49: return dCrash1;                           case 57: case 55: return dCrash2;          case 51: case 59: case 53: case 56: case 54: return dRide;
        case 52: return dChina;                            default: return -1;
    }
}
static const float kPan[dCount] = { 0.0f, 0.04f, 0.04f, 0.0f, -0.35f, -0.35f, -0.35f, -0.28f, -0.10f, 0.15f, 0.32f, -0.55f, 0.50f, 0.42f, 0.30f };

struct Smp { std::vector<float> l, r; int n() const { return (int) l.size(); } };
static constexpr int kLayers = 4, kRR = 4;
struct Bank
{
    Smp s[dCount][kLayers][kRR]; int layers[dCount] {}, rr[dCount] {};
    bool has (int p) const { return layers[p] > 0; }
    const Smp* pickRR (int p, int vel, int ri) const { if (layers[p] <= 0) return nullptr; const int L = layers[p]; return &s[p][std::min (L - 1, vel * L / 128)][rr[p] > 1 ? ri % rr[p] : 0]; }
    const Smp* pick (int p, int vel, int counter) const
    {
        if (layers[p] <= 0) return nullptr;
        const int L = layers[p], li = std::min (L - 1, vel * L / 128), ri = rr[p] > 1 ? counter % rr[p] : 0; return &s[p][li][ri];
    }
};

// ---------------- prosty filtr (SVF) i generator szumu
struct Svf
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
    void set (double fs, double f, double q) { const double g = std::tan (3.14159265358979 * std::min (f, fs * 0.45) / fs); k = (float) (1.0 / q); a1 = (float) (1.0 / (1.0 + g * (g + k))); a2 = (float) (g * a1); a3 = (float) (g * a2); }
    void process (float v0, float& lp, float& bp, float& hp)
    { const float v3 = v0 - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3; ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; bp = v1; lp = v2; hp = v0 - k * v1 - v2; }
    float lowpass (float v) { float a, b, c; process (v, a, b, c); return a; }
    float bandpass (float v) { float a, b, c; process (v, a, b, c); return b; }
    float highpass (float v) { float a, b, c; process (v, a, b, c); return c; }
};
struct Rng { uint32_t s; explicit Rng (uint32_t seed) : s (seed * 2654435761u + 12345u) {} float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s & 0xffffff) / 8388607.5f - 1.0f; } float u() { return next() * 0.5f + 0.5f; } };

struct KitDef
{
    const char* name;
    float kF0, kF1, kDec, kClick, kDrive;                 // stopa: czestotliwosc poczatkowa/koncowa, zanik (s), klik uderzaka, przester
    float sF, sWire, sDec, sSnap;                         // werbel: strojenie (Hz), sprezyny, zanik, trzask
    float hBright, hDec;                                  // hi-hat: jasnosc, zanik zamknietego
    float tBase, tDec;                                    // tomy: strojenie bazowe (Hz), zanik
    float cBright, cDec, rBright;                         // blachy
    int roomPreset;                                       // sugerowany pogloss (indeks nr::kPresets)
};
static const KitDef kKits[] = {
    { "Rock – studio (live room)",              62, 46, 0.42f, 0.55f, 1.6f,   188, 0.75f, 0.20f, 0.5f,   0.60f, 0.050f,  100, 0.55f,  0.60f, 1.0f, 0.55f, 1 },
    { "Metal – ciasny, klikający",              70, 48, 0.30f, 0.90f, 2.4f,   200, 0.85f, 0.17f, 0.8f,   0.80f, 0.040f,  118, 0.45f,  0.78f, 0.85f, 0.70f, 1 },
    { "Death metal – triggery (ultra-click)",   78, 50, 0.22f, 1.00f, 3.2f,   215, 0.55f, 0.13f, 1.0f,   0.85f, 0.034f,  125, 0.38f,  0.82f, 0.75f, 0.78f, 1 },
    { "Jazz – ciepły, niski",                   56, 44, 0.55f, 0.20f, 1.0f,   172, 0.60f, 0.24f, 0.2f,   0.40f, 0.075f,   88, 0.75f,  0.40f, 1.6f,  0.38f, 0 },
    { "Punk – surowy, jasny",                   66, 48, 0.36f, 0.70f, 2.0f,   205, 0.90f, 0.19f, 0.7f,   0.75f, 0.045f,  112, 0.48f,  0.75f, 0.9f,  0.65f, 0 },
    { "Vintage 70s – luźny, ciepły",            58, 45, 0.50f, 0.35f, 1.3f,   178, 0.65f, 0.26f, 0.3f,   0.45f, 0.060f,   92, 0.70f,  0.45f, 1.4f,  0.42f, 0 },
    { "Elektro / 808 (syntetyczny)",            52, 38, 0.80f, 0.15f, 1.8f,   182, 0.50f, 0.22f, 0.4f,   0.90f, 0.030f,   85, 0.85f,  0.90f, 0.7f,  0.80f, 0 } };
static const int kNumKits = (int) (sizeof (kKits) / sizeof (kKits[0]));

// ---------------- synteza pojedynczych elementow zestawu
struct Synth
{
    double fs;
    explicit Synth (double sr) : fs (sr) {}
    Smp mono (std::vector<float>&& v) const { Smp s; s.r = v; s.l = std::move (v); return s; }
    static void fadeTail (std::vector<float>& v, int n) { const int m = (int) v.size(); n = std::min (n, m); for (int i = 0; i < n; ++i) v[(size_t) (m - 1 - i)] *= (float) i / (float) n; }
    void lpf (std::vector<float>& v, double f, int passes = 2) const { for (int p = 0; p < passes; ++p) { Svf s; s.set (fs, f, 0.707); for (auto& x : v) x = s.lowpass (x); } }
    static void norm (std::vector<float>& v, float peak)
    { float m = 1e-9f; for (float x : v) m = std::max (m, std::abs (x)); const float g = peak / m; for (auto& x : v) x *= g; }

    Smp kick (const KitDef& k, float vel, uint32_t seed) const
    {
        Rng rng (seed); const int N = (int) (fs * std::min (1.0, k.kDec * 1.5 + 0.18)); std::vector<float> o ((size_t) N); double ph = 0; Svf bp, hp;
        const float f0 = k.kF0 * (1.35f + 0.5f * vel) * 1.9f, f1 = k.kF1; bp.set (fs, 3200.0 + 1500.0 * vel, 0.9); hp.set (fs, 1800.0, 0.7);
        const float drive = k.kDrive * (0.6f + 0.8f * vel);
        for (int i = 0; i < N; ++i)
        {
            const double t = (double) i / fs; const double f = f1 + (f0 - f1) * std::exp (-t / (0.018 + 0.012 * k.kDec)); ph += 6.283185307 * f / fs;
            float body = (float) (std::sin (ph) * std::exp (-t / (k.kDec * 0.26)) + 0.30 * std::sin (ph * 1.0 + 0.9) * std::exp (-t / (k.kDec * 0.12)));
            const float nz = rng.next(); const float click = (bp.bandpass (nz) * 1.6f + hp.highpass (nz) * 0.5f) * (float) std::exp (-t / 0.0035) * k.kClick * (0.4f + 0.8f * vel);
            const float thump = (float) (std::sin (ph * 0.5) * std::exp (-t / (k.kDec * 0.4))) * 0.25f;
            const float knock = (float) (std::sin (6.283185307 * (2100.0 + 1500.0 * vel) * t) * std::exp (-t / 0.0030)) * k.kClick * (0.35f + 0.7f * vel) * 0.55f;            // pałka uderza w naciag
            const float head2 = (float) (std::sin (ph * 1.012 + 0.4) * std::exp (-t / (k.kDec * 0.40))) * 0.22f;                                                 // rezonansowy naciag
            const float shell = (float) (std::sin (6.283185307 * f1 * 2.6 * t) * std::exp (-t / (k.kDec * 0.08))) * 0.12f * (0.3f + vel);                        // korpus
            float s = body + click * 0.65f + knock + thump + head2 + shell; s = std::tanh (s * drive) / std::tanh (drive); o[(size_t) i] = s;
        }
        fadeTail (o, (int) (fs * 0.02)); norm (o, 0.95f); return mono (std::move (o));
    }
    Smp snare (const KitDef& k, float vel, uint32_t seed, bool rim = false) const
    {
        Rng rng (seed); const int N = (int) (fs * (k.sDec * 2.4 + 0.16)); std::vector<float> o ((size_t) N); Svf b1, h1, b2, rat, crk; double p1 = 0; double mph[6] = {}, me[6], med[6], mf[6], ma[6]; static const double mr[6] = { 1.0, 1.593, 2.136, 2.296, 2.653, 2.918 }, mA[6] = { 0.80, 0.50, 0.30, 0.22, 0.14, 0.10 }, mD[6] = { 0.28, 0.18, 0.13, 0.11, 0.09, 0.07 };
        const double fcx = 900.0 + 7500.0 * std::pow ((double) vel, 1.4);
        for (int m = 0; m < 6; ++m) { mf[m] = k.sF * mr[m] * (1.0 + 0.004 * rng.next()); ma[m] = mA[m] / (1.0 + (m == 0 ? 0.0 : std::pow (mf[m] / fcx, 2.0))); me[m] = 1.0; med[m] = std::exp (-1.0 / (fs * k.sDec * mD[m])); } rat.set (fs, 85.0, 0.7); crk.set (fs, 3600.0, 0.55);
        b1.set (fs, 3300.0 + 1500.0 * vel * k.sSnap, 0.6); h1.set (fs, 1100.0, 0.7); b2.set (fs, 5800.0, 0.8);
        const float f = k.sF * (0.97f + 0.06f * vel);
        for (int i = 0; i < N; ++i)
        {
            const double t = (double) i / fs; const double fb = f * (1.0 + 0.22 * std::exp (-t / 0.012)); p1 += 6.283185307 * fb / fs;
            const double glide = fb / k.sF; float tone = 0.0f; for (int m = 0; m < 6; ++m) { mph[m] += 6.283185307 * mf[m] * glide / fs; tone += (float) (std::sin (mph[m]) * ma[m] * me[m]); me[m] *= med[m]; }
            tone += (float) (std::sin (6.283185307 * 2900.0 * t) * std::exp (-t / 0.0022)) * 0.25f * (0.3f + vel);                                                   // stuk pałeczki
            const float nz = rng.next();
            const float rattle = std::max (0.25f, std::min (1.7f, 1.0f + 2.2f * rat.lowpass (rng.next())));          // sprezyny drgaja nierownomiernie (nie jednostajny szum)
            const float wires = (b1.bandpass (nz) * 1.1f + h1.highpass (nz) * 0.14f + b2.bandpass (nz) * 0.08f) * rattle * (float) (std::exp (-t / (k.sDec * 0.55)) * (0.4 + 0.6 * std::exp (-t / 0.02)));
            const float crack = crk.bandpass (nz) * 1.6f * (float) std::exp (-t / 0.0022) * 0.9f * k.sSnap * (0.3f + vel);
            o[(size_t) i] = rim ? (float) (std::sin (6.283185307 * 1750.0 * t) * std::exp (-t / 0.006) * 0.7 + std::sin (6.283185307 * 480.0 * t) * std::exp (-t / 0.018) * 0.5) + crack * 0.6f
                                : tone * (0.55f + 0.35f * (1.0f - k.sWire)) + wires * k.sWire * (0.55f + 0.5f * vel) + crack;
        }
        if (rim) { o.resize ((size_t) (fs * 0.12)); }
        if (! rim) lpf (o, 8200.0, 1);
        fadeTail (o, (int) (fs * 0.015)); norm (o, 0.92f); return mono (std::move (o));
    }
    Smp clap (float vel, uint32_t seed) const
    {
        Rng rng (seed); const int N = (int) (fs * 0.42); std::vector<float> o ((size_t) N); Svf bp, bp2; bp.set (fs, 1250.0, 1.1); bp2.set (fs, 2700.0, 0.9);
        static const double bt[4] = { 0.0, 0.011, 0.023, 0.036 };
        for (int i = 0; i < N; ++i)
        {
            const double t = (double) i / fs; float e = 0; for (int b = 0; b < 3; ++b) if (t >= bt[b]) e += (float) std::exp (-(t - bt[b]) / 0.0045) * 0.7f;
            if (t >= bt[3]) e += (float) std::exp (-(t - bt[3]) / 0.11);
            const float nz = rng.next(); o[(size_t) i] = (bp.bandpass (nz) * 1.3f + bp2.bandpass (nz) * 0.6f) * e * (0.5f + 0.5f * vel);
        }
        fadeTail (o, (int) (fs * 0.02)); norm (o, 0.85f); return mono (std::move (o));
    }
    Smp hat (const KitDef& k, int kind, float vel, uint32_t seed) const        // kind 0 zamkniety, 1 pedal, 2 otwarty; modalna chmura skladowych (jak cienka blacha), nie fala prostokatna
    {
        Rng rng (seed); const double dec = kind == 0 ? k.hDec * 0.55 : kind == 1 ? k.hDec * 0.9 : 0.10 + k.hDec * 2.0; const int N = (int) (fs * (dec * 7.5 + 0.05));
        const int P = 44; struct Pt { double c, s, dc, ds, a, d, e, ed; }; std::vector<Pt> parts ((size_t) P); const double hiF = 9500.0 + 5500.0 * k.hBright;
        for (int j = 0; j < P; ++j)
        {
            const double f = (j < 8 ? 1500.0 : 3200.0) * std::pow ((j < 8 ? 2600.0 : hiF) / (j < 8 ? 1500.0 : 3200.0), (double) rng.u()), w = 6.283185307 * f / fs, ph = 6.283185307 * rng.u(); Pt& q = parts[(size_t) j];
            q.c = std::cos (ph); q.s = std::sin (ph); q.dc = std::cos (w); q.ds = std::sin (w); q.a = (0.4 + 0.6 * rng.u()) * (j < 8 ? 0.5 : 1.0); q.d = dec * (0.45 + 1.1 * rng.u()) * (kind == 2 && f < 5000.0 ? 1.3 : 1.0); q.e = 1.0; q.ed = std::exp (-1.0 / (fs * q.d));
        }
        Svf hp, hp2, bp; hp.set (fs, 3300.0 + 1200.0 * vel, 0.7); hp2.set (fs, 2400.0, 0.7); bp.set (fs, 8200.0, 0.55); std::vector<float> o ((size_t) N);
        for (int i = 0; i < N; ++i)
        {
            const double t = (double) i / fs; double sm = 0; for (auto& q : parts) { const double nc = q.c * q.dc - q.s * q.ds, ns = q.s * q.dc + q.c * q.ds; q.c = nc; q.s = ns; sm += q.s * q.a * q.e; q.e *= q.ed; }
            if ((i & 1023) == 1023) for (auto& q : parts) { const double m = std::sqrt (q.c * q.c + q.s * q.s); q.c /= m; q.s /= m; }
            const float nz = rng.next(); const double env = std::exp (-t / dec); const double stick = std::exp (-t / 0.0018);
            float x = (float) (sm * 0.085) + (hp.highpass (nz) * 0.38f + bp.bandpass (nz) * 0.26f + hp2.highpass (nz) * 0.16f * k.hBright) * (float) (env * (kind == 2 ? 0.75 : 0.55) + stick * 0.9);
            o[(size_t) i] = x * (0.30f + 0.70f * vel);
        }
        lpf (o, 13500.0); fadeTail (o, (int) (fs * 0.012)); norm (o, 0.8f); return mono (std::move (o));
    }
    Smp tom (const KitDef& k, int idx, float vel, uint32_t seed) const         // idx 0..3 od wysokiego do floor; modalna membrana + rezonansowy naciag
    {
        static const float ratio[4] = { 1.55f, 1.22f, 1.0f, 0.76f }; Rng rng (seed); const double f = k.tBase * ratio[idx]; const double d = k.tDec * (1.0 + idx * 0.18) * 0.72; const int N = (int) (fs * (d * 1.6 + 0.15));
        static const double mr[6] = { 1.0, 1.593, 2.136, 2.296, 2.653, 2.918 }, mA[6] = { 1.0, 0.50, 0.32, 0.20, 0.14, 0.10 }, mD[6] = { 0.30, 0.16, 0.12, 0.10, 0.08, 0.07 };
        const double fcx = 700.0 + 6500.0 * std::pow ((double) vel, 1.4); constexpr int M = 12; double ph[M] = {}, e[M], ed[M], fq[M], am[M];
        for (int m = 0; m < 6; ++m)
        {
            const double fm = f * mr[m] * (1.0 + 0.004 * rng.next()), tilt = m == 0 ? 1.0 : 1.0 / (1.0 + std::pow (fm / fcx, 2.0));
            fq[m] = fm; am[m] = mA[m] * tilt; e[m] = 1.0; ed[m] = std::exp (-1.0 / (fs * d * mD[m]));
            fq[m + 6] = fm * (1.010 + 0.012 * rng.u()); am[m + 6] = 0.5 * mA[m] * tilt; e[m + 6] = 1.0; ed[m + 6] = std::exp (-1.0 / (fs * d * mD[m] * 1.25));      // dolny naciag: lekko rozstrojony (dudnienie)
        }
        std::vector<float> o ((size_t) N); Svf lp, bp; lp.set (fs, 9000.0, 0.7); bp.set (fs, 2400.0 + 1500.0 * vel, 0.9);
        for (int i = 0; i < N; ++i)
        {
            const double t = (double) i / fs, g = 1.0 + 0.42 * std::exp (-t / 0.035); float sm = 0.0f;
            for (int m = 0; m < M; ++m) { ph[m] += 6.283185307 * fq[m] * g / fs; sm += (float) (std::sin (ph[m]) * am[m] * e[m]); e[m] *= ed[m]; }
            const float nz = rng.next(); sm += bp.bandpass (nz) * (float) std::exp (-t / 0.005) * (0.35f + 0.7f * vel) + (float) (std::sin (6.283185307 * 2700.0 * t) * std::exp (-t / 0.0025)) * 0.3f * (0.3f + vel);
            o[(size_t) i] = lp.lowpass (sm);
        }
        fadeTail (o, (int) (fs * 0.02)); norm (o, 0.92f); return mono (std::move (o));
    }
    // blachy: chmura nieharmonicznych skladowych (oscylatory obrotowe) + szum o zaniku zaleznym od pasma
    Smp cymbal (int kind, const KitDef& k, float vel, uint32_t seed) const     // 0 crash, 1 crash 2 (mniejszy), 2 ride, 3 china
    {
        Rng rng (seed); const double dec = (kind == 2 ? 0.75 : kind == 3 ? 0.42 : kind == 1 ? 0.48 : 0.60) * k.cDec; const int N = (int) (fs * std::min (5.5, dec * 7.5));
        const double lo = kind == 3 ? 380.0 : kind == 2 ? 520.0 : kind == 1 ? 450.0 : 360.0, hi = (kind == 2 ? 11500.0 : 13500.0) * (0.55 + 0.45 * k.cBright);
        const int P = 56; struct Pt { double c, s, dc, ds, a, d, vib, vph, e, ed; }; std::vector<Pt> parts ((size_t) P);
        for (int j = 0; j < P; ++j)
        {
            const double f = lo * std::pow (hi / lo, (double) rng.u()), w = 6.283185307 * f / fs, ph = 6.283185307 * rng.u(); Pt& q = parts[(size_t) j];
            q.c = std::cos (ph); q.s = std::sin (ph); q.dc = std::cos (w); q.ds = std::sin (w); q.a = std::pow (f / 1000.0, -0.55) * (0.3 + 0.7 * rng.u()) * (f < 1200.0 ? 0.8 : 1.0);
            q.d = dec * std::pow (1500.0 / f, kind == 2 ? 0.30 : 0.55) * (0.6 + 0.8 * rng.u()); q.vib = 0.00002 * rng.u(); q.vph = rng.u() * 6.28; q.e = 1.0; q.ed = std::exp (-1.0 / (fs * q.d));
        }
        std::vector<float> o ((size_t) N, 0.0f); Svf hp, bp, hp2; hp.set (fs, kind == 2 ? 4500.0 : 3200.0, 0.7); bp.set (fs, 6500.0 * (0.7 + 0.3 * k.cBright), 0.5); hp2.set (fs, 2200.0, 0.7);
        const double attack = kind == 3 ? 0.0008 : 0.0015; const bool ride = kind == 2;
        for (int i = 0; i < N; ++i)
        {
            const double t = (double) i / fs; double s = 0; for (auto& q : parts)
            {
                const double nc = q.c * q.dc - q.s * q.ds, ns = q.s * q.dc + q.c * q.ds; q.c = nc; q.s = ns; s += q.s * q.a * q.e; q.e *= q.ed;
            }
            if ((i & 1023) == 1023) for (auto& q : parts) { const double m = std::sqrt (q.c * q.c + q.s * q.s); q.c /= m; q.s /= m; }
            const float nz = rng.next(); const double wash = ride ? 0.12 * std::exp (-t / (dec * 0.55)) : (kind == 3 ? 0.55 : 0.42) * std::exp (-t / (dec * 0.40));
            const double hit = (ride ? 0.55 : 0.35) * std::exp (-t / (ride ? 0.015 : 0.004));                // ping / uderzenie
            float x = (float) (s * (ride ? 0.10 : 0.07)) + (hp.highpass (nz) * 0.45f + bp.bandpass (nz) * 0.45f + hp2.highpass (nz) * 0.45f) * (float) (wash + hit);
            const double at = t < attack ? t / attack : 1.0; o[(size_t) i] = x * (float) at * (0.35f + 0.65f * vel);
        }
        lpf (o, kind == 2 ? 10500.0 : 13000.0); fadeTail (o, (int) (fs * 0.05)); norm (o, 0.85f);
        Smp sm; sm.l = o; sm.r.assign (o.size(), 0.0f);                    // pseudo-stereo: R = opozniony i filtrowany wariant
        const int dl = (int) (fs * 0.00035); for (size_t i = 0; i < o.size(); ++i) sm.r[i] = (i >= (size_t) dl ? o[i - (size_t) dl] : 0.0f) * 0.82f + (i >= (size_t) (dl * 3) ? o[i - (size_t) (dl * 3)] : 0.0f) * 0.22f;
        return sm;
    }
    Smp ridePieceBell (const KitDef& k, float vel, uint32_t seed) const { return cymbal (2, k, vel, seed); }

    // buduje caly zestaw
    std::shared_ptr<Bank> build (int kitIdx) const
    {
        const KitDef& k = kKits[std::max (0, std::min (kNumKits - 1, kitIdx))]; auto b = std::make_shared<Bank>(); static const float lv[4] = { 0.18f, 0.42f, 0.70f, 1.0f };
        static const float lg[4] = { 0.40f, 0.62f, 0.82f, 1.0f };
        auto put = [&] (int p, int layer, int rr, Smp&& s) { for (auto& x : s.l) x *= lg[layer]; for (auto& x : s.r) x *= lg[layer]; b->s[p][layer][rr] = std::move (s); b->layers[p] = std::max (b->layers[p], layer + 1); b->rr[p] = std::max (b->rr[p], rr + 1); };
        for (int L = 0; L < 4; ++L)
        {
            const float v = lv[L]; const uint32_t sd = (uint32_t) (L * 977 + kitIdx * 31);
            for (int r = 0; r < 4; ++r)
            {
                put (dKick, L, r, kick (k, v, sd + 1 + (uint32_t) r)); put (dSnare, L, r, snare (k, v, sd + 10 + (uint32_t) r)); put (dSide, L, r, snare (k, v, sd + 20 + (uint32_t) r, true)); put (dClap, L, r, clap (v, sd + 30 + (uint32_t) r));
                put (dHatC, L, r, hat (k, 0, v, sd + 40 + (uint32_t) r)); put (dHatP, L, r, hat (k, 1, v, sd + 50 + (uint32_t) r)); put (dHatO, L, r, hat (k, 2, v, sd + 60 + (uint32_t) r));
            }
            for (int r = 0; r < 3; ++r) for (int t = 0; t < 4; ++t) put (dTom1 + t, L, r, tom (k, t, v, sd + 70 + (uint32_t) (t * 5 + r)));
            for (int r = 0; r < 2; ++r) { put (dCrash1, L, r, cymbal (0, k, v, sd + 100 + (uint32_t) r)); put (dCrash2, L, r, cymbal (1, k, v, sd + 110 + (uint32_t) r)); put (dRide, L, r, cymbal (2, k, v, sd + 120 + (uint32_t) r)); put (dChina, L, r, cymbal (3, k, v, sd + 130 + (uint32_t) r)); }
        }
        return b;
    }
};

// ---------------- biquad (RBJ) do korekcji grup instrumentow
struct Bq
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void peak (double fs, double f, double q, double gdb) { const double A = std::pow (10.0, gdb / 40.0), w = 6.283185307 * f / fs, al = std::sin (w) / (2 * q), c = std::cos (w), a0 = 1 + al / A; b0 = (float) ((1 + al * A) / a0); b1 = (float) (-2 * c / a0); b2 = (float) ((1 - al * A) / a0); a1 = b1; a2 = (float) ((1 - al / A) / a0); }
    void hp (double fs, double f, double q) { const double w = 6.283185307 * f / fs, al = std::sin (w) / (2 * q), c = std::cos (w), a0 = 1 + al; b0 = (float) ((1 + c) / 2 / a0); b1 = (float) (-(1 + c) / a0); b2 = b0; a1 = (float) (-2 * c / a0); a2 = (float) ((1 - al) / a0); }
    float process (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};
static inline int groupOf (int p) { return p == dKick ? 0 : (p == dSnare || p == dSide || p == dClap) ? 1 : (p >= dTom1 && p <= dTom4) ? 2 : (p == dHatC || p == dHatP || p == dHatO) ? 3 : 4; }

// ---------------- silnik: glosy, choke, pan, tlumienie, pogloss
struct Voice { const Smp* s = nullptr; double pos = 0; float gl = 0, gr = 0, rate = 1, damp = 1.0f, env = 1.0f; int piece = 0, delay = 0; bool active = false, choke = false; int ageSamples = 0; };

class DrumsDSP
{
public:
    static constexpr int kMaxVoices = 64;
    void prepare (double sr)
    {
        fs = sr; busInit = false; envG = envP = 0.0f; room.prepare (sr); bankCache.fill (nullptr); setKit (kit); roomDirty = true; for (auto& v : voices) v.active = false; counter = 0;
        bufL.assign (4096, 0.0f); bufR.assign (4096, 0.0f);
    }
    void setKit (int k) { kit = std::max (0, std::min (nd::kNumKits - 1, k)); }
    void setBank (std::shared_ptr<Bank> b) { synthBank = std::move (b); }
    void setCustom (std::shared_ptr<Bank> b) { custom = std::move (b); }
    bool customActive = false;
    std::shared_ptr<Bank> synthBank, custom;

    float level[dCount], tune[dCount], damping[dCount], pan[dCount]; float rateBase = 1.0f;                     // probki zestawu sa liczone dla 48 kHz; przy innej czestotliwosci karty odtwarzamy je odpowiednio szybciej/wolniej
    float master = 0.8f, humanize = 0.0f, roomMixOverride = -1.0f, roomTime = 1.0f; int roomPreset = 0;
    DrumsDSP() { for (int i = 0; i < dCount; ++i) { level[i] = 1.0f; tune[i] = 0.0f; damping[i] = 0.0f; pan[i] = kPan[i]; } }

    float lastHit[dCount] {};                  // do animacji edytora (0..1, gasnie)
    int lastRR[dCount] {};
    void trigger (int midiNote, int vel, int delay)
    {
        const int p = pieceFromMidi (midiNote); if (p < 0 || vel <= 0) return;
        auto bank = customActive && custom != nullptr && custom->has (p) ? custom : synthBank; if (bank == nullptr || ! bank->has (p)) return;
        float v = (float) vel; if (humanize > 0.0f) { rngS = rngS * 1664525u + 1013904223u; v *= 1.0f + humanize * 0.25f * ((float) ((rngS >> 8) & 0xffff) / 32768.0f - 1.0f); }
        const int iv = std::max (1, std::min (127, (int) v)); int ri = 0; if (bank->rr[p] > 1) { rngS = rngS * 1664525u + 1013904223u; ri = (lastRR[p] + 1 + (int) ((rngS >> 12) % (uint32_t) (bank->rr[p] - 1))) % bank->rr[p]; lastRR[p] = ri; }   // losowe round-robin bez powtorzen (bez efektu karabinu)
        ++counter; const Smp* s = bank->pickRR (p, iv, ri); if (s == nullptr || s->n() == 0) return;
        if (p == dHatC || p == dHatP) for (auto& o : voices) if (o.active && o.piece == dHatO) o.choke = true;       // zamkniecie hi-hata dusi otwarty
        Voice* vv = nullptr; for (auto& o : voices) if (! o.active) { vv = &o; break; }
        if (vv == nullptr) { int best = 0; for (int i = 1; i < kMaxVoices; ++i) if (voices[i].ageSamples > voices[best].ageSamples) best = i; vv = &voices[best]; }
        const float g = std::pow (v / 127.0f, 0.85f) * level[p]; const float pn = std::max (-1.0f, std::min (1.0f, pan[p])); const float a = (pn + 1.0f) * 0.7853981634f;
        vv->s = s; vv->pos = 0; vv->gl = g * std::cos (a) * 1.41421356f * 0.7071f; vv->gr = g * std::sin (a) * 1.41421356f * 0.7071f; rngS = rngS * 1664525u + 1013904223u; const float jit = ((float) ((rngS >> 8) & 0xffff) / 32768.0f - 1.0f); vv->rate = std::pow (2.0f, (tune[p] + jit * 0.06f * (1.0f + humanize * 2.0f)) / 12.0f) * rateBase; vv->piece = p; vv->delay = delay;
        const float d = damping[p]; vv->damp = d <= 0.001f ? 1.0f : (float) std::exp (-1.0 / (fs * (0.02 + 1.2 * (1.0 - d) * (1.0 - d)))); vv->env = 1.0f; vv->active = true; vv->choke = false; vv->ageSamples = 0;
        lastHit[p] = std::min (1.0f, 0.3f + v / 160.0f);
    }
    // wejscie: bufory stereo (wyczyszczone), n probek; zdarzenia MIDI podaje wywolujacy przez trigger() z opoznieniem
    void render (float* L, float* R, int n)
    {
        (void) L; (void) R; for (auto& g : gb) for (auto& c : g) { c.assign ((size_t) n, 0.0f); }
        for (auto& v : voices)
        {
            if (! v.active) continue;
            const Smp& s = *v.s; const int len = s.n(); auto& gl = gb[groupOf (v.piece)][0]; auto& gr = gb[groupOf (v.piece)][1];
            for (int i = 0; i < n; ++i)
            {
                if (v.delay > 0) { --v.delay; continue; }
                const int ip = (int) v.pos; if (ip >= len - 1) { v.active = false; break; }
                float xl, xr; if (v.rate == 1.0f) { xl = s.l[(size_t) ip]; xr = s.r[(size_t) ip]; }
                else { const float fr = (float) (v.pos - ip); xl = s.l[(size_t) ip] + fr * (s.l[(size_t) ip + 1] - s.l[(size_t) ip]); xr = s.r[(size_t) ip] + fr * (s.r[(size_t) ip + 1] - s.r[(size_t) ip]); }
                v.pos += v.rate; v.env *= v.damp; if (v.choke) { v.env *= 0.9965f; if (v.env < 0.003f) { v.active = false; break; } }
                gl[(size_t) i] += xl * v.gl * v.env; gr[(size_t) i] += xr * v.gr * v.env; ++v.ageSamples;
            }
        }
        for (auto& h : lastHit) h *= 0.9992f;
    }
    // zestaw -> master -> pogloss pomieszczen -> limiter
    void finish (float* L, float* R, int n)
    {
        const bool shape = ! customActive;                                       // obrobka miksu (EQ grup, przecieki, kompresja) tylko dla zestawow syntezowanych; wlasne probki graja czysto
        if (gb[0][0].size() < (size_t) n) for (auto& g : gb) for (auto& c : g) c.assign ((size_t) n, 0.0f);
        if (! busInit) initBus();
        for (int i = 0; i < n; ++i)
        {
            float sl = 0, sr = 0; float kk = 0, sn = 0, tm = 0;
            for (int g = 0; g < 5; ++g)
            {
                float xl = gb[g][0][(size_t) i], xr = gb[g][1][(size_t) i];
                if (shape && g <= 2) { const float dr = g == 0 ? 1.5f : 1.25f; xl = (std::tanh (xl * dr + 0.18f) - 0.1781f) / dr; xr = (std::tanh (xr * dr + 0.18f) - 0.1781f) / dr; }   // lekkie nasycenie (asymetria = parzyste harmoniczne)
                if (shape) for (int e = 0; e < 3; ++e) { xl = eq[g][e][0].process (xl); xr = eq[g][e][1].process (xr); }
                if (g == 0) kk = 0.5f * (xl + xr); else if (g == 1) sn = 0.5f * (xl + xr); else if (g == 2) tm = 0.5f * (xl + xr);
                sl += xl; sr += xr;
            }
            if (shape)                                                          // przeciek do overheadow: opoznione, przyciemnione kopie stopy / werbla / tomow (spojnosc zestawu, filtr grzebieniowy jak w prawdziwym pokoju)
            {
                const float src = ohLp.lowpass (0.12f * kk + 0.5f * sn + 0.45f * tm); ohBuf[(size_t) ohPos] = src;
                const int dL = (int) (fs * 0.0021), dR = (int) (fs * 0.0033); const int m = (int) ohBuf.size();
                sl += 0.30f * ohBuf[(size_t) ((ohPos - dL + m) % m)]; sr += 0.30f * ohBuf[(size_t) ((ohPos - dR + m) % m)]; ohPos = (ohPos + 1) % m;
                const float lvl = std::max (std::abs (sl), std::abs (sr));                                  // kompresor klejacy + rownolegly (new york)
                const float cg = lvl > envG ? atkG : relG; envG += (lvl - envG) * cg; const float gr = envG > 0.30f ? std::pow (envG / 0.30f, -0.62f) : 1.0f;
                const float cp = lvl > envP ? atkP : relP; envP += (lvl - envP) * cp; const float gp = envP > 0.08f ? std::pow (envP / 0.08f, -0.85f) : 1.0f;
                const float dl = sl * gr * 1.18f, dr = sr * gr * 1.18f; sl = dl + 0.28f * sl * gp * 2.0f; sr = dr + 0.28f * sr * gp * 2.0f;
            }
            L[i] = sl * master; R[i] = sr * master;
        }
        if (roomOn)
        {
            float p[nr::pCount]; std::memcpy (p, nr::kPresets[std::max (0, std::min (nr::kNumPresets - 1, roomPreset))].v, sizeof (p));
            if (roomMixOverride >= 0.0f) { p[nr::pMix] = roomMixOverride; }
            p[nr::pDecay] = std::max (0.2f, std::min (4.0f, p[nr::pDecay] * roomTime)); room.setParams (p); room.process (L, R, n);
        }
        for (int i = 0; i < n; ++i) { L[i] = std::tanh (L[i]); R[i] = std::tanh (R[i]); }
    }
    bool roomOn = true;
    std::vector<float> gb[5][2];
    Bq eq[5][3][2]; bool busInit = false; Svf ohLp; std::vector<float> ohBuf; int ohPos = 0; float envG = 0, envP = 0, atkG = 0.01f, relG = 0.0002f, atkP = 0.05f, relP = 0.0003f;
    void initBus ()
    {
        busInit = true; ohBuf.assign (4096, 0.0f); ohPos = 0; ohLp.set (fs, 6500.0, 0.7);
        for (int c = 0; c < 2; ++c)
        {
            eq[0][0][c].peak (fs, 62.0, 0.9, 2.5); eq[0][1][c].peak (fs, 380.0, 1.1, -5.0); eq[0][2][c].peak (fs, 4200.0, 0.8, 2.5);
            eq[1][0][c].peak (fs, 200.0, 1.0, 2.0); eq[1][1][c].peak (fs, 560.0, 1.0, -2.0); eq[1][2][c].peak (fs, 5200.0, 0.8, 2.5);
            eq[2][0][c].peak (fs, 110.0, 1.0, 2.0); eq[2][1][c].peak (fs, 450.0, 1.0, -3.0); eq[2][2][c].peak (fs, 4500.0, 0.8, 1.5);
            eq[3][0][c].hp (fs, 300.0, 0.7); eq[3][1][c].peak (fs, 9000.0, 0.7, 1.0);
            eq[4][0][c].hp (fs, 280.0, 0.7); eq[4][1][c].peak (fs, 9500.0, 0.7, 1.0);
        }
        atkG = (float) (1.0 - std::exp (-1.0 / (fs * 0.006))); relG = (float) (1.0 - std::exp (-1.0 / (fs * 0.14))); atkP = (float) (1.0 - std::exp (-1.0 / (fs * 0.001))); relP = (float) (1.0 - std::exp (-1.0 / (fs * 0.09)));
    }
    bool anyActive() const { for (auto& v : voices) if (v.active) return true; return false; }
    void reset() { for (auto& v : voices) v.active = false; room.reset(); }
    nr::RoomDSP room;
private:
    double fs = 44100.0; int kit = 0; Voice voices[kMaxVoices]; int counter = 0; uint32_t rngS = 12345; bool roomDirty = false;
    std::array<std::shared_ptr<Bank>, 8> bankCache; std::vector<float> bufL, bufR;
};
} // namespace nd
