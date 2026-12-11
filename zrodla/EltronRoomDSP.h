// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRON 100 - poglos pomieszczenia dla automatu perkusyjnego (bez zaleznosci od JUCE; sama biblioteka standardowa).
//
// Trzy typy:
//  0 POKOJ  - model fizyczny prostopadloscianu: metoda zrodel pozornych (Allen-Berkley) liczy wczesne odbicia z wymiarow, polozenia zrodla i
//             pary mikrofonow oraz z wspolczynnikow pochlaniania scian (2 pasma), ogon = siec opoznien ze sprzezeniem zwrotnym (FDN, 8 linii,
//             macierz Householdera) z czasem pogloszu RT60 liczonym wzorem Eyringa w 4 pasmach (125 Hz, 500 Hz, 2 kHz, 8 kHz) + pochlanianie powietrza.
//             Poziom ogona wynika z odleglosci krytycznej (stosunek energii pola rozproszonego do dzwieku bezposredniego).
//  1 PLYTA  - gesta siec opoznien o krotkich liniach, jasna, bez wczesnych odbic (charakter pogloszu plytowego).
//  2 SPREZYNA - petla z kaskada filtrow wszechprzepustowych (dyspersja = "kapanie") i opoznieniem, dwa rozne sprezyny L/R.
// Dodatkowo: pre-delay, modulacja linii (chorus pogloszu), filtry gorno/dolnoprzepustowe toru mokrego, szerokosc, brama (gated reverb, lata 80).
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstring>
#include <cstdint>

