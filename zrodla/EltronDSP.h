// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRON 100 - silnik dzwieku (wzmacniacz + kolumna z mikrofonami).
// Przedwzmacniacz, stos tonow i stopien mocy ; kolumna jest liczona jako odpowiedz impulsowa
// (IR) z modelu: glosniki + obudowa + mikrofon (typ, pozycja, odleglosc), mieszanie dwoch mikrofonow, rezonans, low/high cut.
#pragma once
#include <string>
#include <juce_dsp/juce_dsp.h>
#include <complex>
#include <vector>
#include <atomic>

#include "EltronFx.h"
namespace elt
{
using namespace juce;

// Zabezpieczenie danych z zewnatrz (projekt, preset): nie-liczba (NaN) albo nieskonczonosc zamienia sie na wartosc domyslna.
inline float safeNum (float v, float def) { return std::isfinite (v) ? v : def; }
struct Biquad                                                    // filtry wg "Audio EQ Cookbook" (RBJ)
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] { 0, 0 }, z2[2] { 0, 0 };
    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2)
    { b0 = (float) (nb0 / na0); b1 = (float) (nb1 / na0); b2 = (float) (nb2 / na0); a1 = (float) (na1 / na0); a2 = (float) (na2 / na0); }
    float process (int ch, float x) { const float y = b0 * x + z1[ch]; z1[ch] = b1 * x - a1 * y + z2[ch]; z2[ch] = b2 * x - a2 * y; return y; }
    void identity() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    static double W (double sr, double f) { return 2.0 * MathConstants<double>::pi * jlimit (10.0, sr * 0.49, f) / sr; }
    void peak (double sr, double f, double db, double q)
    { const double A = std::pow (10.0, db / 40.0), w = W (sr, f), al = std::sin (w) / (2.0 * jmax (0.1, q)), c = std::cos (w);
      set (1.0 + al * A, -2.0 * c, 1.0 - al * A, 1.0 + al / A, -2.0 * c, 1.0 - al / A); }
    void lowShelf (double sr, double f, double db, double q = 0.707)
    { const double A = std::pow (10.0, db / 40.0), w = W (sr, f), al = std::sin (w) / (2.0 * jmax (0.1, q)), c = std::cos (w), sa = 2.0 * std::sqrt (A) * al;
      set (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa), (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa); }
    void highShelf (double sr, double f, double db, double q = 0.707)
    { const double A = std::pow (10.0, db / 40.0), w = W (sr, f), al = std::sin (w) / (2.0 * jmax (0.1, q)), c = std::cos (w), sa = 2.0 * std::sqrt (A) * al;
      set (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa), (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa); }
    void highPass (double sr, double f, double q = 0.707)
    { const double w = W (sr, f), al = std::sin (w) / (2.0 * jmax (0.1, q)), c = std::cos (w); set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
    void notch (double sr, double f, double q)
    { const double w = W (sr, f), al = std::sin (w) / (2.0 * jmax (0.1, q)), c = std::cos (w); set (1.0, -2.0 * c, 1.0, 1.0 + al, -2.0 * c, 1.0 - al); }
    void lowPass (double sr, double f, double q = 0.707)
    { const double w = W (sr, f), al = std::sin (w) / (2.0 * jmax (0.1, q)), c = std::cos (w); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
    double magnitude (double w) const
    {
        const double c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
        const double nr = b0 + b1 * c1 + b2 * c2, ni = -(b1 * s1 + b2 * s2), dr = 1.0 + a1 * c1 + a2 * c2, di = -(a1 * s1 + a2 * s2);
        return std::sqrt ((nr * nr + ni * ni) / jmax (1.0e-30, dr * dr + di * di));
    }
};

//==============================================================================
// Modele wzmacniacza (0-5 klasyczne, 6 = "NOKAUT")
struct AmpModel { const char* name; int stages; float baseGain, bias, midDb, midHz; bool boost; };
static const int kNumModels = 7;
static const AmpModel kAmpModels[kNumModels] = {
    { "Czysty",              1,  3.0f, 1.00f,  0.0f, 500.0f, false },
    { "Przester klasyczny",  2,  7.0f, 0.88f,  1.0f, 700.0f, false },
    { "High gain",           3, 13.0f, 0.80f, -1.0f, 600.0f, true  },
    { "Brutal Death",        4, 20.0f, 0.75f, -3.0f, 500.0f, true  },
    { "Buzzsaw (szwedzka piła)", 3, 18.0f, 0.70f, -4.0f, 650.0f, false },
    { "Eltron 100 (Unitros, tranzystorowy)", 1, 2.5f, 1.00f, 1.0f, 1500.0f, false },
    { "NOKAUT (death, ciasny i mięsisty)", 3, 16.0f, 0.78f, -1.5f, 750.0f, true } };

//==============================================================================
// Kolumny. 0-7 klasyczne, 8-10 kolumny deathmetalowe.
enum FType { fPk, fLS, fHS, fHP, fLP };
struct FSpec { int type; double f, db, q; };
struct CabDef { const char* name; int speakers; double resF; std::vector<FSpec> f; };
static const int kCabNone = 3, kCabIR = 4;
static const std::vector<CabDef>& cabDefs()
{
    static const std::vector<CabDef> d = {
        { "Kolumna 4x12 (ostra, metal)", 4, 120.0, { { fHP, 80, 0, .707 }, { fPk, 120, 4, 1.2 }, { fPk, 420, -2.5, 1.0 }, { fPk, 2600, 3.5, 1.4 }, { fLP, 5600, 0, .707 }, { fLP, 5600, 0, .707 } } },
        { "Kolumna 2x12 (combo)", 2, 150.0, { { fHP, 90, 0, .707 }, { fPk, 150, 3, 1.0 }, { fPk, 800, 1.5, 1.0 }, { fPk, 3000, 2, 1.2 }, { fLP, 6500, 0, .707 }, { fLP, 6500, 0, .707 } } },
        { "Kolumna 1x12 (vintage)", 1, 200.0, { { fHP, 110, 0, .707 }, { fPk, 200, 3, 1.0 }, { fPk, 1200, -2, 1.0 }, { fPk, 3500, 3, 1.2 }, { fLP, 5000, 0, .707 }, { fLP, 5000, 0, .707 } } },
        { "Bez kolumny", 0, 100.0, {} },
        { "Własna IR (plik WAV)", 0, 100.0, {} },
        { "Eltron 60 / Tonsil (estradowa, PRL)", 1, 110.0, { { fHP, 70, 0, .707 }, { fPk, 110, 3, 1.0 }, { fPk, 750, 2, 0.9 }, { fPk, 2600, 3, 1.2 }, { fPk, 7500, 2, 1.5 }, { fLP, 11000, 0, .707 } } },
        { "Kolumna 4x12 ciepła (klasyczny rock, 25 W)", 4, 100.0, { { fHP, 80, 0, .707 }, { fPk, 100, 3, 1.0 }, { fPk, 400, -1, 1.0 }, { fPk, 2000, 2, 1.2 }, { fLP, 4800, 0, .707 }, { fLP, 4800, 0, .707 } } },
        { "Kolumna 4x12 surowa (szeroka, jasna)", 4, 90.0, { { fHP, 70, 0, .707 }, { fPk, 90, 3.5, 1.0 }, { fPk, 500, -3, 1.0 }, { fPk, 3200, 3, 1.2 }, { fPk, 5500, 2, 1.4 }, { fLP, 7500, 0, .707 } } },
        // --- nowe: death metal ---
        { "DEATH 4x12 V30 zamknięta (NOKAUT)", 4, 105.0, { { fHP, 72, 0, 0.9 }, { fHP, 72, 0, 0.6 }, { fPk, 105, 5, 1.4 }, { fPk, 240, 1.5, 0.8 }, { fPk, 480, -3.5, 0.9 },
                                                          { fPk, 1350, 1.5, 1.4 }, { fPk, 2350, 5, 1.6 }, { fPk, 3300, -1.5, 4.0 }, { fPk, 4300, 3.5, 2.2 }, { fPk, 6400, -7, 3.0 },
                                                          { fLP, 6000, 0, 0.8 }, { fLP, 7500, 0, 0.6 }, { fLP, 11000, 0, .707 } } },
        { "Szwedzka 4x12 (Greenback, piła)", 4, 125.0, { { fHP, 85, 0, 0.8 }, { fPk, 125, 3.5, 1.2 }, { fPk, 400, -2, 1.0 }, { fPk, 1100, 2.5, 1.0 }, { fPk, 2300, 3.5, 1.5 },
                                                         { fPk, 3700, -2, 3.0 }, { fPk, 4600, 2, 2.5 }, { fLP, 5200, 0, 0.8 }, { fLP, 6500, 0, .707 } } },
        { "US 4x12 oversized (ciasna, Tampa)", 4, 88.0, { { fHP, 68, 0, 1.0 }, { fHP, 68, 0, 0.55 }, { fPk, 88, 4.5, 1.8 }, { fPk, 350, -2.5, 0.9 }, { fPk, 750, 1.5, 1.0 },
                                                          { fPk, 1800, -1, 3.0 }, { fPk, 3000, 4.5, 1.3 }, { fPk, 5100, 2, 2.5 }, { fPk, 6900, -5, 3.0 }, { fLP, 6400, 0, 0.75 }, { fLP, 9000, 0, .707 } } },
        // --- STAY BRUTAL: ciemna 4x12 z Incantation + uderzenie V30 + ciasny dol kolumny oversized ---
        { "STAY BRUTAL 4x12 (najgrubsza, rzeźnia)", 4, 96.0, { { fHP, 64, 0, 1.0 }, { fHP, 64, 0, 0.6 }, { fPk, 96, 5.5, 1.5 }, { fPk, 190, 2.0, 0.9 }, { fPk, 430, -3.0, 0.9 }, { fPk, 850, 1.5, 1.0 },
                                                               { fPk, 1500, 1.5, 1.4 }, { fPk, 2500, 4.5, 1.5 }, { fPk, 3400, -1.5, 4.0 }, { fPk, 4300, 2.5, 2.2 }, { fPk, 6500, -6, 3.0 },
                                                               { fLP, 5600, 0, 0.8 }, { fLP, 7500, 0, 0.6 }, { fLP, 11000, 0, .707 } } } };
    return d;
}

// Mikrofony: 0 = neutralny (sama krzywa kolumny), dalej "w stylu" znanych mikrofonow (interpretacja, nie pomiar).
struct MicDef { const char* name; std::vector<FSpec> f; };
static const std::vector<MicDef>& micDefs()
{
    static const std::vector<MicDef> d = {
        { "Neutralny (bez barwy mikrofonu)", {} },
        { "Dynamiczny 57 (klasyk, ostry środek)", { { fLS, 180, -1.5, .707 }, { fPk, 2200, 1.0, 1.0 }, { fPk, 5500, 4.0, 1.2 }, { fLP, 14000, 0, .707 } } },
        { "Dynamiczny 421 (pełny, mięsisty)", { { fLS, 160, 1.5, .707 }, { fPk, 320, 1.0, 1.0 }, { fPk, 4000, 2.5, 0.9 }, { fPk, 8000, -2.0, 1.0 }, { fLP, 15000, 0, .707 } } },
        { "Wstęgowy 121 (ciemny, gruby)", { { fLS, 130, 2.5, .707 }, { fPk, 900, 0.5, 0.8 }, { fHS, 3000, -5.0, .707 }, { fLP, 9500, 0, .707 } } },
        { "Pojemnościowy 87 (szeroki, otwarty)", { { fLS, 100, -1.0, .707 }, { fPk, 3000, 1.0, 0.8 }, { fHS, 8000, 2.0, .707 } } } };
    return d;
}

// Ustawienia kolumny (wszystko 0..10 jak galki)
struct CabSettings
{
    int cab = 8, mic1 = 1, mic2 = 2; float mix = 3.5f, pos = 5.0f, dist = 0.0f, thump = 5.0f;
    bool operator== (const CabSettings& o) const
    { return cab == o.cab && mic1 == o.mic1 && mic2 == o.mic2 && mix == o.mix && pos == o.pos && dist == o.dist && thump == o.thump; }
    bool operator!= (const CabSettings& o) const { return ! (*this == o); }
};

static double specMag (const FSpec& s, double sr, double f)
{
    Biquad b;
    switch (s.type) { case fPk: b.peak (sr, s.f, s.db, s.q); break; case fLS: b.lowShelf (sr, s.f, s.db, s.q); break; case fHS: b.highShelf (sr, s.f, s.db, s.q); break;
                      case fHP: b.highPass (sr, s.f, s.q); break; default: b.lowPass (sr, s.f, s.q); break; }
    return b.magnitude (2.0 * MathConstants<double>::pi * jlimit (0.0, sr * 0.5, f) / sr);
}
static double chainMag (const std::vector<FSpec>& v, double sr, double f) { double m = 1.0; for (auto& s : v) m *= specMag (s, sr, f); return m; }

// Barwa mikrofonu w danym punkcie: typ + pozycja (0 = srodek membrany, jasno; 5 = neutralnie; 10 = brzeg, ciemno)
static double micMag (int mic, float pos, double sr, double f)
{
    const auto& md = micDefs(); double m = chainMag (md[(size_t) jlimit (0, (int) md.size() - 1, mic)].f, sr, f);
    const double e = jlimit (-1.0, 1.0, (pos - 5.0) / 5.0);                          // -1 srodek ... +1 brzeg
    if (std::abs (e) > 1.0e-6)
    {
        m *= specMag ({ fPk, 4500, -4.5 * e, 1.0 }, sr, f);                            // srodek = wiecej "ciecia" 3-6 kHz
        m *= specMag ({ fHS, 7000, -4.0 * e, .707 }, sr, f);
        m *= specMag ({ fPk, 250, 1.5 * e, 0.9 }, sr, f);                              // brzeg = troche wiecej dolnego srodka
    }
    return m;
}

// Pelna odpowiedz kolumny (modul) w czestotliwosci f
static double cabMag (const CabSettings& s, double sr, double f)
{
    const auto& cd = cabDefs(); const auto& c = cd[(size_t) jlimit (0, (int) cd.size() - 1, s.cab)];
    double m = chainMag (c.f, sr, f);
    const double mx = jlimit (0.0, 1.0, s.mix / 10.0);
    m *= (1.0 - mx) * micMag (s.mic1, s.pos, sr, f) + mx * micMag (s.mic2, s.pos, sr, f);
    if (std::abs (s.thump - 5.0f) > 1.0e-4f) m *= specMag ({ fPk, c.resF, (s.thump - 5.0) * 1.3, 1.5 }, sr, f);   // rezonans kolumny (+-6.5 dB)
    const double d = jlimit (0.0, 1.0, s.dist / 10.0);
    if (d > 1.0e-6)                                                                     // odleglosc: mniej efektu zblizeniowego, odbicie od podlogi, mniej gory
    {
        m *= specMag ({ fLS, 160, -3.0 * d, .707 }, sr, f) * specMag ({ fHS, 6000, -3.0 * d, .707 }, sr, f);
        const double g = 0.35 * d, tau = (0.4 + 1.6 * d) * 0.001, ph = 2.0 * MathConstants<double>::pi * f * tau;
        m *= std::sqrt (1.0 + g * g + 2.0 * g * std::cos (ph)) / (1.0 + g);
    }
    return m;
}

// Mini-FFT (radix-2), uzywana tylko przy przeliczaniu kolumny (poza watkiem audio)
static void fft (std::vector<std::complex<double>>& a, bool inv)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = 2.0 * MathConstants<double>::pi / (double) len * (inv ? 1.0 : -1.0); const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len) { std::complex<double> w (1.0); for (size_t k = 0; k < len / 2; ++k) { auto u = a[i + k], v = a[i + k + len / 2] * w; a[i + k] = u + v; a[i + k + len / 2] = u - v; w *= wl; } }
    }
    if (inv) for (auto& x : a) x /= (double) n;
}

