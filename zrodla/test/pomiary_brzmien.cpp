// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltron 100. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// Pomiary brzmien ELTRON 100: glosnosc presetow, pasma, bramka, aliasing.
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include ELT_DSP
#include ELT_PRE
#include <cstdio>
using namespace juce;
static const double SR = 48000.0;
// syntetyczna gitara DI (Karplus-Strong z tlumieniem dloni), strój B
static void pluck (std::vector<float>& out, int start, double f, double dur, float amp, float damp, Random& rnd)
{
    const int N = (int) (SR / f); std::vector<float> d ((size_t) N); for (auto& v : d) v = rnd.nextFloat() * 2 - 1;
    float lp = 0; for (int k = 0; k < 3; ++k) for (auto& v : d) { lp += 0.45f * (v - lp); v = lp; }       // przetwornik: mniej gory
    int idx = 0; float prev = 0; const int n = (int) (dur * SR);
    for (int i = 0; i < n && start + i < (int) out.size(); ++i)
    {
        const float y = d[(size_t) idx]; const float nv = damp * (0.5f * (y + prev)); prev = y; d[(size_t) idx] = nv; idx = (idx + 1) % N;
        out[(size_t) (start + i)] += amp * y * jmin (1.0f, (float) i / 40.0f);
    }
}
static std::vector<float> riff (bool withTail)
{
    std::vector<float> x ((size_t) (SR * 8.0), 0.0f); Random rnd (7);
    const double B = 61.74; double t = 0.2;
    for (int i = 0; i < 16; ++i) { pluck (x, (int) (t * SR), B, 0.11, 0.28f, 0.985f, rnd); pluck (x, (int) (t * SR), B * 1.4983, 0.11, 0.2f, 0.985f, rnd); t += 0.125; }   // palm mute 16-tki
    for (double f : { B, B * 1.189, B * 1.335, B * 0.944 }) { for (double m : { 1.0, 1.4983, 2.0 }) pluck (x, (int) (t * SR), f * m, 0.48, 0.25f, 0.9975f, rnd); t += 0.5; }  // akordy
    for (int i = 0; i < 16; ++i) { pluck (x, (int) (t * SR), B * 4.0 * std::pow (2.0, (i % 5) / 12.0), 0.06, 0.2f, 0.995f, rnd); t += 0.0625; }                                // tremolo wysoko
    Random hum (3); for (size_t i = 0; i < x.size(); ++i) x[i] += 0.0004f * std::sin (2.0 * MathConstants<double>::pi * 50.0 * (double) i / SR) + 0.00025f * (hum.nextFloat() * 2 - 1);  // przydzwiek i szum
    (void) withTail; return x;                                                                                                                           // od ~5.2 s: cisza (test bramki)
}
static void setup (elt::Engine& e, const elt::Preset& p)
{
    e.prepare (SR, 512); auto& a = e.p; a.gain = p.gain; a.bass = p.bass; a.mid = p.mid; a.treble = p.treble; a.presence = p.presence; a.level = p.level; a.gate = p.gate; a.tight = p.tight;
    a.lowCut = p.lowCut; a.highCut = p.highCut; a.model = p.model; a.boost = p.boost;
    elt::CabSettings c; c.cab = p.cab; c.mic1 = p.mic1; c.mic2 = p.mic2; c.mix = p.mix; c.pos = p.pos; c.dist = p.dist; c.thump = p.thump; e.setCab (c);
}
static std::vector<float> run (elt::Engine& e, std::vector<float> x) { for (size_t o = 0; o < x.size(); o += 512) e.process (x.data() + o, nullptr, (int) jmin ((size_t) 512, x.size() - o)); return x; }
static double rmsDb (const float* d, int n) { double s = 0; for (int i = 0; i < n; ++i) s += (double) d[i] * d[i]; return 10.0 * std::log10 (s / n + 1e-20); }
static std::vector<double> spectrum (const float* d, int order)
{
    const int N = 1 << order; dsp::FFT f (order); std::vector<float> w ((size_t) (2 * N), 0.0f);
    for (int i = 0; i < N; ++i) w[(size_t) i] = d[i] * (float) (0.5 - 0.5 * std::cos (2.0 * MathConstants<double>::pi * i / N));
    f.performFrequencyOnlyForwardTransform (w.data()); std::vector<double> m ((size_t) (N / 2)); for (int i = 0; i < N / 2; ++i) m[(size_t) i] = (double) w[(size_t) i] * w[(size_t) i]; return m;
}
int main (int argc, char** argv)
{
    const bool wav = argc > 1; auto x = riff (true);
    std::printf ("%-52s %6s %6s | %5s %5s %5s %5s %5s %5s %5s | %6s %s\n", "preset", "RMS", "peak", "<80", "-250", "-800", "-2k5", "-5k", "-8k", ">8k", "cisza", "bramka");
    const double edges[8] = { 0, 80, 250, 800, 2500, 5000, 8000, 24000 };
    for (int pi = 0; pi < elt::kNumPresets; ++pi)
    {
        elt::Engine e; setup (e, elt::kPresets[pi]); auto y = run (e, x);
        const int a0 = (int) (0.2 * SR), a1 = (int) (5.2 * SR);
        double pk = 0; for (int i = a0; i < a1; ++i) pk = jmax (pk, (double) std::abs (y[(size_t) i]));
        auto sp = spectrum (y.data() + a0, 17); double tot = 0, band[7] {}; const double bw = SR / (1 << 17);
        for (size_t i = 1; i < sp.size(); ++i) { const double f = i * bw; tot += sp[i]; for (int b = 0; b < 7; ++b) if (f >= edges[b] && f < edges[b + 1]) band[b] += sp[i]; }
        // bramka: cisza 6.0-8.0 s; "terkotanie" = ile razy obwiednia przeskoczy prog w ogonie 5.2-6.2 s
        const double sil = rmsDb (y.data() + (int) (6.0 * SR), (int) (2.0 * SR));
        int flips = 0; bool on = true; for (int i = (int) (5.0 * SR); i < (int) (6.5 * SR); i += 48) { const double r = rmsDb (y.data() + i, 48); const bool o2 = r > -60.0; if (o2 != on) { ++flips; on = o2; } }
        std::printf ("%-52.52s %6.1f %6.1f |", elt::kPresets[pi].name, rmsDb (y.data() + a0, a1 - a0), 20 * std::log10 (pk + 1e-9));
        for (int b = 0; b < 7; ++b) std::printf (" %5.1f", 10 * std::log10 (band[b] / tot + 1e-12));
        std::printf (" | %6.1f %d\n", sil, flips);
        if (wav && (pi == 19 || pi == 0 || pi == 5))
        { File f (String (argv[1]) + "/p" + String (pi) + ".wav"); f.deleteFile(); WavAudioFormat wf; std::unique_ptr<AudioFormatWriter> w (wf.createWriterFor (new FileOutputStream (f), SR, 1, 16, {}, 0));
          const float* ch[1] = { y.data() }; w->writeFromFloatArrays (ch, 1, (int) y.size()); }
    }
    // aliasing: sinus przez glowe bez kolumny; energia poza harmonicznymi / energia calosci
    std::printf ("\nALIASING (sinus -14 dBFS, bez kolumny; im nizej tym lepiej)\n");
    for (int model : { 2, 3, 4, 6, 5 }) for (double f0 : { 1244.5, 2637.0, 4186.0 })
    {
        elt::Engine e; elt::Preset p = elt::kPresets[19]; p.model = model; p.cab = elt::kCabNone; p.gate = 0; p.gain = 8; p.highCut = 10; p.lowCut = 0; setup (e, p);
        const int N = 1 << 16; const double bw = SR / N; const double f = std::round (f0 / bw) * bw;       // dokladnie na prazku
        std::vector<float> s ((size_t) (N * 2)); for (size_t i = 0; i < s.size(); ++i) s[i] = 0.2f * (float) std::sin (2.0 * MathConstants<double>::pi * f * (double) i / SR);
        auto y = run (e, s); auto sp = spectrum (y.data() + N, 16);
        double harm = 0, other = 0; const int k0 = (int) std::lround (f / bw);
        for (int i = 20; i < (int) sp.size(); ++i) { const int r = i % k0; const bool h = r <= 3 || r >= k0 - 3; (h ? harm : other) += sp[(size_t) i]; }
        std::printf ("  model %d  %6.0f Hz: smieci %6.1f dB wzgledem sygnalu\n", model, f, 10 * std::log10 (other / harm + 1e-20));
    }
    return 0;
}