namespace nr
{
enum { pType, pW, pL, pH, pFloor, pCeil, pWall, pSrcX, pSrcY, pMicD, pMicSp, pSrcW, pPre, pDecay, pEr, pTail, pDamp, pMod, pLow, pHigh, pGate, pHold, pRel, pMix, pWidth, pCount };

enum { kNumMats = 10 };
static const char* const kMatNames[kNumMats] = { "Beton / cegła", "Kafelki / marmur", "Szkło", "Parkiet (drewno)", "Boazeria drewniana", "Gips-karton",
                                                 "Wykładzina", "Panele akustyczne (pianka 50 mm)", "Ciężkie kotary", "Widownia / fotele" };
// wspolczynniki pochlaniania alfa w pasmach 125 Hz, 500 Hz, 2 kHz, 8 kHz (typowe wartosci z tablic akustyki budowlanej)
static const float kAbs[kNumMats][4] = {
    { 0.01f, 0.02f, 0.02f, 0.03f }, { 0.01f, 0.01f, 0.02f, 0.02f }, { 0.18f, 0.06f, 0.03f, 0.02f }, { 0.04f, 0.07f, 0.06f, 0.07f }, { 0.28f, 0.12f, 0.09f, 0.09f },
    { 0.29f, 0.10f, 0.05f, 0.06f }, { 0.05f, 0.30f, 0.70f, 0.70f }, { 0.20f, 0.85f, 0.95f, 0.95f }, { 0.10f, 0.55f, 0.70f, 0.65f }, { 0.50f, 0.85f, 0.90f, 0.85f } };

struct Info { float V = 0, S = 0, rt[4] { 0, 0, 0, 0 }, crit = 0, mfp = 0, r0 = 1, ratio = 1; };

static const float kAddAbs = 0.03f;          // dodatkowe pochlanianie wyposazenia/drzwi/okien (golszy model dawalby nierealnie dlugie pogloski malych pomieszczen)
static inline float clampf (float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline int matIdx (float v) { return (int) clampf (std::floor (v + 0.5f), 0.0f, (float) (kNumMats - 1)); }

// Geometria zrodla i mikrofonow (wspolrzedne w metrach)
struct Geo { float sx[2], sy[2], sz, mx[2], my[2], mz; };
static inline Geo makeGeo (const float* p)
{
    Geo g {}; const float W = p[pW], L = p[pL], H = p[pH];
    const float cxs = clampf (p[pSrcX], 0.03f, 0.97f) * W, cys = clampf (p[pSrcY], 0.03f, 0.97f) * L, half = p[pSrcW] * 0.5f;
    g.sz = std::min (1.2f, H * 0.45f); g.mz = std::min (1.5f, H * 0.55f);
    for (int c = 0; c < 2; ++c) { g.sx[c] = clampf (cxs + (c == 0 ? -half : half), 0.15f, std::max (0.2f, W - 0.15f)); g.sy[c] = clampf (cys, 0.15f, std::max (0.2f, L - 0.15f)); }
    float dx = W * 0.5f - cxs, dy = L * 0.5f - cys; float dl = std::sqrt (dx * dx + dy * dy);
    if (dl < 0.2f) { dx = 0.0f; dy = 1.0f; dl = 1.0f; } dx /= dl; dy /= dl;
    float mcx = cxs + dx * p[pMicD], mcy = cys + dy * p[pMicD];
    // mikrofony musza zmiescic sie w pokoju: jesli kierunek do srodka jest za krotki, odwracamy kierunek
    if (mcx < 0.2f || mcx > W - 0.2f || mcy < 0.2f || mcy > L - 0.2f) { mcx = clampf (mcx, 0.25f, std::max (0.3f, W - 0.25f)); mcy = clampf (mcy, 0.25f, std::max (0.3f, L - 0.25f)); }
    const float px = -dy, py = dx, hs = p[pMicSp] * 0.5f;
    for (int c = 0; c < 2; ++c) { const float s = c == 0 ? -hs : hs; g.mx[c] = clampf (mcx + px * s, 0.15f, std::max (0.2f, W - 0.15f)); g.my[c] = clampf (mcy + py * s, 0.15f, std::max (0.2f, L - 0.15f)); }
    return g;
}

static inline void roomInfo (const float* p, Info& o)
{
    static const float mAir[4] = { 0.0f, 0.0005f, 0.0029f, 0.030f };            // pochlanianie powietrza [1/m]
    const int type = (int) clampf (std::floor (p[pType] + 0.5f), 0.0f, 2.0f);
    const float decay = p[pDecay], damp = p[pDamp];
    if (type == 0)
    {
        const float W = p[pW], L = p[pL], H = p[pH]; o.V = W * L * H; const float Sf = W * L, Sw = 2.0f * (W + L) * H; o.S = 2.0f * Sf + Sw;
        const int mf = matIdx (p[pFloor]), mc = matIdx (p[pCeil]), mw = matIdx (p[pWall]);
        float Aeff[4];
        for (int b = 0; b < 4; ++b)
        {
            const float k = b >= 2 ? damp : 1.0f;
            const float af = clampf (kAbs[mf][b] * k + kAddAbs, 0.0f, 0.98f), ac = clampf (kAbs[mc][b] * k + kAddAbs, 0.0f, 0.98f), aw = clampf (kAbs[mw][b] * k + kAddAbs, 0.0f, 0.98f);
            float abar = (Sf * af + Sf * ac + Sw * aw) / o.S; abar = clampf (abar, 0.002f, 0.97f);
            Aeff[b] = -o.S * std::log (1.0f - abar) + 4.0f * mAir[b] * o.V;
            o.rt[b] = clampf (0.161f * o.V / Aeff[b] * decay, 0.05f, 30.0f);
        }
        o.mfp = 4.0f * o.V / o.S; o.crit = std::sqrt (Aeff[1] / (16.0f * 3.14159265f));
        const Geo g = makeGeo (p); float r0 = 0.0f;
        for (int s = 0; s < 2; ++s) for (int m = 0; m < 2; ++m) { const float dx = g.sx[s] - g.mx[m], dy = g.sy[s] - g.my[m], dz = g.sz - g.mz; r0 += std::sqrt (dx * dx + dy * dy + dz * dz) * 0.25f; }
        o.r0 = std::max (0.2f, r0); o.ratio = 16.0f * 3.14159265f * o.r0 * o.r0 / Aeff[1];                 // stosunek energii pola rozproszonego do dzwieku bezposredniego
    }
    else
    {
        const float base = type == 1 ? 2.2f : 2.4f; static const float sc[2][4] = { { 1.0f, 1.0f, 0.95f, 0.75f }, { 1.2f, 1.0f, 0.6f, 0.25f } };
        for (int b = 0; b < 4; ++b) o.rt[b] = clampf (base * decay * sc[type - 1][b] / (b >= 2 ? damp : 1.0f), 0.05f, 30.0f);
        o.V = 0; o.S = 0; o.mfp = 0; o.crit = 0; o.r0 = 1; o.ratio = 1;
    }
}

class RoomDSP
{
public:
    static constexpr int kChunk = 512;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        const int erLen = pow2 ((int) (fs * 0.80)); erMask = erLen - 1;
        for (int c = 0; c < 2; ++c) for (int b = 0; b < 2; ++b) { erBuf[c][b].assign ((size_t) erLen, 0.0f); }
        const int preLen = pow2 ((int) (fs * 0.6)); preMask = preLen - 1; pre.assign ((size_t) preLen, 0.0f);
        const int ll = pow2 ((int) (fs * 0.55) + 64); lineMask = ll - 1; for (auto& l : line) l.assign ((size_t) ll, 0.0f);
        const int sl = pow2 ((int) (fs * 0.2)); for (auto& s : spr) { s.dl.assign ((size_t) sl, 0.0f); s.mask = sl - 1; }
        for (auto& t : taps) { t.assign (kMaxTaps, Tap {}); } cand.reserve (4000);
        static const int apBase[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 4; ++i) { ap[i].len = std::max (8, (int) (apBase[i] * fs / 44100.0)); ap[i].buf.assign ((size_t) ap[i].len, 0.0f); ap[i].w = 0; }
        reset(); dirty = true;
    }
    void reset()
    {
        for (int c = 0; c < 2; ++c) for (int b = 0; b < 2; ++b) std::fill (erBuf[c][b].begin(), erBuf[c][b].end(), 0.0f);
        std::fill (pre.begin(), pre.end(), 0.0f); for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f);
        for (auto& a : ap) { std::fill (a.buf.begin(), a.buf.end(), 0.0f); a.w = 0; }
        for (int i = 0; i < 8; ++i) lpS[i] = lsS[i] = 0.0f;
        for (auto& s : spr) { std::fill (s.dl.begin(), s.dl.end(), 0.0f); std::memset (s.z, 0, sizeof (s.z)); s.fb = s.lp = s.hp = 0.0f; s.w = 0; }
        erW = preW = lineW = 0; xoL[0] = xoL[1] = 0.0f; hpS[0] = hpS[1] = lpS2[0] = lpS2[1] = 0.0f; env = 0.0f; hold = 0; gGain = 1.0f; tailAtk = 0.0f;
    }
    void setParams (const float* p)
    {
        static const int geo[] = { pType, pW, pL, pH, pFloor, pCeil, pWall, pSrcX, pSrcY, pMicD, pMicSp, pSrcW, pPre, pDecay, pEr, pTail, pDamp };
        bool ch = false; for (int i : geo) if (std::abs (cur[i] - p[i]) > 1.0e-6f) ch = true;
        std::memcpy (cur, p, sizeof (float) * pCount); if (ch) dirty = true;
    }
    const Info& info() const { return inf; }