// Odpowiedz impulsowa kolumny: impuls przepuszczony przez filtry kolumny i mikrofonow (dla mikrofonu
// "Neutralny" wynik jest dokladnie stara kolumna), 2 mikrofony zmiksowane w czasie, odleglosc = odbicie od podlogi (opozniona kopia).
static int cabIRLength (double sr) { int N = 16384; while (N < (int) (16384.0 * sr / 48000.0)) N *= 2; return N / 8; }       // ~43 ms
static void runSpecs (std::vector<float>& x, const std::vector<FSpec>& v, double sr)
{
    for (auto& s : v)
    {
        Biquad b;
        switch (s.type) { case fPk: b.peak (sr, s.f, s.db, s.q); break; case fLS: b.lowShelf (sr, s.f, s.db, s.q); break; case fHS: b.highShelf (sr, s.f, s.db, s.q); break;
                          case fHP: b.highPass (sr, s.f, s.q); break; default: b.lowPass (sr, s.f, s.q); break; }
        for (auto& v2 : x) v2 = b.process (0, v2);
    }
}
static std::vector<float> buildCabIR (const CabSettings& s, double sr)
{
    const int L = cabIRLength (sr);
    const auto& cd = cabDefs(); const auto& c = cd[(size_t) jlimit (0, (int) cd.size() - 1, s.cab)];
    std::vector<float> base ((size_t) L, 0.0f); base[0] = 1.0f;
    runSpecs (base, c.f, sr);
    if (std::abs (s.thump - 5.0f) > 1.0e-4f) runSpecs (base, { { fPk, c.resF, (s.thump - 5.0) * 1.3, 1.5 } }, sr);
    auto micIR = [&] (int mic)
    {
        auto h = base; const auto& md = micDefs(); runSpecs (h, md[(size_t) jlimit (0, (int) md.size() - 1, mic)].f, sr);
        const double e = jlimit (-1.0, 1.0, (s.pos - 5.0) / 5.0);
        if (std::abs (e) > 1.0e-6) runSpecs (h, { { fPk, 4500, -4.5 * e, 1.0 }, { fHS, 7000, -4.0 * e, .707 }, { fPk, 250, 1.5 * e, 0.9 } }, sr);
        return h;
    };
    const float mx = jlimit (0.0f, 1.0f, s.mix / 10.0f);
    std::vector<float> h;
    if (mx <= 0.0f) h = micIR (s.mic1); else if (mx >= 1.0f) h = micIR (s.mic2);
    else { h = micIR (s.mic1); const auto h2 = micIR (s.mic2); for (size_t n = 0; n < h.size(); ++n) h[n] = (1.0f - mx) * h[n] + mx * h2[n]; }
    const double d = jlimit (0.0, 1.0, s.dist / 10.0);
    if (d > 1.0e-6)
    {
        runSpecs (h, { { fLS, 160, -3.0 * d, .707 }, { fHS, 6000, -3.0 * d, .707 } }, sr);
        const float g = (float) (0.35 * d); const int D = jmax (1, (int) std::lround ((0.4 + 1.6 * d) * 0.001 * sr));
        for (int n = L - 1; n >= 0; --n) h[(size_t) n] = (h[(size_t) n] + (n >= D ? g * h[(size_t) (n - D)] : 0.0f)) / (1.0f + g);
    }
    const int fade = L / 4;
    for (int n = L - fade; n < L; ++n) h[(size_t) n] *= (float) (0.5 * (1.0 + std::cos (MathConstants<double>::pi * (double) (n - (L - fade)) / fade)));
    return h;
}
// Charakterystyka kolumny do rysowania (dB w podanych czestotliwosciach), liczona z tej samej IR co dzwiek
static std::vector<double> cabCurveDb (const CabSettings& s, const std::vector<double>& freqs, double sr = 48000.0)
{
    const auto h = buildCabIR (s, sr); const int N = 16384; std::vector<std::complex<double>> a ((size_t) N);
    for (size_t i = 0; i < h.size() && i < (size_t) N; ++i) a[i] = h[i];
    fft (a, false); std::vector<double> out;
    for (double f : freqs) { const double k = jlimit (0.0, N / 2.0 - 1.0, f * N / sr); const int k0 = (int) k; const double t = k - k0;
                             out.push_back (20.0 * std::log10 (jmax (1.0e-6, (1.0 - t) * std::abs (a[(size_t) k0]) + t * std::abs (a[(size_t) k0 + 1])))); }
    return out;
}

//==============================================================================
// Bramka szumow "na zly sprzet" (okno "Bramka szumow"): prog, glebokosc redukcji, atak, podtrzymanie, zanikanie, histereza,
// filtr detektora, filtr przydzwieku sieci 50/60 Hz (z harmonicznymi), odszumianie gory (gorne pasmo przymyka sie, gdy dzwiek wygasa), nauka szumu.
// Ustawienia domyslne = dotychczasowa bramka wzmacniacza (te same brzmienia presetow).
class GateSettings
{
public:
    std::atomic<float> rangeDb { -90.0f }, attackMs { 0.8f }, holdMs { 40.0f }, releaseMs { 45.0f }, hystDb { 4.0f }, scHp { 110.0f }, denoise { 0.0f }; std::atomic<int> hum { 0 }, version { 1 };
    std::atomic<float> meterIn { -100.0f }, meterGr { 0.0f }, learnedDb { -100.0f }; std::atomic<bool> isOpen { true }; std::atomic<int> learnLeft { 0 }, learnDone { 0 };     // podglad dla okna + nauka szumu
    void resetAll() { rangeDb = -90.0f; attackMs = 0.8f; holdMs = 40.0f; releaseMs = 45.0f; hystDb = 4.0f; scHp = 110.0f; denoise = 0.0f; hum = 0; ++version; }
    void set (float range, float atk, float hold, float rel, float hyst, float hp, float den, int hm)
    { rangeDb = jlimit (-90.0f, 0.0f, safeNum (range, -90.0f)); attackMs = jlimit (0.1f, 50.0f, safeNum (atk, 0.8f)); holdMs = jlimit (0.0f, 500.0f, safeNum (hold, 40.0f)); releaseMs = jlimit (5.0f, 2000.0f, safeNum (rel, 45.0f)); hystDb = jlimit (0.0f, 12.0f, safeNum (hyst, 4.0f));
      scHp = jlimit (20.0f, 500.0f, safeNum (hp, 110.0f)); denoise = jlimit (0.0f, 10.0f, safeNum (den, 0.0f)); hum = jlimit (0, 2, hm); ++version; }
    bool isDefault() const { return rangeDb.load() <= -89.5f && std::abs (attackMs.load() - 0.8f) < 0.01f && std::abs (holdMs.load() - 40.0f) < 0.01f && std::abs (releaseMs.load() - 45.0f) < 0.01f && std::abs (hystDb.load() - 4.0f) < 0.01f && std::abs (scHp.load() - 110.0f) < 0.01f && denoise.load() < 0.01f && hum.load() == 0; }
    String toString() const { return "1|" + String (rangeDb.load(), 1) + "|" + String (attackMs.load(), 2) + "|" + String (holdMs.load(), 1) + "|" + String (releaseMs.load(), 1) + "|" + String (hystDb.load(), 1) + "|" + String (scHp.load(), 1) + "|" + String (denoise.load(), 1) + "|" + String (hum.load()); }
    void fromString (const String& t)
    {
        const auto p = StringArray::fromTokens (eltfx::cleanSettingsText (t), "|", ""); if (p.size() < 9) { resetAll(); return; }
        set (p[1].getFloatValue(), p[2].getFloatValue(), p[3].getFloatValue(), p[4].getFloatValue(), p[5].getFloatValue(), p[6].getFloatValue(), p[7].getFloatValue(), p[8].getIntValue());
    }
    std::atomic<float> liveSr { 48000.0f };
    void startLearn (double seconds) { learnDone = 0; learnLeft = (int) (seconds * liveSr.load()); }
    static float knobToDb (float knob) { return -80.0f + 5.0f * knob; }                   // galka BRAMKA 0-10 -> prog w dB
    static float dbToKnob (float db) { return jlimit (0.0f, 10.0f, (db + 80.0f) / 5.0f); }
};
class NoiseGate
{
public:
    void prepare (double sr) { sampleRate = sr; seen = -1; reset(); }
    void reset() { env = 0; g = 1; open = true; holdCnt = 0; dn = 0; dn2 = 0; dnA = 1; tick = 0; det.reset(); for (auto& f : notch) f.reset(); learnMax = 0; pkIn = 0; }
    // x: sygnal mono (w miejscu). thrDb: prog; thrDb <= -79,9 = bramka wylaczona (galka na 0). slow: mnoznik czasow (bas = 2)
    void process (float* x, int n, float thrDb, GateSettings& s, float slow = 1.0f)
    {
        const int v = s.version.load(); s.liveSr.store ((float) sampleRate, std::memory_order_relaxed);
        if (v != seen || slow != seenSlow)
        {
            seen = v; seenSlow = slow; const float sr = (float) sampleRate;
            det.highPass (sampleRate, s.scHp.load()); hum = s.hum.load(); const double f0 = hum == 2 ? 60.0 : 50.0;
            for (int h = 0; h < kHumN; ++h) notch[h].notch (sampleRate, f0 * (h + 1), 12.0 + 6.0 * h);
            atk = 1.0f - std::exp (-1.0f / (0.001f * s.attackMs.load() * sr)); rel = 1.0f - std::exp (-1.0f / (0.001f * s.releaseMs.load() * slow * sr));
            holdN = (int) (0.001f * s.holdMs.load() * slow * sr); floorG = s.rangeDb.load() <= -89.5f ? 0.0f : Decibels::decibelsToGain (s.rangeDb.load());
            hyst = Decibels::decibelsToGain (-s.hystDb.load()); den = s.denoise.load() * 0.1f; envRel = std::exp (-1.0f / (0.012f * sr));
        }
        const bool off = thrDb <= -79.9f; const float thr = Decibels::decibelsToGain (thrDb), thrClose = thr * hyst; float pk = 0.0f, minG = 1.0f;
        int learn = s.learnLeft.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            float y = x[i];
            if (hum != 0) for (int h = 0; h < kHumN; ++h) y = notch[h].process (0, y);                     // przydzwiek sieci: 50/60 Hz i harmoniczne
            const float a = std::abs (det.process (0, y)); env = a > env ? a : env * envRel; if (a > pk) pk = a;
            if (learn > 0) { if (env > learnMax) learnMax = env; if (--learn == 0) { s.learnedDb = Decibels::gainToDecibels (learnMax, -100.0f); learnMax = 0; s.learnDone = 1; } }
            if (env >= thr) { open = true; holdCnt = holdN; } else if (env < thrClose && open) { if (holdCnt > 0) --holdCnt; else open = false; }
            const float target = (open || off) ? 1.0f : floorG; g += (target - g) * (target > g ? atk : rel); if (g < minG) minG = g;
            if (den > 0.001f && ! off)
            {   // odszumianie gory: im blizej progu, tym nizej schodzi filtr (od 20 kHz do ok. 1,2 kHz przy pelnej sile)
                if ((tick++ & 15) == 0) { const float t = jlimit (0.0f, 1.0f, std::log (jmax (1.0e-9f, env) / jmax (1.0e-9f, thr)) / 2.0794f);          // 0 przy progu, 1 gdy 18 dB nad progiem
                                          const float fc = 20000.0f * std::pow (0.06f, den * (1.0f - t)); const float ta = 1.0f - std::exp (-6.2832f * jmin (fc, 0.45f * (float) sampleRate) / (float) sampleRate); dnA += (ta - dnA) * 0.2f; }
                dn += dnA * (y - dn); dn2 += dnA * (dn - dn2); y = dn2;                                       // dwa stopnie = 12 dB/okt
            }
            else dn = dn2 = y;
            x[i] = y * g;
        }
        s.learnLeft.store (learn, std::memory_order_relaxed);
        s.meterIn.store (Decibels::gainToDecibels (pk, -100.0f), std::memory_order_relaxed); s.meterGr.store (Decibels::gainToDecibels (minG, -90.0f), std::memory_order_relaxed); s.isOpen.store (open || off, std::memory_order_relaxed);
    }