    // wejscie/wyjscie moga byc tymi samymi buforami (przetwarzanie w miejscu)
    void process (float* l, float* r, int n)
    {
        for (int pos = 0; pos < n; pos += kChunk) chunk (l + pos, r + pos, std::min (kChunk, n - pos));
    }

private:
    struct Tap { int d = 1; float gl = 0.0f, gh = 0.0f; };
    struct AP { std::vector<float> buf; int len = 8, w = 0; };
    struct Spring { std::vector<float> dl; int mask = 0, w = 0, len = 1000; float z[40] {}; float a = 0.6f, fb = 0.0f, lp = 0.0f, hp = 0.0f, g = 0.8f, cLp = 0.3f, cHp = 0.02f; int K = 32; };
    static constexpr int kMaxTaps = 200;
    static int pow2 (int v) { int p = 1; while (p < v) p <<= 1; return p; }
    static bool isPrime (int n) { if (n < 2) return false; for (int i = 2; i * i <= n; ++i) if (n % i == 0) return false; return true; }
    static int nearPrime (int n) { if (n < 3) return 3; for (int d = 0; d < 200; ++d) { if (isPrime (n + d)) return n + d; if (n - d > 2 && isPrime (n - d)) return n - d; } return n; }

    void update()
    {
        dirty = false; type = (int) clampf (std::floor (cur[pType] + 0.5f), 0.0f, 2.0f); roomInfo (cur, inf);
        preS = (int) (cur[pPre] * 0.001f * (float) fs);
        // --- wczesne odbicia
        if (type == 0)
        {
            const float W = cur[pW], L = cur[pL], H = cur[pH]; const Geo g = makeGeo (cur);
            const int mf = matIdx (cur[pFloor]), mc = matIdx (cur[pCeil]), mw = matIdx (cur[pWall]);
            float al[3][2];                                     // [powierzchnia][pasmo nizkie/wysokie] -> amplitudowy wspolczynnik odbicia sqrt(1-alfa)
            const int mats[3] = { mf, mc, mw };
            for (int s = 0; s < 3; ++s)
            {
                const float a125 = kAbs[mats[s]][0] + kAddAbs, a500 = kAbs[mats[s]][1] + kAddAbs, a2k = clampf (kAbs[mats[s]][2] * cur[pDamp] + kAddAbs, 0, 0.98f), a8k = clampf (kAbs[mats[s]][3] * cur[pDamp] + kAddAbs, 0, 0.98f);
                al[s][0] = std::sqrt (1.0f - clampf (0.5f * (a125 + a500), 0.0f, 0.98f)); al[s][1] = std::sqrt (1.0f - clampf (0.5f * (a2k + a8k), 0.0f, 0.98f));
            }
            const float maxD = 0.30f * 343.0f; const int N = 3;
            for (int s = 0; s < 2; ++s) for (int m = 0; m < 2; ++m)
            {
                cand.clear();
                const float dx0 = g.sx[s] - g.mx[m], dy0 = g.sy[s] - g.my[m], dz0 = g.sz - g.mz; const float r0 = std::max (0.2f, std::sqrt (dx0 * dx0 + dy0 * dy0 + dz0 * dz0));
                for (int nx = -N; nx <= N; ++nx) for (int px = 0; px < 2; ++px)
                {
                    const float X = (px ? -g.sx[s] : g.sx[s]) + 2.0f * (float) nx * W - g.mx[m]; const int hx0 = std::abs (nx - px), hxW = std::abs (nx);
                    for (int ny = -N; ny <= N; ++ny) for (int py = 0; py < 2; ++py)
                    {
                        const float Y = (py ? -g.sy[s] : g.sy[s]) + 2.0f * (float) ny * L - g.my[m]; const int hy0 = std::abs (ny - py), hyW = std::abs (ny);
                        for (int nz = -N; nz <= N; ++nz) for (int pz = 0; pz < 2; ++pz)
                        {
                            const int hz0 = std::abs (nz - pz), hzH = std::abs (nz); if (hx0 + hxW + hy0 + hyW + hz0 + hzH == 0) continue;            // dzwiek bezposredni jest w torze suchym
                            const float Z = (pz ? -g.sz : g.sz) + 2.0f * (float) nz * H - g.mz; const float r = std::sqrt (X * X + Y * Y + Z * Z);
                            if (r > maxD || r <= r0 * 0.999f) continue;
                            const float nw = (float) (hx0 + hxW + hy0 + hyW) * 0.5f; // liczba odbic od scian bocznych (kazde odbicie: wspolczynnik al[2])
                            const float glo = (r0 / r) * std::pow (al[2][0], (float) (hx0 + hxW + hy0 + hyW)) * std::pow (al[0][0], (float) hz0) * std::pow (al[1][0], (float) hzH);
                            const float ghi = (r0 / r) * std::pow (al[2][1], (float) (hx0 + hxW + hy0 + hyW)) * std::pow (al[0][1], (float) hz0) * std::pow (al[1][1], (float) hzH);
                            (void) nw;
                            if (glo < 0.004f && ghi < 0.004f) continue;
                            Tap t; t.d = std::max (1, (int) ((r - r0) / 343.0f * (float) fs)) + preS; t.gl = glo; t.gh = ghi; cand.push_back (t);
                        }
                    }
                }
                std::sort (cand.begin(), cand.end(), [] (const Tap& a, const Tap& b) { return a.d < b.d; });
                nTaps[s * 2 + m] = std::min ((int) cand.size(), kMaxTaps);
                for (int i = 0; i < nTaps[s * 2 + m]; ++i) taps[s * 2 + m][(size_t) i] = cand[(size_t) i];
            }
        }
        else for (int i = 0; i < 4; ++i) nTaps[i] = 0;
        // --- siec opoznien (ogon)
        static const float roomR[8] = { 0.61f, 0.71f, 0.83f, 0.93f, 1.07f, 1.19f, 1.33f, 1.47f };
        static const float plateMs[8] = { 2.9f, 3.7f, 5.3f, 6.7f, 8.3f, 10.1f, 12.7f, 15.3f };
        float sumD = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            int d = type == 0 ? (int) (roomR[i] * (inf.mfp / 343.0f) * (float) fs) : (int) (plateMs[i] * 0.001f * (float) fs);
            d = nearPrime (std::max (type == 0 ? 90 : 60, d)); d = std::min (d, lineMask - 40); len[i] = d; sumD += (float) d;
        }
        const float c4 = std::cos (2.0f * 3.14159265f * 4000.0f / (float) fs), pl = std::exp (-2.0f * 3.14159265f * 300.0f / (float) fs);
        const float rtLF = inf.rt[0], rtM = inf.rt[1], rtHF = std::sqrt (inf.rt[2] * inf.rt[3]);
        for (int i = 0; i < 8; ++i)
        {
            const float D = (float) len[i] / (float) fs;
            gm[i] = std::pow (10.0f, -3.0f * D / rtM);
            kls[i] = std::pow (10.0f, -3.0f * D / rtLF) / gm[i] - 1.0f; plS[i] = pl;
            float r = std::pow (10.0f, -3.0f * D * (1.0f / rtHF - 1.0f / rtM)); r = clampf (r, 0.02f, 1.0f);
            if (r > 0.9995f) pHF[i] = 0.0f;
            else { const float a = 1.0f - r * r, b = -2.0f + 2.0f * r * r * c4; pHF[i] = clampf ((-b - std::sqrt (std::max (0.0f, b * b - 4.0f * a * a))) / (2.0f * a), 0.0f, 0.995f); }
        }
        // poziom ogona: energia odpowiedzi impulsowej FDN ~ RT*fs / (13.8 * suma opoznien); celem jest stosunek energii pola rozproszonego do bezposredniego
        const float Eir = inf.rt[1] * (float) fs / (13.8f * sumD);
        const float target = type == 0 ? clampf (inf.ratio * 0.6f, 0.02f, 20.0f) : 1.0f;
        tailGain = std::sqrt (target / std::max (1.0e-9f, Eir)) * (type == 0 ? 1.0f : 1.2f);
        wetPow = target * (type == 0 ? 1.0f : 1.44f);                                                   // moc pola rozproszonego wzgledem dzwieku bezposredniego (do wyrownania glosnosci)
        tailPre = preS + (type == 0 ? (int) (0.5f * std::sqrt (std::max (1.0f, inf.V)) * 0.001f * (float) fs) : 0);
        for (int i = 0; i < 8; ++i) { dph[i] = 2.0f * 3.14159265f * (0.23f + 0.11f * (float) i) / (float) fs; }
        // --- sprezyny
        if (type == 2)
        {
            static const float ms[2] = { 31.3f, 37.7f };
            for (int c = 0; c < 2; ++c)
            {
                auto& s = spr[c]; s.len = std::max (16, (int) (ms[c] * 0.001f * (float) fs)); s.K = 32; s.a = 0.62f;
                const float Dtot = (float) s.len + (float) s.K * (1.0f + s.a) / (1.0f - s.a) * 0.6f;
                s.g = std::pow (10.0f, -3.0f * Dtot * 0.64f / ((float) fs * inf.rt[1])); s.cLp = 1.0f - std::exp (-2.0f * 3.14159265f * 3800.0f / (float) fs); s.cHp = 1.0f - std::exp (-2.0f * 3.14159265f * 130.0f / (float) fs);
            }
            const float Eir2 = inf.rt[1] * (float) fs / (13.8f * (float) spr[0].len); springGain = std::sqrt (4.5f / std::max (1.0e-9f, Eir2));
        }
        // --- filtry toru mokrego
        cHp = 1.0f - std::exp (-2.0f * 3.14159265f * clampf (cur[pLow], 20.0f, 1000.0f) / (float) fs); cLp = 1.0f - std::exp (-2.0f * 3.14159265f * clampf (cur[pHigh], 1000.0f, 20000.0f) / (float) fs);
        xo = 1.0f - std::exp (-2.0f * 3.14159265f * 1200.0f / (float) fs);
    }

    void chunk (float* inL, float* inR, int n)
    {
        if (dirty) update();
        float wetL[kChunk], wetR[kChunk], erL[kChunk], erR[kChunk];
        std::fill (erL, erL + n, 0.0f); std::fill (erR, erR + n, 0.0f);
        const float* in[2] = { inL, inR };
        // ---- wczesne odbicia
        if (type == 0)
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i)
            {
                const float x = in[c][i]; xoL[c] += xo * (x - xoL[c]);
                erBuf[c][0][(size_t) ((erW + i) & erMask)] = xoL[c]; erBuf[c][1][(size_t) ((erW + i) & erMask)] = x - xoL[c];
            }
            for (int s = 0; s < 2; ++s) for (int m = 0; m < 2; ++m)
            {
                float* out = m == 0 ? erL : erR; const float* lo = erBuf[s][0].data(); const float* hi = erBuf[s][1].data();
                for (int t = 0; t < nTaps[s * 2 + m]; ++t)
                {
                    const Tap& tp = taps[s * 2 + m][(size_t) t];
                    for (int i = 0; i < n; ++i) { const size_t ix = (size_t) ((erW + i - tp.d) & erMask); out[i] += tp.gl * lo[ix] + tp.gh * hi[ix]; }
                }
            }
            erW = (erW + n) & erMask;
        }
        // ---- ogon
        const float erLvl = cur[pEr], tailLvl = cur[pTail], md = cur[pMod] * 0.0009f * (float) fs;
        for (int i = 0; i < n; ++i)
        {
            const float mono = 0.5f * (inL[i] + inR[i]); float yl = 0.0f, yr = 0.0f;
            if (type == 2)
            {
                yl = springStep (spr[0], inL[i] * 0.5f + mono * 0.5f) * springGain; yr = springStep (spr[1], inR[i] * 0.5f + mono * 0.5f) * springGain;
            }
            else
            {
                pre[(size_t) ((preW + i) & preMask)] = mono; float x = pre[(size_t) ((preW + i - tailPre) & preMask)];
                for (int k = 0; k < 4; ++k) { auto& a = ap[k]; const float d = a.buf[(size_t) a.w]; const float v = x - 0.55f * d; a.buf[(size_t) a.w] = v; x = d + 0.55f * v; if (++a.w >= a.len) a.w = 0; }
                const float xin = x;
                float v[8];
                for (int k = 0; k < 8; ++k)
                {
                    float rd = (float) len[k] + md * std::sin (ph[k]); ph[k] += dph[k]; if (ph[k] > 6.2831853f) ph[k] -= 6.2831853f;
                    rd = std::max (2.0f, rd); const int ri = (int) rd; const float fr = rd - (float) ri;
                    v[k] = line[k][(size_t) ((lineW - ri) & lineMask)] * (1.0f - fr) + line[k][(size_t) ((lineW - ri - 1) & lineMask)] * fr;
                }
                float y[8], sum = 0.0f;
                for (int k = 0; k < 8; ++k)
                {
                    float t = gm[k] * v[k]; lpS[k] = (1.0f - pHF[k]) * t + pHF[k] * lpS[k]; t = lpS[k];
                    lsS[k] = (1.0f - plS[k]) * t + plS[k] * lsS[k]; y[k] = t + kls[k] * lsS[k]; sum += y[k];
                }
                const float h = 0.25f * sum;
                for (int k = 0; k < 8; ++k) line[k][(size_t) (lineW & lineMask)] = y[k] - h + ((k & 1) ? -0.35355f : 0.35355f) * xin;
                lineW = (lineW + 1) & lineMask;
                yl = 0.5f * (v[0] - v[2] + v[4] - v[6]) * tailGain; yr = 0.5f * (v[1] + v[3] - v[5] - v[7]) * tailGain;
            }
            wetL[i] = erL[i] * erLvl + yl * tailLvl; wetR[i] = erR[i] * erLvl + yr * tailLvl;
        }
        preW = (preW + n) & preMask;
        // ---- brama (gated reverb), filtry, szerokosc, mix
        const bool gateOn = cur[pGate] > 0.5f; const float holdS = cur[pHold] * 0.001f * (float) fs, relC = std::exp (-1.0f / (std::max (1.0f, cur[pRel]) * 0.001f * (float) fs));
        const float mixv = clampf (cur[pMix], 0.0f, 1.0f), dryT = mixv <= 0.5f ? 1.0f : 2.0f * (1.0f - mixv), wetT = mixv <= 0.5f ? 2.0f * mixv : 1.0f, wid = cur[pWidth];
        for (int i = 0; i < n; ++i)
        {
            const float dl = inL[i], dr = inR[i];
            if (gateOn)
            {
                const float a = std::abs (0.5f * (dl + dr)); env = a > env ? a : env * 0.9995f;
                if (env > 0.01f) hold = (int) holdS; else if (hold > 0) --hold;
                if (hold > 0) gGain += 0.02f * (1.0f - gGain); else gGain *= relC;
            } else gGain = 1.0f;
            float wl = wetL[i] * gGain, wr = wetR[i] * gGain;
            hpS[0] += cHp * (wl - hpS[0]); wl -= hpS[0]; hpS[1] += cHp * (wr - hpS[1]); wr -= hpS[1];
            lpS2[0] += cLp * (wl - lpS2[0]); wl = lpS2[0]; lpS2[1] += cLp * (wr - lpS2[1]); wr = lpS2[1];
            const float m = 0.5f * (wl + wr), s = 0.5f * (wl - wr) * wid; wl = m + s; wr = m - s;
            dG += 0.002f * (dryT - dG); wG += 0.002f * (wetT - wG);
            const float nrm = 1.0f / std::sqrt (dG * dG + wG * wG * wetPow + 1.0e-6f);                             // stala glosnosc calosci niezaleznie od pokoju i miksu
            inL[i] = (dl * dG + wl * wG) * nrm; inR[i] = (dr * dG + wr * wG) * nrm;
        }
    }
    float springStep (Spring& s, float x)
    {
        float u = x + s.fb;
        for (int k = 0; k < s.K; ++k) { const float yy = -s.a * u + s.z[k]; s.z[k] = u + s.a * yy; u = yy; }
        s.dl[(size_t) (s.w & s.mask)] = u; const float d = s.dl[(size_t) ((s.w - s.len) & s.mask)]; ++s.w;
        s.lp += s.cLp * (d - s.lp); s.hp += s.cHp * (s.lp - s.hp); s.fb = s.g * (s.lp - s.hp);
        return d;
    }

    double fs = 48000.0; float cur[pCount] {}; bool dirty = true; int type = 0; Info inf;
    std::vector<float> erBuf[2][2], pre, line[8]; int erMask = 0, preMask = 0, lineMask = 0, erW = 0, preW = 0, lineW = 0, preS = 0, tailPre = 0;
    std::vector<Tap> taps[4]; std::vector<Tap> cand; int nTaps[4] {};
    AP ap[4]; Spring spr[2]; float springGain = 1.0f;
    int len[8] {}; float gm[8] {}, kls[8] {}, plS[8] {}, pHF[8] {}, lpS[8] {}, lsS[8] {}, ph[8] { 0, 0.8f, 1.6f, 2.4f, 3.2f, 4.0f, 4.8f, 5.6f }, dph[8] {}; float tailGain = 1.0f, tailAtk = 0.0f, wetPow = 1.0f;
    float xo = 0.1f, xoL[2] {}, cHp = 0.01f, cLp = 0.9f, hpS[2] {}, lpS2[2] {}, env = 0.0f, gGain = 1.0f, dG = 1.0f, wG = 0.0f; int hold = 0;
};