private:
    static constexpr int kHumN = 5;
    double sampleRate = 48000.0; int seen = -1, hum = 0, holdN = 1920, holdCnt = 0, tick = 0; float seenSlow = 1.0f; Biquad det, notch[kHumN];
    float env = 0, g = 1, atk = 0.02f, rel = 0.001f, floorG = 0, hyst = 0.63f, den = 0, envRel = 0.99f, dn = 0, dn2 = 0, dnA = 1, learnMax = 0, pkIn = 0; bool open = true;
};

//==============================================================================
// Splot (konwolucja) bez opoznienia, liczony od razu (bez watku w tle): pierwsze 64 probki IR wprost, reszta blokami FFT.
// Dzieki temu kolumna dziala od pierwszej probki - takze przy eksporcie i efektach na fragmencie.
struct PartConv
{
    static constexpr int P = 64, F = 2 * P, NB = P + 1;
    void prepare (int maxTaps)
    {
        maxK = jmax (1, (maxTaps + P - 1) / P);
        fdl.assign ((size_t) (maxK * NB), {}); H.assign ((size_t) (maxK * NB), {}); head.assign ((size_t) P, 0.0f);
        hist.assign ((size_t) (2 * P), 0.0f); inBlk.assign ((size_t) P, 0.0f); tail.assign ((size_t) P, 0.0f); over.assign ((size_t) P, 0.0f);
        work.assign ((size_t) (2 * F), 0.0f); acc.assign ((size_t) NB, {}); K = 0; hp = 0; bp = 0; fp = 0;
    }
    // wolac poza watkiem audio
    void setIR (const std::vector<float>& h)
    {
        const int k = jlimit (0, maxK, ((int) h.size() + P - 1) / P);
        std::vector<float> nh ((size_t) P, 0.0f); std::vector<std::complex<float>> nH ((size_t) (maxK * NB));
        for (int i = 0; i < jmin (P, (int) h.size()); ++i) nh[(size_t) i] = h[(size_t) i];
        std::vector<float> w ((size_t) (2 * F));
        for (int j = 1; j < k; ++j)
        {
            std::fill (w.begin(), w.end(), 0.0f);
            for (int i = 0; i < P && j * P + i < (int) h.size(); ++i) w[(size_t) i] = h[(size_t) (j * P + i)];
            fft.performRealOnlyForwardTransform (w.data(), true);
            for (int b = 0; b < NB; ++b) nH[(size_t) (j * NB + b)] = { w[(size_t) (2 * b)], w[(size_t) (2 * b + 1)] };
        }
        const SpinLock::ScopedLockType sl (lock); head.swap (nh); H.swap (nH); K = k;
    }
    void clearState() { const SpinLock::ScopedLockType sl (lock); std::fill (hist.begin(), hist.end(), 0.0f); std::fill (inBlk.begin(), inBlk.end(), 0.0f); std::fill (tail.begin(), tail.end(), 0.0f); std::fill (over.begin(), over.end(), 0.0f); std::fill (fdl.begin(), fdl.end(), std::complex<float>()); }
    void clearIR() { const SpinLock::ScopedLockType sl (lock); K = 0; std::fill (head.begin(), head.end(), 0.0f); }
    void process (float* x, int n)
    {
        const SpinLock::ScopedLockType sl (lock);
        for (int i = 0; i < n; ++i)
        {
            const float in = x[i];
            hp = (hp + P - 1) % P; hist[(size_t) hp] = hist[(size_t) (hp + P)] = in;
            float y = 0.0f; const float* hs = hist.data() + hp; for (int k = 0; k < P; ++k) y += head[(size_t) k] * hs[k];
            x[i] = y + tail[(size_t) bp];
            inBlk[(size_t) bp] = in;
            if (++bp == P) { bp = 0; blockDone(); }
        }
    }
private:
    void blockDone()
    {
        std::fill (work.begin(), work.end(), 0.0f); std::copy (inBlk.begin(), inBlk.end(), work.begin());
        fft.performRealOnlyForwardTransform (work.data(), true);
        fp = (fp + 1) % maxK; auto* X = fdl.data() + fp * NB;
        for (int b = 0; b < NB; ++b) X[b] = { work[(size_t) (2 * b)], work[(size_t) (2 * b + 1)] };
        std::fill (acc.begin(), acc.end(), std::complex<float>());
        for (int j = 1; j < K; ++j)                                                       // X(b+1-j) * H(j)
        {
            const auto* Xj = fdl.data() + ((fp - (j - 1) + maxK) % maxK) * NB; const auto* Hj = H.data() + j * NB;
            for (int b = 0; b < NB; ++b) acc[(size_t) b] += Xj[b] * Hj[b];
        }
        std::fill (work.begin(), work.end(), 0.0f);
        for (int b = 0; b < NB; ++b) { work[(size_t) (2 * b)] = acc[(size_t) b].real(); work[(size_t) (2 * b + 1)] = acc[(size_t) b].imag(); }
        fft.performRealOnlyInverseTransform (work.data());
        for (int i = 0; i < P; ++i) { tail[(size_t) i] = work[(size_t) i] + over[(size_t) i]; over[(size_t) i] = work[(size_t) (P + i)]; }
    }
    dsp::FFT fft { 7 }; SpinLock lock; int maxK = 1, K = 0, hp = 0, bp = 0, fp = 0;
    std::vector<float> head, hist, inBlk, tail, over, work; std::vector<std::complex<float>> fdl, H, acc;
};

//==============================================================================
// Korektor graficzno-parametryczny na wyjsciu (8 pasm, przesuwane myszka w oknie "Korektor i analizator") + podglad widma.
enum EqType { eqPeak = 0, eqLowShelf = 1, eqHighShelf = 2 };
static const int kEqBands = 8;
struct EqBandDef { int type; float freq; };
static const EqBandDef kEqDefaults[kEqBands] = { { eqLowShelf, 90.0f }, { eqPeak, 180.0f }, { eqPeak, 400.0f }, { eqPeak, 800.0f }, { eqPeak, 1600.0f }, { eqPeak, 3200.0f }, { eqPeak, 6000.0f }, { eqHighShelf, 9000.0f } };
class PostEq
{
public:
    struct Band { std::atomic<int> type { 0 }; std::atomic<float> freq { 1000.0f }, gain { 0.0f }, q { 1.0f }; std::atomic<bool> on { true }; };
    Band band[kEqBands]; std::atomic<bool> enabled { true }; std::atomic<int> version { 1 };
    PostEq() { resetAll(); }
    void resetBand (int i) { auto& b = band[i]; b.type = kEqDefaults[i].type; b.freq = kEqDefaults[i].freq; b.gain = 0.0f; b.q = kEqDefaults[i].type == eqPeak ? 1.0f : 0.707f; b.on = true; ++version; }
    void resetAll() { for (int i = 0; i < kEqBands; ++i) resetBand (i); enabled = true; }
    void set (int i, int type, float f, float g, float q, bool on)
    { if (i < 0 || i >= kEqBands) return; auto& b = band[i]; b.type = jlimit (0, 2, type); b.freq = jlimit (20.0f, 20000.0f, safeNum (f, 1000.0f)); b.gain = jlimit (-18.0f, 18.0f, safeNum (g, 0.0f)); b.q = jlimit (0.3f, 8.0f, safeNum (q, 1.0f)); b.on = on; ++version; }
    bool isFlat() const { if (! enabled.load()) return true; for (auto& b : band) if (b.on.load() && std::abs (b.gain.load()) > 0.01f) return false; return true; }
    static void design (Biquad& f, int type, double sr, double fr, double g, double q)
    { if (type == eqLowShelf) f.lowShelf (sr, fr, g, q); else if (type == eqHighShelf) f.highShelf (sr, fr, g, q); else f.peak (sr, fr, g, q); }
    // modul charakterystyki calego korektora (do rysowania krzywej)
    double magnitude (double sr, double f) const
    {
        double m = 1.0; if (! enabled.load()) return m;
        for (auto& b : band) if (b.on.load() && std::abs (b.gain.load()) > 0.01f) { Biquad q; design (q, b.type.load(), sr, b.freq.load(), b.gain.load(), b.q.load()); m *= q.magnitude (2.0 * MathConstants<double>::pi * f / sr); }
        return m;
    }
    void prepare (double sr) { sampleRate = sr; seen = -1; for (auto& f : flt) f.reset(); }
    void clearState() { for (auto& f : flt) f.reset(); }
    void process (float* l, float* r, int n)                                              // watek audio
    {
        const int v = version.load(); const bool en = enabled.load();
        if (v != seen || en != seenEn)
        {
            seen = v; seenEn = en; active = 0;
            for (int i = 0; i < kEqBands; ++i)
            {
                auto& b = band[i]; const bool use = en && b.on.load() && std::abs (b.gain.load()) > 0.01f;
                if (use) { design (flt[i], b.type.load(), sampleRate, b.freq.load(), b.gain.load(), b.q.load()); ++active; } else { flt[i].identity(); }
                used[i] = use;
            }
        }
        if (active == 0) return;
        for (int i = 0; i < kEqBands; ++i) if (used[i]) { auto& f = flt[i]; for (int k = 0; k < n; ++k) l[k] = f.process (0, l[k]); if (r != nullptr) for (int k = 0; k < n; ++k) r[k] = f.process (1, r[k]); }
    }
    // zapis / odczyt do tekstu (stan wtyczki)
    String toString() const
    {
        String s (enabled.load() ? "1" : "0");
        for (auto& b : band) s << "|" << b.type.load() << "," << String (b.freq.load(), 1) << "," << String (b.gain.load(), 2) << "," << String (b.q.load(), 2) << "," << (b.on.load() ? 1 : 0);
        return s;
    }
    void fromString (const String& s)
    {
        resetAll(); const String cs = eltfx::cleanSettingsText (s); if (cs.isEmpty()) return;
        StringArray p; p.addTokens (cs, "|", ""); enabled = p[0].getIntValue() != 0;
        for (int i = 0; i < kEqBands && i + 1 < p.size(); ++i) { StringArray v; v.addTokens (p[i + 1], ",", ""); if (v.size() >= 5) set (i, v[0].getIntValue(), v[1].getFloatValue(), v[2].getFloatValue(), v[3].getFloatValue(), v[4].getIntValue() != 0); }
        ++version;
    }
private:
    double sampleRate = 48000.0; int seen = -1, active = 0; bool seenEn = true, used[kEqBands] {}; Biquad flt[kEqBands];
};
// Bufor kolowy na probki wyjsciowe - okno analizatora czyta z niego ostatnie probki (bez blokad; drobne wyscigi nie szkodza obrazowi).
struct SpectrumTap
{
    static const int kSize = 16384; float buf[kSize] {}; std::atomic<int> wr { 0 }; std::atomic<double> sampleRate { 48000.0 };
    void push (const float* d, int n) { int w = wr.load (std::memory_order_relaxed); for (int i = 0; i < n; ++i) { buf[w] = d[i]; w = (w + 1) & (kSize - 1); } wr.store (w, std::memory_order_relaxed); }
    void latest (float* out, int n) const { int w = (wr.load() - n) & (kSize - 1); for (int i = 0; i < n; ++i) { out[i] = buf[w]; w = (w + 1) & (kSize - 1); } }
};