// ---- Presety (kolejnosc pol jak w enum). Nazwy opisowe - bez nazw handlowych.
struct Preset { const char* name; float v[pCount]; };
//                         type  W     L     H   flr cei wal  sx   sy   micD  sp   srcW  pre  dec   er   tail damp  mod  low  high  gate hold rel  mix  wid
static const Preset kPresets[] = {
 { "Studio – pokój nagraniowy (live room)",            { 0, 7.5f, 5.5f, 3.4f, 3, 5, 4, 0.5f, 0.30f, 2.5f, 0.6f, 0.6f,  6, 1.0f, 1.0f, 0.9f, 1.0f, 0.10f,  70, 16000, 0,  200, 60, 0.30f, 1.0f } },
 { "Studio – pokój perkusyjny",                        { 0, 6.5f, 5.0f, 4.2f, 3, 5, 4, 0.5f, 0.35f, 3.0f, 1.2f, 0.8f,  8, 1.0f, 1.0f, 1.0f, 1.0f, 0.10f,  70, 15000, 0,  200, 60, 0.35f, 1.0f } },
 { "Studio – regie (control room, martwa)",            { 0, 5.0f, 4.0f, 2.8f, 6, 7, 5, 0.5f, 0.30f, 1.8f, 0.4f, 0.4f,  3, 1.0f, 0.9f, 0.8f, 1.0f, 0.05f,  80, 14000, 0,  200, 60, 0.25f, 1.0f } },
 { "Kabina wokalna (bardzo sucha)",                    { 0, 2.2f, 1.8f, 2.4f, 6, 7, 7, 0.5f, 0.30f, 0.7f, 0.2f, 0.2f,  0, 1.0f, 0.8f, 0.6f, 1.0f, 0.00f,  90, 14000, 0,  200, 60, 0.18f, 1.0f } },
 { "Studio gitarowe lata 80 (pokój + modulacja)",      { 0, 6.5f, 5.0f, 3.0f, 3, 5, 4, 0.5f, 0.30f, 2.2f, 0.5f, 0.5f, 18, 1.15f,1.0f, 1.2f, 0.9f, 0.35f, 110, 12500, 0,  200, 60, 0.30f, 1.2f } },
 { "Gitara lata 80 – gated room (brama)",              { 0, 8.0f, 6.0f, 4.0f, 3, 5, 4, 0.5f, 0.30f, 2.5f, 0.8f, 0.8f,  0, 2.4f, 1.3f, 1.5f, 0.9f, 0.20f, 120, 13000, 1,  220, 40, 0.40f, 1.2f } },
 { "Perkusja lata 80 – gated reverb (brama)",          { 0, 9.0f, 7.0f, 5.0f, 3, 5, 5, 0.5f, 0.30f, 3.5f, 1.4f, 1.0f,  0, 3.2f, 1.2f, 1.8f, 0.8f, 0.25f, 150, 14000, 1,  300, 25, 0.45f, 1.3f } },
 { "Piwnica / goły beton",                              { 0, 4.5f, 3.6f, 2.4f, 0, 0, 0, 0.5f, 0.30f, 1.6f, 0.4f, 0.4f,  0, 1.0f, 1.0f, 1.0f, 1.0f, 0.00f,  80, 14000, 0,  200, 60, 0.30f, 1.0f } },
 { "Sala prób – wyciszona (wykładzina, pianka)",       { 0, 4.5f, 3.6f, 2.4f, 6, 7, 5, 0.5f, 0.30f, 1.6f, 0.4f, 0.4f,  0, 1.0f, 1.0f, 1.0f, 1.0f, 0.00f,  80, 14000, 0,  200, 60, 0.28f, 1.0f } },
 { "Salon z dywanem",                                  { 0, 5.0f, 4.0f, 2.6f, 6, 5, 5, 0.5f, 0.30f, 2.0f, 0.5f, 0.5f,  2, 1.0f, 1.0f, 1.0f, 1.0f, 0.05f,  70, 14000, 0,  200, 60, 0.30f, 1.0f } },
 { "Łazienka (kafelki)",                               { 0, 2.6f, 2.1f, 2.4f, 1, 1, 1, 0.5f, 0.30f, 1.0f, 0.3f, 0.3f,  0, 1.0f, 1.0f, 1.0f, 1.0f, 0.00f, 100, 18000, 0,  200, 60, 0.30f, 1.0f } },
 { "Garaż (beton)",                                    { 0, 6.0f, 5.5f, 2.6f, 0, 0, 0, 0.5f, 0.30f, 3.0f, 0.8f, 0.6f,  4, 1.0f, 1.0f, 1.0f, 1.0f, 0.05f,  80, 15000, 0,  200, 60, 0.30f, 1.0f } },
 { "Stodoła drewniana",                                { 0, 14.0f, 9.0f, 7.0f, 3, 4, 4, 0.5f, 0.30f, 4.5f, 1.5f, 1.2f, 10, 1.0f, 1.0f, 1.0f, 1.0f, 0.10f,  70, 14000, 0,  200, 60, 0.30f, 1.0f } },
 { "Klub / hala koncertowa mała",                      { 0, 20.0f, 14.0f, 6.5f, 0, 5, 0, 0.5f, 0.15f, 8.0f, 2.0f, 2.0f, 15, 1.0f, 1.0f, 1.0f, 1.0f, 0.10f,  80, 13000, 0,  200, 60, 0.28f, 1.0f } },
 { "Sala gimnastyczna",                                { 0, 30.0f, 18.0f, 9.0f, 3, 0, 0, 0.5f, 0.15f, 8.0f, 2.0f, 2.0f, 20, 1.0f, 1.0f, 1.0f, 1.0f, 0.05f,  80, 14000, 0,  200, 60, 0.28f, 1.0f } },
 { "Sala koncertowa",                                  { 0, 38.0f, 22.0f, 16.0f, 9, 5, 4, 0.5f, 0.12f, 10.0f, 3.0f, 3.0f, 25, 1.0f, 1.0f, 1.0f, 1.0f, 0.15f,  60, 12500, 0,  200, 60, 0.30f, 1.2f } },
 { "Katedra",                                          { 0, 62.0f, 26.0f, 32.0f, 9, 1, 1, 0.5f, 0.10f, 12.0f, 3.0f, 3.0f, 40, 1.0f, 1.0f, 1.1f, 1.0f, 0.20f,  50, 10000, 0,  200, 60, 0.30f, 1.4f } },
 { "Tunel / długi korytarz",                           { 0, 3.2f, 40.0f, 3.4f, 0, 0, 0, 0.5f, 0.10f, 4.0f, 0.5f, 0.3f,  0, 1.0f, 1.0f, 1.0f, 1.0f, 0.00f,  80, 12000, 0,  200, 60, 0.30f, 1.0f } },
 { "Płyta – jasna (ok. 2 s)",                          { 1, 6, 5, 3, 3, 5, 4, 0.5f, 0.3f, 2, 0.4f, 0.4f, 12, 1.0f, 0.0f, 1.0f, 1.0f, 0.25f, 100, 17000, 0,  200, 60, 0.28f, 1.3f } },
 { "Płyta – krótka (ok. 0,9 s)",                       { 1, 6, 5, 3, 3, 5, 4, 0.5f, 0.3f, 2, 0.4f, 0.4f,  5, 0.42f,0.0f, 1.0f, 1.0f, 0.25f, 120, 16000, 0,  200, 60, 0.25f, 1.3f } },
 { "Sprężyna – gitarowa",                              { 2, 6, 5, 3, 3, 5, 4, 0.5f, 0.3f, 2, 0.4f, 0.4f,  0, 1.0f, 0.0f, 1.0f, 1.0f, 0.00f, 120,  6500, 0,  200, 60, 0.28f, 1.0f } },
 { "Sucho (wyłączony)",                                { 0, 6.0f, 5.0f, 3.0f, 3, 5, 4, 0.5f, 0.30f, 2.0f, 0.4f, 0.5f,  0, 1.0f, 1.0f, 1.0f, 1.0f, 0.00f,  80, 16000, 0,  200, 60, 0.00f, 1.0f } },
};
static const int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
} // namespace nr