//==============================================================================
// Silnik: bramka -> tight -> (boost) -> przedwzmacniacz x4 -> stos tonow -> mieso -> stopien mocy -> kolumna (IR) -> low/high cut -> poziom
struct AmpParams { float gain = 6, bass = 5, mid = 5, treble = 5, presence = 5, level = 5, gate = 2, tight = 5, lowCut = 0, highCut = 10; int model = 6, boost = 0; };

static double lowCutHz (float v) { return 20.0 * std::pow (10.0, v / 10.0); }                 // 0 -> 20 Hz, 5 -> 63 Hz, 10 -> 200 Hz
static double highCutHz (float v) { return 20000.0 * std::pow (0.15, (10.0 - v) / 10.0); }    // 10 -> 20 kHz, 5 -> 7.7 kHz, 0 -> 3 kHz

class Engine
{
public:
    AmpParams p; CabSettings cabNow; PostEq eq; GateSettings gateSet; NoiseGate gate; eltfx::Settings pedals; eltfx::Board board; SpectrumTap tapPre, tapPost, tapIn; std::atomic<bool> tunerMute { false };   // tapIn = czysta gitara dla stroika
    // Przedwzmacniacz liczony gesciej (mniej aliasingu): 8x przy 44,1/48 kHz, 4x przy 88,2/96 kHz, 2x przy 176/192 kHz
    // - zawsze co najmniej ~350 kHz w srodku, a przy wysokich czestotliwosciach projektu bez marnowania procesora.
    Engine() : os8 (1, 3, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false), os4 (1, 2, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false),
               os2 (1, 1, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false) {}
    int oversampling() const { return osFactor; }
    int latency() const { return (int) os->getLatencyInSamples(); }
    void prepare (double sr, int maxBlock)
    {
        sampleRate = sr; blockMax = jmax (64, maxBlock);
        eq.prepare (sr); tapPre.sampleRate = sr; tapPost.sampleRate = sr; tapIn.sampleRate = sr;
        if (sr <= 50000.0) { os = &os8; osFactor = 8; } else if (sr <= 100000.0) { os = &os4; osFactor = 4; } else { os = &os2; osFactor = 2; }
        os->initProcessing ((size_t) blockMax); os->reset();
        dsp::ProcessSpec spec { sr, (juce::uint32) blockMax, 2 }; conv.prepare (spec); conv.reset();
        cabConv.prepare (cabIRLength (sr));
        mono.assign ((size_t) blockMax, 0.0f); mono2.assign ((size_t) blockMax, 0.0f);
        lpA = 1.0f - std::exp (-2.0f * MathConstants<float>::pi * 6000.0f / (float) (sr * osFactor)); dcR = 1.0f - 2.0f * MathConstants<float>::pi * 12.2f / (float) (sr * osFactor);
        gainSm = -1.0f; outSm = -1.0f; fadeIn = 0;
        for (int i = 0; i < 4; ++i) dcX[i] = dcY[i] = lp[i] = 0.0f;
        cacheValid = false; sag = 0.0f; mode = 0; pwPrev = 0.0f; gate.prepare (sr); board.prepare (sr);
        for (auto* b : { &tightHp, &boostF, &bassF, &midF, &trebF, &presF, &meatF, &fizzLp, &lcF[0], &lcF[1], &hcF[0], &hcF[1] }) b->reset();
    }
    // Wywolywac poza watkiem audio (watek wiadomosci). Kolumny wbudowane: IR liczona i wstawiana od razu. Wlasna IR: dsp::Convolution, stereo.
    void setCab (const CabSettings& s)
    {
        cabNow = s;
        if (s.cab == kCabNone) { mode = 0; return; }
        if (s.cab == kCabIR) { mode = userIR ? 2 : 0; return; }
        cabConv.setIR (buildCabIR (s, sampleRate)); mode = 1;
    }
    // Plik IR moze przyjsc z cudzego projektu albo presetu, dlatego: tylko zwykly plik dzwiekowy z dysku tego komputera
    // (zadnych adresow sieciowych - samo sprawdzenie takiej sciezki laczy sie z obcym serwerem), nie wiekszy niz 64 MB.
    static bool irPathAllowed (const String& path)
    {
        const String t = path.trim();
        if (t.isEmpty() || t.length() > 1024 || t.startsWith ("\\\\") || t.startsWith ("//") || t.containsChar (0)) return false;
        if (t.startsWithIgnoreCase ("\\\\?\\") || t.startsWithIgnoreCase ("\\\\.\\")) return false;
        if (! File::isAbsolutePath (t)) return false;
        const String ext = t.fromLastOccurrenceOf (".", false, false).toLowerCase();
        return ext == "wav" || ext == "aif" || ext == "aiff" || ext == "flac";
    }
    static bool irFileAllowed (const File& f)
    { return irPathAllowed (f.getFullPathName()) && f.existsAsFile() && f.getSize() > 0 && f.getSize() <= 64 * 1024 * 1024; }
    bool loadUserIR (const File& f)
    {
        if (! irFileAllowed (f)) return false;
        AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
        if (r == nullptr || r->lengthInSamples <= 0 || r->numChannels < 1 || r->numChannels > 8 || ! (r->sampleRate >= 8000.0 && r->sampleRate <= 768000.0)) return false;
        const size_t maxLen = (size_t) (r->sampleRate * 2.0);                                  // odpowiedz kolumny jest krotka; dluzszy plik przycinamy do 2 s, zeby nie zajal procesora
        r.reset();
        conv.loadImpulseResponse (f, dsp::Convolution::Stereo::yes, dsp::Convolution::Trim::yes, maxLen, dsp::Convolution::Normalise::yes);
        userIR = true; if (cabNow.cab == kCabIR) mode = 2; return true;
    }
    bool hasUserIR() const { return userIR; }

    void process (float* l, float* r, int total)
    {
        for (int off = 0; off < total; off += blockMax) processChunk (l + off, r != nullptr ? r + off : nullptr, jmin (blockMax, total - off));
    }
    // Koncowka toru wspolna dla gitary i trybu BAS: widmo -> korektor -> widmo -> wyciszenie stroika -> bezpiecznik
    void postStage (float* l, float* r, int n)
    {
        if (fadeIn > 0) { for (int i = 0; i < n && fadeIn > 0; ++i, --fadeIn) { const float g = 1.0f - (float) fadeIn / (float) fadeLen; l[i] *= g; if (r != nullptr) r[i] *= g; } }   // miekkie wejscie po przelaczeniu
        board.processPost (l, r, n, pedals);                                                  // kostki za wzmacniaczem (chorus, delay, poglos)
        tapPre.push (l, n);                                                                   // widmo przed korektorem
        eq.process (l, r, n);
        board.processLimiter (l, r, n, pedals);                                               // limiter: ostatni w torze
        {   // bezpiecznik: gdyby w torze pojawila sie nie-liczba (NaN), czyscimy stan i gramy dalej zamiast milczec do konca sesji
            float chk = 0.0f; for (int i = 0; i < n; ++i) chk += l[i]; if (r != nullptr) for (int i = 0; i < n; ++i) chk += r[i];
            if (! std::isfinite (chk)) { clearState(); FloatVectorOperations::clear (l, n); if (r != nullptr) FloatVectorOperations::clear (r, n); ++recoveries; }
        }
        tapPost.push (l, n);                                                                  // widmo po korektorze
        if (tunerMute.load (std::memory_order_relaxed)) { FloatVectorOperations::clear (l, n); if (r != nullptr) FloatVectorOperations::clear (r, n); }   // cisza na czas strojenia
        for (int i = 0; i < n; ++i) { l[i] = jlimit (-1.5f, 1.5f, l[i]); if (r != nullptr) r[i] = jlimit (-1.5f, 1.5f, r[i]); }
    }
    void startFade() { fadeLen = jmax (16, (int) (0.012 * sampleRate)); fadeIn = fadeLen; }      // 12 ms narastania (np. po przelaczeniu gitara/bas)
    void clearState()
    {
        for (auto* f : { &meatF, &fizzLp, &tightHp, &boostF, &bassF, &midF, &trebF, &presF, &lcF[0], &lcF[1], &hcF[0], &hcF[1] }) f->reset();
        eq.clearState(); os->reset(); conv.reset(); cabConv.clearState(); sag = 0; pwPrev = 0; gate.reset(); board.reset(); for (int i = 0; i < 4; ++i) dcX[i] = dcY[i] = lp[i] = 0.0f;
    }
    int recoveries = 0;
private:
    void processChunk (float* l, float* r, int n)
    {
        update();
        const auto& m = kAmpModels[jlimit (0, kNumModels - 1, p.model)];
        const bool boostOn = p.boost == 0 ? m.boost : p.boost == 2;
        for (int i = 0; i < n; ++i)
        {
            float x = r != nullptr ? 0.5f * (l[i] + r[i]) : l[i];
            if (! (std::abs (x) <= 8.0f)) x = std::isfinite (x) ? jlimit (-8.0f, 8.0f, x) : 0.0f;      // zabezpieczenie: smieci z hosta (NaN, nieskonczonosc, ogromne wartosci)
            mono2[(size_t) i] = x;
        }
        tapIn.push (mono2.data(), n);                                                         // czysta gitara dla stroika
        gate.process (mono2.data(), n, GateSettings::knobToDb (p.gate), gateSet);             // bramka szumow (okno "Bramka szumow")
        board.processPre (mono2.data(), n, pedals);                                           // kostki przed wzmacniaczem (kompresor, overdrive, pila)
        for (int i = 0; i < n; ++i)
        {
            float x = mono2[(size_t) i];
            x = tightHp.process (0, x); if (boostOn) x = boostF.process (0, x);
            mono[(size_t) i] = x;
        }
        float* ch1[1] = { mono.data() }; dsp::AudioBlock<float> blk (ch1, 1, (size_t) n);
        auto up = os->processSamplesUp (blk); auto* u = up.getChannelPointer (0); const int un = (int) up.getNumSamples();
        {   // galka GAIN wygladzana (bez trzaskow przy krecaniu i automatyce)
            if (gainSm < 0.0f) gainSm = p.gain; const float g0 = gainSm, dg = (p.gain - g0) / (float) jmax (1, un);
            if (std::abs (dg) < 1.0e-9f) for (int i = 0; i < un; ++i) u[i] = preamp (u[i], g0); else for (int i = 0; i < un; ++i) u[i] = preamp (u[i], g0 + dg * (float) (i + 1));
            gainSm = p.gain;
        }
        os->processSamplesDown (blk);
        const bool elt = p.model == 5;
        for (int i = 0; i < n; ++i)
        {
            float y = mono[(size_t) i];
            y = bassF.process (0, y); y = midF.process (0, y); y = trebF.process (0, y); y = presF.process (0, y);
            y = meatF.process (0, y);
            const float aY = std::abs (y); sag += (aY - sag) * (aY > sag ? 0.002f : 0.0004f);
            const float drv = (elt ? 1.6f : 1.15f) / (1.0f + (elt ? 0.15f : 0.45f) * sag);
            if (elt) { const float v = y * drv; y = v / std::pow (1.0f + std::pow (std::abs (v), 6.0f), 1.0f / 6.0f); }
            else
            {   // tanh z wygladzaniem antyaliasingowym (ADAA 1. rzedu): srednia z funkcji pierwotnej ln(cosh) miedzy probkami
                const float v = y * drv, dv = v - pwPrev;
                y = std::abs (dv) < 1.0e-4f ? std::tanh (0.5f * (v + pwPrev)) : (lnCosh (v) - lnCosh (pwPrev)) / dv; pwPrev = v;
            }
            y = fizzLp.process (0, y);
            mono[(size_t) i] = y;
        }
        const int md = mode.load();
        if (md == 1) cabConv.process (mono.data(), n);
        if (md == 2)
        {
            std::copy (mono.begin(), mono.begin() + n, mono2.begin());
            float* ch2[2] = { mono.data(), mono2.data() }; dsp::AudioBlock<float> cbk (ch2, 2, (size_t) n); dsp::ProcessContextReplacing<float> ctx (cbk); conv.process (ctx);
        }
        const float outTarget = Decibels::decibelsToGain ((p.level - 5.0f) * 3.0f - 6.0f); if (outSm < 0.0f) outSm = outTarget;
        const float og0 = outSm, dOg = (outTarget - og0) / (float) n; outSm = outTarget;                     // galka POZIOM wygladzana
        for (int i = 0; i < n; ++i)
        {
            float y = mono[(size_t) i], y2 = md == 2 ? mono2[(size_t) i] : y;
            for (auto& f : lcF) { y = f.process (0, y); if (md == 2) y2 = f.process (1, y2); }
            for (auto& f : hcF) { y = f.process (0, y); if (md == 2) y2 = f.process (1, y2); }
            if (md != 2) y2 = y;
            const float outGain = og0 + dOg * (float) (i + 1);
            l[i] = y * outGain; if (r != nullptr) r[i] = y2 * outGain;
        }
        postStage (l, r, n);
    }
    static float lnCosh (float v) { const float a = std::abs (v); return a + std::log1p (std::exp (-2.0f * a)) - 0.69314718f; }
    float preamp (float x, float gain)
    {
        const auto& m = kAmpModels[jlimit (0, kNumModels - 1, p.model)]; float k = m.baseGain * (0.12f + 0.16f * gain);
        for (int s = 0; s < m.stages; ++s)
        {
            float y = x * k; y = y >= 0.0f ? std::tanh (y) : std::tanh (y * m.bias) / m.bias;
            const float yd = y - dcX[s] + dcR * dcY[s]; dcX[s] = y; dcY[s] = yd;
            lp[s] += lpA * (yd - lp[s]); x = lp[s]; k *= 0.55f;
        }
        return x;
    }
    void update()
    {
        const float cur[11] = { p.gain, p.bass, p.mid, p.treble, p.presence, p.tight, (float) p.model, p.lowCut, p.highCut, 0, 0 };
        if (cacheValid && std::equal (cur, cur + 9, cache)) return;
        std::copy (cur, cur + 9, cache); cacheValid = true; const double sr = sampleRate; const int mi = jlimit (0, kNumModels - 1, p.model); const auto& m = kAmpModels[mi];
        bassF.lowShelf (sr, 100.0, (p.bass - 5.0) * 2.4); midF.peak (sr, m.midHz, (p.mid - 5.0) * 2.4 + m.midDb, 0.9);
        trebF.highShelf (sr, 3200.0, (p.treble - 5.0) * 2.4); presF.highShelf (sr, 6500.0, (p.presence - 5.0) * 2.4, 0.5);
        tightHp.highPass (sr, 60.0 + 18.0 * p.tight); boostF.peak (sr, 800.0, 5.0, 0.9);
        if (mi == 5) { meatF.lowShelf (sr, 100.0, 4.0); fizzLp.lowPass (sr, 12500.0); }
        else if (mi == 6) { meatF.peak (sr, 190.0, 3.5, 0.7); fizzLp.lowPass (sr, 9000.0); }            // NOKAUT: wiecej "miesa" 150-250 Hz, mniej zgrzytu
        else { meatF.peak (sr, 170.0, mi == 0 ? 1.0 : 2.5, 0.8); fizzLp.lowPass (sr, 9500.0); }
        const double lc = lowCutHz (p.lowCut), hc = highCutHz (p.highCut);
        for (auto& f : lcF) { if (lc <= 20.5) f.identity(); else f.highPass (sr, lc, 0.707); }
        for (auto& f : hcF) { if (hc >= 19500.0) f.identity(); else f.lowPass (sr, hc, 0.707); }
    }
    double sampleRate = 48000.0; int blockMax = 2048; bool cacheValid = false; float cache[11] {};
    std::atomic<int> mode { 0 }; bool userIR = false; PartConv cabConv;
    float sag = 0.0f, pwPrev = 0.0f; Biquad meatF, fizzLp; float lpA = 0.1f, dcR = 0.9998f, gainSm = -1.0f, outSm = -1.0f, dcX[4] {}, dcY[4] {}, lp[4] {};
    Biquad tightHp, boostF, bassF, midF, trebF, presF, lcF[2], hcF[2]; std::vector<float> mono, mono2;
    dsp::Oversampling<float> os8, os4, os2; dsp::Oversampling<float>* os = &os8; int osFactor = 8, fadeIn = 0, fadeLen = 512; dsp::Convolution conv;
};
} // namespace elt
