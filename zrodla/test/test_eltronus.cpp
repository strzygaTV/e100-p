// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
#include <thread>
#include <set>
// Testy ELTRONUS (Linux, bez ekranu lub z Xvfb). Budowanie: cmake -DELTRONUS_TESTS=ON, cel EltronusTest.
#define ELTRONUS_NO_ENTRY 1
#include "../EltronusPlugin.cpp"
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>

static int ok = 0, bad = 0;
static void check (bool c, const String& what) { if (c) ++ok; else ++bad; std::printf ("%s %s\n", c ? "OK  " : "BLAD", what.toRawUTF8()); }

// --- syntetyczna gitara (Karplus-Strong): galop 16-tek na strunie B1 (61.7 Hz), akcenty E2, przerwy (bramka)
static AudioBuffer<float> guitar (double sr, double secs)
{
    const int n = (int) (sr * secs); AudioBuffer<float> b (1, n); b.clear(); Random rnd (7);
    std::vector<float> line; int idx = 0; float last = 0.0f;
    const double sixteenth = 60.0 / 180.0 / 4.0; int note = 0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr; const int k = (int) (t / sixteenth);
        if (k != note || i == 0)
        {
            note = k; const bool rest = (k % 16) >= 13;
            const double f = (k % 8 == 0) ? 82.41 : 61.74;
            if (! rest) { line.assign ((size_t) jmax (2, (int) (sr / f)), 0.0f); for (auto& v : line) v = rnd.nextFloat() * 2.0f - 1.0f; idx = 0; }
            else line.clear();
        }
        if (line.empty()) { b.setSample (0, i, 0.0f); continue; }
        const size_t L = line.size(); const float cur = line[(size_t) idx % L], nx = line[(size_t) (idx + 1) % L];
        const float y = 0.5f * (cur + nx) * 0.996f; line[(size_t) idx % L] = y; ++idx;
        last = 0.35f * cur; b.setSample (0, i, last);
    }
    return b;
}
static double rmsDb (const float* x, int n) { double s = 0; for (int i = 0; i < n; ++i) s += (double) x[i] * x[i]; return 10.0 * std::log10 (s / jmax (1, n) + 1e-20); }

// pasma: energia w zakresie [f1,f2] (FFT calej probki w kawalkach 8192)
static double bandDb (const AudioBuffer<float>& b, double sr, double f1, double f2, int ch = 0)
{
    const int N = 8192; dsp::FFT fft (13); std::vector<float> buf (2 * N); double e = 0; int cnt = 0;
    for (int off = 0; off + N <= b.getNumSamples(); off += N)
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        for (int i = 0; i < N; ++i) buf[(size_t) i] = b.getSample (ch, off + i) * (0.5f - 0.5f * std::cos (2.0f * MathConstants<float>::pi * i / N));
        fft.performFrequencyOnlyForwardTransform (buf.data());
        for (int k = (int) (f1 * N / sr); k <= (int) (f2 * N / sr) && k < N / 2; ++k) e += (double) buf[(size_t) k] * buf[(size_t) k];
        ++cnt;
    }
    return 10.0 * std::log10 (e / jmax (1, cnt) + 1e-20);
}

// --- odniesienie: pierwotna wersja wzmacniacza (ta sama matematyka, kolumna jako filtry IIR)
struct OldAmp
{
    elt::Engine e; elt::Biquad cabF[6]; int cab = 0;
    void prepare (double sr, int bs, const elt::Preset& p)
    {
        e.prepare (sr, bs); e.p.gain = p.gain; e.p.bass = p.bass; e.p.mid = p.mid; e.p.treble = p.treble; e.p.presence = p.presence; e.p.level = 5.0f; e.p.gate = p.gate; e.p.tight = p.tight; e.p.model = p.model; (void) p.level;
        e.p.lowCut = 0; e.p.highCut = 10; e.p.boost = 0; cab = p.cab;
        elt::CabSettings none; none.cab = elt::kCabNone; e.setCab (none);
        for (auto& f : cabF) f.identity();
        switch (cab)
        {
            case 0: cabF[0].highPass (sr, 80.0); cabF[1].peak (sr, 120.0, 4.0, 1.2); cabF[2].peak (sr, 420.0, -2.5, 1.0); cabF[3].peak (sr, 2600.0, 3.5, 1.4); cabF[4].lowPass (sr, 5600.0); cabF[5].lowPass (sr, 5600.0); break;
            case 1: cabF[0].highPass (sr, 90.0); cabF[1].peak (sr, 150.0, 3.0, 1.0); cabF[2].peak (sr, 800.0, 1.5, 1.0); cabF[3].peak (sr, 3000.0, 2.0, 1.2); cabF[4].lowPass (sr, 6500.0); cabF[5].lowPass (sr, 6500.0); break;
            case 2: cabF[0].highPass (sr, 110.0); cabF[1].peak (sr, 200.0, 3.0, 1.0); cabF[2].peak (sr, 1200.0, -2.0, 1.0); cabF[3].peak (sr, 3500.0, 3.0, 1.2); cabF[4].lowPass (sr, 5000.0); cabF[5].lowPass (sr, 5000.0); break;
            case 5: cabF[0].highPass (sr, 70.0); cabF[1].peak (sr, 110.0, 3.0, 1.0); cabF[2].peak (sr, 750.0, 2.0, 0.9); cabF[3].peak (sr, 2600.0, 3.0, 1.2); cabF[4].peak (sr, 7500.0, 2.0, 1.5); cabF[5].lowPass (sr, 11000.0); break;
            case 6: cabF[0].highPass (sr, 80.0); cabF[1].peak (sr, 100.0, 3.0, 1.0); cabF[2].peak (sr, 400.0, -1.0, 1.0); cabF[3].peak (sr, 2000.0, 2.0, 1.2); cabF[4].lowPass (sr, 4800.0); cabF[5].lowPass (sr, 4800.0); break;
            case 7: cabF[0].highPass (sr, 70.0); cabF[1].peak (sr, 90.0, 3.5, 1.0); cabF[2].peak (sr, 500.0, -3.0, 1.0); cabF[3].peak (sr, 3200.0, 3.0, 1.2); cabF[4].peak (sr, 5500.0, 2.0, 1.4); cabF[5].lowPass (sr, 7500.0); break;
            default: break;
        }
    }
    // w odniesieniu kolumna (filtry) byla PRZED poziomem wyjscia i ogranicznikiem; tu: silnik bez kolumny z poziomem 5 => liczymy kolumne po, poziom osobno
    void process (float* x, int n, float level)
    {
        e.process (x, nullptr, n);                                                                   // level=5 -> -6 dB, jlimit +-1.5 (przy tych poziomach nieaktywny)
        const float g = Decibels::decibelsToGain ((level - 5.0f) * 3.0f);
        for (int i = 0; i < n; ++i) { float y = x[i]; for (auto& f : cabF) y = f.process (0, y); x[i] = y * g; }
    }
};

static AudioBuffer<float> runProc (EltronusProcessor& p, const AudioBuffer<float>& in, double sr, int bs, int chans = 2)
{
    p.setPlayConfigDetails (chans, chans, sr, bs); p.prepareToPlay (sr, bs); Thread::sleep (150);   // (tylko wlasna IR laduje sie w tle)
    AudioBuffer<float> out (chans, in.getNumSamples()); for (int c = 0; c < chans; ++c) out.copyFrom (c, 0, in, 0, 0, in.getNumSamples());
    MidiBuffer mb;
    for (int off = 0; off < in.getNumSamples(); off += bs)
    { const int n = jmin (bs, in.getNumSamples() - off); AudioBuffer<float> v (out.getArrayOfWritePointers(), chans, off, n); p.processBlock (v, mb); }
    return out;
}

#include <chrono>
// --- pomiar szybkosci (EltronusTest --perf)
static int perfMain()
{
    const double sr = 48000; const int bs = 128, n = (int) (sr * 20); AudioBuffer<float> in (2, n); Random r (3); float lp = 0;
    for (int i = 0; i < n; ++i) { lp += 0.1f * ((r.nextFloat() * 2 - 1) - lp); const float v = 0.3f * lp * ((i / 12000) % 4 == 3 ? 0.0f : 1.0f); in.setSample (0, i, v); in.setSample (1, i, v); }
    for (int pi : { 19, 5, 30, elt::kNumPresets, elt::kNumPresets + 8 })
    {
        EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, bs); p.applyPreset (pi); p.prepareToPlay (sr, bs); AudioBuffer<float> b; b.makeCopyOf (in); MidiBuffer mm; double worst = 0; int wi = 0, over = 0; const auto t0 = std::chrono::steady_clock::now();
        for (int o = 0; o + bs <= n; o += bs) { const auto a = std::chrono::steady_clock::now(); AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, o, bs); p.processBlock (v, mm); const double d = std::chrono::duration<double> (std::chrono::steady_clock::now() - a).count(); if (d > worst) { worst = d; wi = o / bs; } if (d > 0.1 * bs / sr) ++over; }
        const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("%-50.50s %5.2f%% jednego rdzenia, najgorszy blok %4.1f%% czasu bloku\n", p.getProgramName (pi).toRawUTF8(), 100.0 * t / 20.0, 100.0 * worst / (bs / sr)); std::printf ("      (najgorszy blok nr %d z %d; blokow powyzej 10%%: %d)\n", wi, n / bs, over);
    }
    return 0;
}
int main (int argc, char** argv)
{
    std::printf ("rozmiary: procesor %d kB, silnik %d kB\n", (int) (sizeof (EltronusProcessor) / 1024), (int) (sizeof (elt::Engine) / 1024));
    ScopedJuceInitialiser_GUI gui;
    eltupd::startupDone() = true;                                                // testy nigdy nie lacza sie z internetem i nie pokazuja pytania o zgode
    eltsplash::Splash::shownOnce() = true;                                       // w testach ekran powitalny nie zaslania zrzutow okna (osobny test nizej)
    if (argc > 1 && String (argv[1]) == "--perf") return perfMain();
    const double sr = 48000.0; const auto in = guitar (sr, 6.0);
    std::printf ("== 1. IR kolumny = zadana charakterystyka (filtry kolumny i mikrofonu) ==\n");
    for (int cab : { 0, 1, 2, 5, 6, 7, 8, 9, 10 })
        for (double rate : { 44100.0, 48000.0, 96000.0 })
        {
            elt::CabSettings s; s.cab = cab; s.mic1 = cab >= 8 ? 1 : 0; s.mic2 = 2; s.mix = cab >= 8 ? 10.0f : 0.0f; s.pos = 4; s.dist = cab >= 8 ? 1.0f : 0.0f; s.thump = 7;
            auto h = elt::buildCabIR (s, rate); const int N = 1 << 16; std::vector<std::complex<double>> a ((size_t) N);
            for (size_t i = 0; i < h.size(); ++i) a[i] = h[i];
            elt::fft (a, false); double worst = 0; double worstF = 0;
            for (double f = 60; f <= 9000; f *= 1.05)
            { const double got = 20 * std::log10 (std::abs (a[(size_t) std::lround (f * N / rate)]) + 1e-12), want = 20 * std::log10 (elt::cabMag (s, rate, f));
              if (want > -30 && std::abs (got - want) > worst) { worst = std::abs (got - want); worstF = f; } }
            check (worst < 1.0, "kolumna " + String (cab) + " @" + String (rate / 1000.0, 1) + " kHz: max blad " + String (worst, 2) + " dB (przy " + String ((int) worstF) + " Hz), IR " + String ((int) h.size()) + " probek");
        }

    {
        std::printf ("\n== 1b. Splot bez opoznienia (kolumna) = splot wprost ==\n");
        Random rnd (3);
        for (int taps : { 40, 64, 65, 1000, 2048, 4096 })
            for (int bs : { 1, 17, 64, 333 })
            {
                std::vector<float> h ((size_t) taps); for (auto& v : h) v = rnd.nextFloat() - 0.5f;
                elt::PartConv pc; pc.prepare (4096); pc.setIR (h);
                const int n = 6000; std::vector<float> x ((size_t) n), y; for (auto& v : x) v = rnd.nextFloat() - 0.5f; y = x;
                for (int off = 0; off < n; off += bs) pc.process (y.data() + off, jmin (bs, n - off));
                double err = 0; for (int i = 0; i < n; ++i) { double d = 0; for (int k = 0; k < taps && k <= i; ++k) d += (double) h[(size_t) k] * x[(size_t) (i - k)]; err = jmax (err, std::abs (d - y[(size_t) i])); }
                check (err < 1e-3, "IR " + String (taps) + " probek, bufor " + String (bs) + ": max blad " + String (err, 6) + ", bez opoznienia");
            }
    }

    std::printf ("\n== 2. 19 brzmien klasycznych: zgodne z odniesieniem ==\n");
    for (int i = 0; i < elt::kNumClassicPresets; ++i)
    {
        const auto& pr = elt::kPresets[i];
        AudioBuffer<float> ref (1, in.getNumSamples()); ref.copyFrom (0, 0, in, 0, 0, in.getNumSamples());
        OldAmp old; old.prepare (sr, 512, pr);
        for (int off = 0; off < ref.getNumSamples(); off += 512) old.process (ref.getWritePointer (0, off), jmin (512, ref.getNumSamples() - off), pr.level);
        EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (i); p.refreshCab();
        auto out = runProc (p, in, sr, 512);
        double worst = 0; const double edges[] = { 60, 120, 250, 500, 1000, 2000, 4000, 8000 };
        for (int b = 0; b + 1 < 8; ++b) worst = jmax (worst, std::abs (bandDb (out, sr, edges[b], edges[b + 1]) - bandDb (ref, sr, edges[b], edges[b + 1])));
        const double dr = rmsDb (out.getReadPointer (0), out.getNumSamples()) - rmsDb (ref.getReadPointer (0), ref.getNumSamples());
        check (worst < 0.5 && std::abs (dr) < 0.3, String::fromUTF8 (pr.name) + ": roznica pasm max " + String (worst, 2) + " dB, glosnosc " + String (dr, 2) + " dB");
    }

    std::printf ("\n== 3. Wszystkie presety: bez NaN, bez przesterowania wyjscia, rozsadna glosnosc ==\n");
    for (int i = 0; i < elt::kNumPresets; ++i)
    {
        EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (i); p.refreshCab(); auto out = runProc (p, in, sr, 512);
        bool finite = true; float pk = 0; for (int c = 0; c < 2; ++c) for (int s = 0; s < out.getNumSamples(); ++s) { const float v = out.getSample (c, s); if (! std::isfinite (v)) finite = false; pk = jmax (pk, std::abs (v)); }
        const double r = rmsDb (out.getReadPointer (0), out.getNumSamples());
        check (finite && (i < elt::kNumClassicPresets ? pk <= 1.5f : pk < 1.0f) && r > -40 && r < -3, String::fromUTF8 (elt::kPresets[i].name) + ": RMS " + String (r, 1) + " dBFS, szczyt " + String (Decibels::gainToDecibels (pk), 1) + " dBFS");
    }

    std::printf ("\n== 4. Charakter NOKAUT vs klasyczna kolumna 4x12 (te same ustawienia wzmacniacza) ==\n");
    {
        auto bands = [&] (int cab, int mic1, int mic2, float mix, float thump, float lc, float hc)
        {
            EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (19);
            p.setParam ("cab", (float) cab); p.setParam ("mic1", (float) mic1); p.setParam ("mic2", (float) mic2); p.setParam ("micMix", mix); p.setParam ("thump", thump);
            p.setParam ("lowCut", lc); p.setParam ("highCut", hc); p.refreshCab(); auto out = runProc (p, in, sr, 512);
            const double tot = rmsDb (out.getReadPointer (0), out.getNumSamples());
            std::vector<double> v; for (auto fr : { std::make_pair (30.0, 60.0), std::make_pair (80.0, 130.0), std::make_pair (150.0, 250.0), std::make_pair (300.0, 600.0), std::make_pair (1500.0, 3500.0), std::make_pair (7000.0, 12000.0) })
                v.push_back (bandDb (out, sr, fr.first, fr.second) - bandDb (out, sr, 20, 20000));
            std::printf ("   %-44s  <60:%6.1f  thump:%6.1f  mieso:%6.1f  bloto:%6.1f  atak:%6.1f  syk:%6.1f  (RMS %.1f)\n",
                         String::fromUTF8 (elt::cabDefs()[(size_t) cab].name).toRawUTF8(), v[0], v[1], v[2], v[3], v[4], v[5], tot);
            return v;
        };
        std::printf ("   (dB wzgledem calosci; wiecej = glosniej w danym pasmie)\n");
        auto a = bands (0, 0, 0, 0, 5, 0, 10);
        auto d = bands (8, 1, 2, 3.5f, 7, 2.5f, 7.5f);
        bands (9, 1, 4, 2.5f, 6, 2.0f, 8.0f); bands (10, 1, 2, 4.0f, 6.5f, 3.0f, 7.5f);
        check (d[1] - d[3] > a[1] - a[3], "DEATH 4x12: wiecej 'thump' (80-130 Hz) wzgledem 'blota' (300-600 Hz) niz klasyczna 4x12");
        check (d[0] < a[0], "DEATH 4x12: mniej dudnienia ponizej 60 Hz (ciasny dol)");
        check (d[5] < a[5], "DEATH 4x12: mniej syczenia 7-12 kHz");
        check (d[4] - d[3] > a[4] - a[3], "DEATH 4x12: atak 1.5-3.5 kHz mocniej wystaje ponad bloto");
    }

    std::printf ("\n== 5. Galki kolumny dzialaja w dobra strone ==\n");
    {
        auto meas = [&] (const char* id, float v, double f1, double f2)
        { EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (19); p.setParam (id, v); p.refreshCab(); auto o = runProc (p, in, sr, 512); return bandDb (o, sr, f1, f2) - bandDb (o, sr, 20, 20000); };
        check (meas ("micPos", 10, 4000, 8000) < meas ("micPos", 0, 4000, 8000) - 3, "Pozycja: brzeg membrany ciemniejszy niz srodek (4-8 kHz)");
        check (meas ("micDist", 10, 60, 150) < meas ("micDist", 0, 60, 150), "Odleglosc: dalej = mniej dolu");
        check (meas ("thump", 10, 90, 120) > meas ("thump", 0, 90, 120) + 4, "Rezonans: wiecej 'thump' 90-120 Hz");
        check (meas ("lowCut", 8, 30, 80) < meas ("lowCut", 0, 30, 80) - 6, "Low cut: wycina dol");
        check (meas ("highCut", 2, 6000, 12000) < meas ("highCut", 10, 6000, 12000) - 6, "High cut: wycina gore");
        check (std::abs (meas ("micMix", 0, 4000, 8000) - meas ("micMix", 10, 4000, 8000)) > 1, "Miks mikrofonow zmienia barwe");
    }

    std::printf ("\n== 6. Rozne czestotliwosci, bufory, mono, cisza (bramka), bez kolumny, wlasna IR ==\n");
    for (double rate : { 44100.0, 96000.0 })
        for (int bs : { 32, 4096 })
        {
            auto g = guitar (rate, 2.0); EltronusProcessor p; p.prepareToPlay (rate, bs); p.applyPreset (20); p.refreshCab(); auto o = runProc (p, g, rate, bs);
            bool fin = true; for (int s = 0; s < o.getNumSamples(); ++s) fin = fin && std::isfinite (o.getSample (0, s));
            check (fin && rmsDb (o.getReadPointer (0), o.getNumSamples()) > -40, String (rate / 1000.0, 1) + " kHz, bufor " + String (bs) + ": dziala");
        }
    {
        EltronusProcessor p; p.prepareToPlay (sr, 256); p.applyPreset (19); p.refreshCab(); auto o = runProc (p, in, sr, 256, 1);
        check (rmsDb (o.getReadPointer (0), o.getNumSamples()) > -40, "Mono (1 kanal) dziala");
        AudioBuffer<float> sil (1, 48000); sil.clear(); for (int i = 0; i < 48000; ++i) sil.setSample (0, i, (i % 7 - 3) * 1e-5f);
        auto s2 = runProc (p, sil, sr, 256); check (rmsDb (s2.getReadPointer (0, 24000), 24000) < -90, "Bramka: szum -100 dB wycisza");
        p.setParam ("cab", 3.0f); p.refreshCab(); auto o3 = runProc (p, in, sr, 256); check (bandDb (o3, sr, 9000, 15000) > bandDb (o, sr, 9000, 15000) + 10, "Bez kolumny: pelna gora (kolumna wylaczona)");
        File ir = File::getSpecialLocation (File::tempDirectory).getChildFile ("elt_test_ir.wav"); ir.deleteFile();
        { WavAudioFormat wf; std::unique_ptr<OutputStream> os (ir.createOutputStream().release());
          std::unique_ptr<AudioFormatWriter> w (wf.createWriterFor (os.get(), 48000, 1, 24, {}, 0)); if (w) { os.release(); AudioBuffer<float> b (1, 512); b.clear(); b.setSample (0, 0, 1.0f); b.setSample (0, 40, -0.5f); w->writeFromAudioSampleBuffer (b, 0, 512); } }
        check (p.loadIR (ir) && (int) p.apvts.getRawParameterValue ("cab")->load() == elt::kCabIR, "Wlasna IR z pliku WAV: wczytana, kolumna = 'Wlasna IR'");
        auto o4 = runProc (p, in, sr, 256); bool fin = true; for (int s = 0; s < o4.getNumSamples(); ++s) fin = fin && std::isfinite (o4.getSample (0, s));
        check (fin && rmsDb (o4.getReadPointer (0), o4.getNumSamples()) > -40, "Wlasna IR: dzwiek przechodzi");
    }

    std::printf ("\n== 7. Presety jako programy wtyczki, zapis/odczyt stanu, wlasne presety ==\n");
    {
        EltronusProcessor p; check (p.getNumPrograms() == 51, "51 gotowych brzmien (19 klasycznych + 8 NOKAUT + 14 KAPELE + STAY BRUTAL + 9 BAS): " + String (p.getNumPrograms()));
        p.setCurrentProgram (5); check ((int) p.apvts.getRawParameterValue ("model")->load() == 5 && (int) p.apvts.getRawParameterValue ("cab")->load() == 5, "Program 6 = Eltronus (model Eltronus, kolumna Eltronus 60/Tonsil)");
        p.setCurrentProgram (22); p.setParam ("gain", 3.3f);
        MemoryBlock mb; p.getStateInformation (mb);
        EltronusProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = true; for (auto* id : { "gain", "bass", "mid", "treble", "presence", "level", "gate", "tight", "model", "boost", "cab", "mic1", "mic2", "micMix", "micPos", "micDist", "thump", "lowCut", "highCut" })
            same = same && std::abs (p.apvts.getRawParameterValue (id)->load() - q.apvts.getRawParameterValue (id)->load()) < 1e-4f;
        check (same && std::abs (q.apvts.getRawParameterValue ("gain")->load() - 3.3f) < 1e-4f, "Zapis i odczyt stanu (projekt hosta) - 19 parametrow zgodnych");
        UserPresets::put ("test_eltronus", *p.stateXml()); check (UserPresets::names().contains ("test_eltronus") && UserPresets::get ("test_eltronus") != nullptr, "Wlasny preset zapisany do pliku");
        UserPresets::remove ("test_eltronus"); check (! UserPresets::names().contains ("test_eltronus"), "Wlasny preset usuniety");
        check (p.getLatencySamples() >= 0 && p.getProgramName (19).startsWith ("NOKAUT"), "Nazwa programu 20: " + p.getProgramName (19));
    }

    if (auto vst = SystemStats::getEnvironmentVariable ("ELTRONUS_VST3", {}); vst.isNotEmpty())
    {
        std::printf ("\n== 9. Zbudowana wtyczka VST3 wczytana przez hosta JUCE ==\n");
        AudioPluginFormatManager fm; fm.addFormat (std::make_unique<VST3PluginFormat>()); OwnedArray<PluginDescription> found;
        VST3PluginFormat vf; vf.findAllTypesForFile (found, vst);
        check (found.size() == 1, "Opis wtyczki: " + (found.isEmpty() ? String ("brak") : found[0]->name + " / " + found[0]->manufacturerName + " / " + found[0]->category));
        if (! found.isEmpty())
        {
            String err; auto inst = fm.createPluginInstance (*found[0], sr, 512, err);
            check (inst != nullptr, "Instancja wtyczki utworzona " + err);
            if (inst)
            {
                check (inst->getNumPrograms() == 51 && inst->getProgramName (19).startsWith ("NOKAUT"), "Host widzi 51 presetow, np. " + inst->getProgramName (19));
                check (inst->getParameters().size() >= 19, "Host widzi " + String (inst->getParameters().size()) + " parametrow do automatyki");
                inst->setCurrentProgram (19); inst->prepareToPlay (sr, 512); Thread::sleep (400);
                AudioBuffer<float> b (2, in.getNumSamples()); b.copyFrom (0, 0, in, 0, 0, in.getNumSamples()); b.copyFrom (1, 0, in, 0, 0, in.getNumSamples()); MidiBuffer mb;
                for (int off = 0; off < b.getNumSamples(); off += 512) { AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, off, jmin (512, b.getNumSamples() - off)); inst->processBlock (v, mb); }
                const double r = rmsDb (b.getReadPointer (0), b.getNumSamples());
                check (r > -30 && r < -3, "Dzwiek przez wtyczke VST3: RMS " + String (r, 1) + " dBFS");
                if (inst->hasEditor()) { std::unique_ptr<AudioProcessorEditor> e (inst->createEditorIfNeeded()); check (e != nullptr && e->getWidth() == 800, "Okno wtyczki otwiera sie w hoscie"); }
                inst->releaseResources();
            }
        }
    }

    if (argc > 1)
    {
        std::printf ("\n== 8. Okno wtyczki (zrzut) ==\n");
        EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (19);
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        for (int i = 0; i < 20; ++i) { Thread::sleep (20); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File out (argv[1]); out.deleteFile(); PNGImageFormat png; std::unique_ptr<OutputStream> os (out.createOutputStream().release());
        check (os != nullptr && png.writeImageToStream (img, *os), "Zrzut okna: " + out.getFullPathName() + " (" + String (ed->getWidth()) + "x" + String (ed->getHeight()) + ")");
        if (argc > 2)
        {
            os.reset(); p.applyPreset (5); for (int i = 0; i < 10; ++i) Thread::sleep (20);
            auto img2 = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); File o2 (argv[2]); o2.deleteFile(); std::unique_ptr<OutputStream> s2 (o2.createOutputStream().release()); png.writeImageToStream (img2, *s2);
        }
        ed.reset();
    }
    {
        std::printf ("\n== 10. Korektor i analizator ==\n");
        elt::PostEq q; q.prepare (sr); const int N = 48000; std::vector<float> a ((size_t) N), b;
        for (int i = 0; i < N; ++i) a[(size_t) i] = 0.25f * (float) std::sin (2.0 * MathConstants<double>::pi * 1000.0 * i / sr);
        b = a; q.process (b.data(), nullptr, N); check (b == a && q.isFlat(), "Korektor wyzerowany nie zmienia dzwieku (bit w bit)");
        auto rmsOf = [] (const std::vector<float>& v, int from) { double e = 0; for (size_t i = (size_t) from; i < v.size(); ++i) e += (double) v[i] * v[i]; return 10.0 * std::log10 (e / (double) (v.size() - (size_t) from) + 1e-20); };
        q.set (3, elt::eqPeak, 1000.0f, 6.0f, 1.0f, true); b = a; q.process (b.data(), nullptr, N);
        const double d1 = rmsOf (b, 4800) - rmsOf (a, 4800); check (std::abs (d1 - 6.0) < 0.1, "Pasmo +6 dB przy 1 kHz podbija ton 1 kHz o " + String (d1, 2) + " dB");
        check (std::abs (Decibels::gainToDecibels (q.magnitude (sr, 1000.0)) - 6.0) < 0.05 && std::abs (Decibels::gainToDecibels (q.magnitude (sr, 60.0))) < 0.3, "Krzywa na ekranie zgadza sie z filtrem (1 kHz +6 dB, 60 Hz ~0 dB)");
        q.enabled = false; ++q.version; b = a; q.process (b.data(), nullptr, N); check (b == a, "Wylaczony korektor = dzwiek bez zmian"); q.enabled = true;
        q.set (0, elt::eqLowShelf, 90.0f, -9.0f, 0.707f, true); q.set (7, elt::eqHighShelf, 9000.0f, 4.0f, 0.707f, false);
        elt::PostEq q2; q2.fromString (q.toString()); check (q2.toString() == q.toString() && q2.band[0].gain.load() == -9.0f && ! q2.band[7].on.load(), "Zapis i odczyt ustawien korektora: " + q.toString());
        q2.fromString ({}); check (q2.isFlat(), "Stary projekt bez korektora = korektor wyzerowany");
        EltronusProcessor p1; p1.engine.eq.set (2, elt::eqPeak, 420.0f, -4.5f, 1.4f, true); MemoryBlock mb; p1.getStateInformation (mb);
        EltronusProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize()); check (p2.engine.eq.toString() == p1.engine.eq.toString(), "Korektor zapisuje sie w stanie wtyczki (projekt hosta)");
        // wtyczka: ten sam sygnal z korektorem i bez - roznica tylko w korygowanym pasmie
        EltronusProcessor pa, pb; pa.prepareToPlay (sr, 512); pb.prepareToPlay (sr, 512); pb.engine.eq.set (5, elt::eqPeak, 3200.0f, -12.0f, 1.0f, true);
        Random rn (5); AudioBuffer<float> ba (2, N), bb (2, N); for (int i = 0; i < N; ++i) { const float v = 0.2f * (rn.nextFloat() * 2 - 1); for (int c = 0; c < 2; ++c) { ba.setSample (c, i, v); bb.setSample (c, i, v); } }
        MidiBuffer mm; for (int o = 0; o < N; o += 512) { AudioBuffer<float> va (ba.getArrayOfWritePointers(), 2, o, jmin (512, N - o)), vb (bb.getArrayOfWritePointers(), 2, o, jmin (512, N - o)); pa.processBlock (va, mm); pb.processBlock (vb, mm); }
        check (bb.getRMSLevel (0, 4800, N - 4800) < ba.getRMSLevel (0, 4800, N - 4800) * 0.98f && bb.getMagnitude (0, N) < 1.6f, "Korektor dziala w torze wtyczki (wyciecie 3,2 kHz scisza sygnal)");
        if (argc > 3)
        {
            pb.engine.eq.resetAll(); pb.engine.eq.set (0, elt::eqLowShelf, 95.0f, 3.0f, 0.707f, true); pb.engine.eq.set (2, elt::eqPeak, 420.0f, -5.0f, 1.3f, true); pb.engine.eq.set (5, elt::eqPeak, 2600.0f, 3.5f, 1.0f, true); pb.engine.eq.set (7, elt::eqHighShelf, 8000.0f, -6.0f, 0.707f, true);
            elteq::EqPanel pan (pb.engine.eq, pb.engine.tapPre, pb.engine.tapPost); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true);
            for (int k = 0; k < 6; ++k) { for (int o = 0; o < N; o += 512) { AudioBuffer<float> vb (2, 512); for (int i = 0; i < 512; ++i) { const float v = 0.2f * (rn.nextFloat() * 2 - 1); vb.setSample (0, i, v); vb.setSample (1, i, v); } pb.processBlock (vb, mm); if (o % 4096 == 0) pan.analyse(); } }
            auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f); File o3 (argv[3]); o3.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s3 (o3.createOutputStream().release());
            check (s3 != nullptr && pg.writeImageToStream (im, *s3), "Zrzut okna korektora: " + o3.getFullPathName()); pan.setLookAndFeel (nullptr);
        }
    }
    {
        std::printf ("\n== 11. Stroik ==\n");
        auto tone = [] (double f, double srr, bool weakFund) { std::vector<float> v (16384); for (size_t i = 0; i < v.size(); ++i) { const double t = (double) i / srr; double y = (weakFund ? 0.15 : 1.0) * std::sin (2 * MathConstants<double>::pi * f * t);
                                                              for (int h = 2; h <= 8; ++h) y += (0.9 / h) * std::sin (2 * MathConstants<double>::pi * f * h * t + 0.3 * h); v[i] = 0.1f * (float) y; } return v; };
        for (double srr : { 44100.0, 48000.0, 96000.0 })
        {
            double worst = 0; String w;
            for (double f : { 27.5, 30.87, 41.2, 55.0, 61.74, 82.41, 110.0, 146.83, 196.0, 246.94, 329.63, 331.5, 659.3 })
            {
                const int n = jlimit (4096, 16384, (int) (8192.0 * srr / 48000.0) & ~1); auto v = tone (f, srr, f < 100.0);
                const float got = elttuner::detectPitch (v.data(), n, srr); const double c = got > 0 ? 1200.0 * std::log2 (got / f) : 999.0; if (std::abs (c) > std::abs (worst)) { worst = c; w = String (f, 2) + " Hz -> " + String (got, 2); }
            }
            check (std::abs (worst) < 2.0, "Wysokosc dzwieku przy " + String ((int) srr) + " Hz: najwiekszy blad " + String (worst, 2) + " centa (" + w + ")");
        }
        { std::vector<float> z (8192, 0.0f); Random rz (2); for (auto& v : z) v = 0.0003f * (rz.nextFloat() * 2 - 1); check (elttuner::detectPitch (z.data(), 8192, 48000.0) == 0.0f, "Cisza / sam szum: stroik nic nie pokazuje"); }
        check (elttuner::noteName (35) == "H1" && elttuner::noteName (40) == "E2" && std::abs (elttuner::midiToHz (35) - 61.74f) < 0.01f, "Nazwy nut: najgrubsza struna w stroju H = H1 (61,74 Hz)");
        {   // wszystkie stroje: kazda struna to wlasciwa nuta (kwarty, tercja G-H, drop = najgrubsza o ton nizej), wzorzec A do wyboru
            bool good = true; String bad;
            for (int t = 1; t < elttuner::kNumTunings; ++t)
            {
                const auto& tu = elttuner::kTunings[t]; const bool bass = String::fromUTF8 (tu.name).startsWith ("BAS");
                for (int i = 1; i < tu.count; ++i)
                {
                    const int step = tu.notes[i] - tu.notes[i - 1]; const bool third = ! bass && i == tu.count - 2;      // G-H: tercja wielka
                    const bool ok1 = third ? step == 4 : (step == 5 || (i == 1 && step == 7));                          // drop: kwinta na dwoch najgrubszych
                    if (! ok1) { good = false; bad = String::fromUTF8 (tu.name); }
                }
            }
            check (good, "Stroje: odstepy miedzy strunami poprawne we wszystkich " + String (elttuner::kNumTunings - 1) + " strojach " + bad);
            check (elttuner::kTunings[1].notes[0] == 40 && elttuner::kTunings[6].notes[0] == 35 && elttuner::kTunings[7].notes[0] == 33 && elttuner::kTunings[14].notes[0] == 28 && elttuner::kTunings[18].notes[0] == 23,
                   "Stroje: najgrubsze struny E2 / H1 / A1, bas E1 / H0");
            check (std::abs (elttuner::midiToHz (69, 432.0f) - 432.0f) < 0.001f && std::abs (elttuner::midiToHz (40, 432.0f) - 80.91f) < 0.01f && std::abs (elttuner::hzToMidi (432.0f, 432.0f) - 69.0f) < 0.0001f
                   && std::abs ((elttuner::hzToMidi (432.0f, 440.0f) - 69.0f) * 100.0f + 31.77f) < 0.05f, "Wzorzec A = 432 Hz: struna E2 = 80,91 Hz; 432 Hz to -31,8 centa wzgledem 440");
            check (elttuner::refAllowed (440) && elttuner::refAllowed (432) && ! elttuner::refAllowed (0) && ! elttuner::refAllowed (441), "Wzorzec A: tylko wartosci z listy");
        }
        EltronusProcessor p; p.prepareToPlay (sr, 512); MidiBuffer mm; auto v = tone (61.74 * std::pow (2.0, -12.0 / 1200.0), sr, true);      // struna H o 12 centow za nisko
        for (int k = 0; k < 3; ++k) for (int o = 0; o + 512 <= 16384; o += 512) { AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { b.setSample (0, i, v[(size_t) (o + i)]); b.setSample (1, i, v[(size_t) (o + i)]); } p.processBlock (b, mm); }
        elttuner::TunerPanel pan (p.engine.tapIn, p.engine.tunerMute); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true); for (int i = 0; i < 6; ++i) pan.analyse();
        const double c = 1200.0 * std::log2 (pan.currentHz() / 61.74); check (std::abs (c + 12.0) < 4.0, "Stroik we wtyczce slyszy gitare sprzed wzmacniacza: " + String (pan.currentHz(), 2) + " Hz (" + String (c, 1) + " centa)");
        p.engine.tunerMute = true; { AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { b.setSample (0, i, 0.2f); b.setSample (1, i, -0.2f); } p.processBlock (b, mm); check (b.getMagnitude (0, 512) == 0.0f, "Wyciszenie na czas strojenia: na wyjsciu cisza"); } p.engine.tunerMute = false;
        if (argc > 4) { auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f); File o4 (argv[4]); o4.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s4 (o4.createOutputStream().release()); check (s4 != nullptr && pg.writeImageToStream (im, *s4), "Zrzut okna stroika: " + o4.getFullPathName()); }
        pan.setLookAndFeel (nullptr);
    }
    {
        std::printf ("\n== 12. Tryb BAS (prawdziwa gitara basowa, bez oktawera) ==\n");
        // syntetyczny bas: struna E1 (41,2 Hz) grana osemkami, potem cisza
        auto bassSig = [] (double srr, double secs, double f0) { const int n = (int) (srr * secs); AudioBuffer<float> b (1, n); b.clear(); Random rnd (5); std::vector<float> line; int idx = 0, note = -1; float lp = 0;
            for (int i = 0; i < n; ++i) { const double t = i / srr; if (t > secs - 1.5) { b.setSample (0, i, 0.0f); continue; } const int k = (int) (t / 0.1875);
                if (k != note) { note = k; line.assign ((size_t) (srr / f0), 0.0f); float sm = 0; for (auto& v : line) { sm += 0.25f * (rnd.nextFloat() * 2 - 1 - sm); v = sm * 3.0f; } idx = 0; }
                const size_t L = line.size(); const float c = line[(size_t) idx % L], nx = line[(size_t) (idx + 1) % L]; line[(size_t) idx % L] = 0.5f * (c + nx) * 0.998f; ++idx; lp += 0.5f * (c - lp); b.setSample (0, i, 0.2f * lp); }
            return b; };
        const auto in = bassSig (sr, 6.0, 41.2);
        EltronusProcessor p0; check (p0.getNumPrograms() == elt::kNumPresets + eltbass::kNumPresets && p0.getProgramName (elt::kNumPresets).startsWith ("BAS"), "Brzmienia basowe sa na liscie programow (" + String (eltbass::kNumPresets) + " szt.)");
        check (! p0.isBass(), "Po uruchomieniu wtyczka jest w trybie gitary");
        double lo = 1e9, hi = -1e9; bool fin = true, quiet = true, peakOk = true; String worst;
        for (int i = 0; i < eltbass::kNumPresets; ++i)
        {
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + i); const auto out = runProc (p, in, sr, 512); const int a0 = (int) sr, a1 = (int) (4.4 * sr);
            for (int k = 0; k < out.getNumSamples(); ++k) if (! std::isfinite (out.getSample (0, k))) fin = false;
            const double r = rmsDb (out.getReadPointer (0) + a0, a1 - a0), pk = Decibels::gainToDecibels (out.getMagnitude (0, a0, a1 - a0)), sil = rmsDb (out.getReadPointer (0) + (int) (5.3 * sr), (int) (0.6 * sr));
            lo = jmin (lo, r); hi = jmax (hi, r); if (pk > -0.5) { peakOk = false; worst = p.getProgramName (elt::kNumPresets + i); } if (sil > -80.0) quiet = false;
            if (i == 0) check (p.isBass(), "Wybranie brzmienia basowego wlacza tryb BAS");
        }
        check (fin, "Wszystkie brzmienia basowe: wynik bez bledow liczbowych");
        check (hi - lo < 4.0 && lo > -17.0 && hi < -9.0, "Glosnosc brzmien basowych wyrownana: od " + String (lo, 1) + " do " + String (hi, 1) + " dB");
        check (peakOk, "Brzmienia basowe nie przesterowuja wyjscia " + worst);
        check (quiet, "Bramka: po zagraniu cisza ponizej -80 dB");
        {   // bez oktawera: czysty ton 82,4 Hz nie moze dostac skladowej oktawe nizej (41,2 Hz)
            AudioBuffer<float> tone (1, (int) (sr * 3)); for (int i = 0; i < tone.getNumSamples(); ++i) tone.setSample (0, i, 0.2f * (float) std::sin (2.0 * MathConstants<double>::pi * 82.41 * i / sr));
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + 8); const auto out = runProc (p, tone, sr, 512); AudioBuffer<float> tail (1, (int) (sr * 2)); tail.copyFrom (0, 0, out, 0, (int) sr, (int) (sr * 2));
            const double f1 = bandDb (tail, sr, 76, 89), sub = bandDb (tail, sr, 36, 47);
            check (sub < f1 - 50.0, "Bez oktawera: przy dzwieku 82 Hz nic nie gra oktawe nizej (roznica " + String (f1 - sub, 0) + " dB)");
            EltronusProcessor pd; pd.applyPreset (elt::kNumPresets + 0); const auto o2 = runProc (pd, tone, sr, 512); tail.copyFrom (0, 0, o2, 0, (int) sr, (int) (sr * 2));
            check (bandDb (tail, sr, 36, 47) < bandDb (tail, sr, 76, 89) - 45.0, "Bez oktawera takze przy przesterze (roznica " + String (bandDb (tail, sr, 76, 89) - bandDb (tail, sr, 36, 47), 0) + " dB)");
            check (bandDb (tail, sr, 230, 2000) > bandDb (tail, sr, 76, 89) - 40.0, "Przester basowy dodaje harmoniczne");
        }
        {   // opoznienie takie samo jak w torze gitarowym (host kompensuje jedna wartosc)
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + 8); p.setParam ("bGate", 0.0f); p.setParam ("bComp", 0.0f); AudioBuffer<float> imp (1, 4096); imp.clear(); imp.setSample (0, 100, 0.5f);
            const auto out = runProc (p, imp, sr, 512); int first = -1; for (int i = 0; i < 4096; ++i) if (std::abs (out.getSample (0, i)) > 1.0e-4f) { first = i; break; }
            check (first == 100 + p.getLatencySamples(), "Opoznienie w trybie BAS = zgloszone hostowi (" + String (p.getLatencySamples()) + " probek)");
        }
        {   // zapis i odczyt stanu + powrot do gitary
            EltronusProcessor a; a.applyPreset (elt::kNumPresets + 2); a.setParam ("bLow", 5.5f); MemoryBlock mb; a.getStateInformation (mb);
            EltronusProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
            check (b.isBass() && std::abs (b.apvts.getRawParameterValue ("bLow")->load() - 5.5f) < 0.01f && (int) b.apvts.getRawParameterValue ("bHead")->load() == 4, "Stan projektu zapamietuje tryb BAS i jego ustawienia");
            b.applyPreset (19); check (! b.isBass(), "Wybranie brzmienia gitarowego wraca do trybu gitary");
            const auto g1 = runProc (b, guitar (sr, 2.0), sr, 512); EltronusProcessor c; c.applyPreset (19); const auto g2 = runProc (c, guitar (sr, 2.0), sr, 512);
            double d = 0; for (int i = 0; i < g1.getNumSamples(); ++i) d = jmax (d, (double) std::abs (g1.getSample (0, i) - g2.getSample (0, i)));
            check (d < 1.0e-5, "Tor gitarowy po powrocie z basu brzmi identycznie jak przedtem");
        }
        {   // wejscie i wyjscie mono
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + 1); const auto out = runProc (p, in, sr, 256, 1); check (out.getMagnitude (0, (int) sr, (int) sr) > 0.05f && std::isfinite (out.getMagnitude (0, 0, out.getNumSamples())), "Tryb BAS dziala takze na sciezce mono");
        }
        {   // stroik slyszy czysty bas
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + 0); p.prepareToPlay (sr, 512); MidiBuffer mm; std::vector<float> v (16384); for (size_t i = 0; i < v.size(); ++i) { const double t = (double) i / sr; double y = 0.2 * std::sin (2 * MathConstants<double>::pi * 30.87 * t); for (int h = 2; h <= 8; ++h) y += (0.9 / h) * std::sin (2 * MathConstants<double>::pi * 30.87 * h * t + 0.3 * h); v[i] = 0.1f * (float) y; }
            for (int k = 0; k < 3; ++k) for (int o = 0; o + 512 <= 16384; o += 512) { AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { b.setSample (0, i, v[(size_t) (o + i)]); b.setSample (1, i, v[(size_t) (o + i)]); } p.processBlock (b, mm); }
            elttuner::TunerPanel pan (p.engine.tapIn, p.engine.tunerMute); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true); for (int i = 0; i < 6; ++i) pan.analyse();
            check (std::abs (1200.0 * std::log2 (jmax (1.0f, pan.currentHz()) / 30.87)) < 4.0, "Stroik w trybie BAS: struna H0 basu 5-strunowego (30,87 Hz) -> " + String (pan.currentHz(), 2) + " Hz"); pan.setLookAndFeel (nullptr);
        }
        if (argc > 5)
        {
            EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (elt::kNumPresets + 0); std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); ed->setVisible (true); for (int i = 0; i < 10; ++i) Thread::sleep (20);
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); File o5 (argv[5]); o5.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s5 (o5.createOutputStream().release());
            check (s5 != nullptr && pg.writeImageToStream (im, *s5), "Zrzut okna w trybie BAS: " + o5.getFullPathName());
        }
    }
    {
        std::printf ("\n== 13. Niezawodnosc i szybkosc ==\n");
        // skrajne ustawienia hosta: rozne czestotliwosci i rozmiary bloku, takze blok wiekszy niz zapowiedziany
        bool fin = true, loud = true; String where;
        for (double srr : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 }) for (int bsz : { 1, 7, 64, 480, 4096 }) for (int prog : { 19, elt::kNumPresets })
        {
            if (bsz == 1 && srr > 50000.0) continue;
            const auto g = guitar (srr, 1.0); EltronusProcessor p; p.applyPreset (prog); const auto out = runProc (p, g, srr, bsz);
            for (int i = 0; i < out.getNumSamples(); ++i) if (! std::isfinite (out.getSample (0, i))) fin = false;
            if (out.getMagnitude (0, out.getNumSamples() / 2, out.getNumSamples() / 2) < 0.02f) { loud = false; where = String (srr) + "/" + String (bsz); }
        }
        check (fin && loud, "Gitara i bas graja poprawnie przy 22-192 kHz i blokach od 1 do 4096 probek " + where);
        {
            EltronusProcessor p; p.applyPreset (19); p.setPlayConfigDetails (2, 2, sr, 64); p.prepareToPlay (sr, 64); MidiBuffer mm; AudioBuffer<float> b (2, 3000); auto g = guitar (sr, 1.0);
            b.copyFrom (0, 0, g, 0, 0, 3000); b.copyFrom (1, 0, g, 0, 0, 3000); p.processBlock (b, mm);
            check (std::isfinite (b.getMagnitude (0, 3000)) && b.getMagnitude (0, 1500, 1500) > 0.02f, "Blok wiekszy niz zapowiedziany przez host (3000 zamiast 64) - bez awarii");
        }
        check (EltronusProcessor().engine.oversampling() == 8, "Nadprobkowanie domyslnie 8x");
        { EltronusProcessor a, b2, c; a.prepareToPlay (48000.0, 256); b2.prepareToPlay (96000.0, 256); c.prepareToPlay (192000.0, 256);
          check (a.engine.oversampling() == 8 && b2.engine.oversampling() == 4 && c.engine.oversampling() == 2, "Nadprobkowanie dopasowane do projektu: 48 kHz -> 8x, 96 kHz -> 4x, 192 kHz -> 2x (zawsze 384 kHz w srodku)"); }
        for (int prog : { 19, elt::kNumPresets })
        {   // smieci na wejsciu (NaN, nieskonczonosc, ogromna wartosc) - wtyczka ma grac dalej
            EltronusProcessor p; p.applyPreset (prog); p.setPlayConfigDetails (2, 2, sr, 256); p.prepareToPlay (sr, 256); MidiBuffer mm; auto g = guitar (sr, 2.0); bool ok2 = true; float tailPk = 0;
            for (int o = 0; o + 256 <= g.getNumSamples(); o += 256)
            {
                AudioBuffer<float> b (2, 256); b.copyFrom (0, 0, g, 0, o, 256); b.copyFrom (1, 0, g, 0, o, 256);
                if (o == 256 * 20) { b.setSample (0, 5, std::numeric_limits<float>::quiet_NaN()); b.setSample (1, 9, std::numeric_limits<float>::infinity()); b.setSample (0, 40, 1.0e30f); b.setSample (1, 41, -1.0e30f); }
                p.processBlock (b, mm); for (int i = 0; i < 256; ++i) if (! std::isfinite (b.getSample (0, i)) || std::abs (b.getSample (0, i)) > 1.5f) ok2 = false;
                if (o > g.getNumSamples() / 2) tailPk = jmax (tailPk, b.getMagnitude (0, 256));
            }
            check (ok2 && tailPk > 0.02f, String (prog == 19 ? "Gitara" : "Bas") + ": smieci z hosta na wejsciu (NaN, nieskonczonosc) nie psuja dzwieku, gra dalej");
        }
        {   // krecenie galkami w trakcie grania: bez trzaskow. Ton 110 Hz, skok GAIN i POZIOM co blok; mierzymy najwiekszy skok miedzy probkami wzgledem grania bez krecenia
            auto run = [&] (bool twist) { EltronusProcessor p; p.applyPreset (5); p.setParam ("gate", 0.0f); p.setParam ("level", 3.0f); p.setParam ("gain", 3.0f); p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512); MidiBuffer mm; float worst = 0, prev = 0;
                for (int blk = 0; blk < 80; ++blk) { AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { const float v = 0.05f * (float) std::sin (2.0 * MathConstants<double>::pi * 110.0 * (blk * 512 + i) / sr); b.setSample (0, i, v); b.setSample (1, i, v); }
                    if (twist && blk >= 40) { p.setParam ("level", (blk % 2) ? 3.0f : 4.5f); p.setParam ("gain", (blk % 2) ? 3.0f : 4.0f); }
                    p.processBlock (b, mm); if (blk >= 40) for (int i = 0; i < 512; ++i) { const float y = b.getSample (0, i); if (blk > 40 || i > 0) worst = jmax (worst, std::abs (y - prev)); prev = y; } else prev = b.getSample (0, 511); }
                return worst; };
            const float calm = run (false), tw = run (true);
            check (tw < calm * 3.0f + 0.01f, "Krecenie GAIN i POZIOM w trakcie grania bez trzaskow (najwiekszy skok " + String (tw, 4) + ", bez krecenia " + String (calm, 4) + ")");
        }
        {   // przelaczanie gitara <-> bas w trakcie grania: bez trzasku (miekkie wejscie)
            EltronusProcessor p; p.applyPreset (19); p.setParam ("gate", 0.0f); p.setParam ("bGate", 0.0f); p.setPlayConfigDetails (2, 2, sr, 256); p.prepareToPlay (sr, 256); MidiBuffer mm; float jump = 0, prev = 0; bool fin2 = true;
            for (int blk = 0; blk < 200; ++blk) { AudioBuffer<float> b (2, 256); for (int i = 0; i < 256; ++i) { const float v = 0.1f * (float) std::sin (2.0 * MathConstants<double>::pi * 82.4 * (blk * 256 + i) / sr); b.setSample (0, i, v); b.setSample (1, i, v); }
                if (blk == 60 || blk == 140) p.setParam ("bassMode", 1.0f); if (blk == 100 || blk == 180) p.setParam ("bassMode", 0.0f);
                p.processBlock (b, mm); const bool sw = blk == 60 || blk == 100 || blk == 140 || blk == 180; if (sw) jump = jmax (jump, std::abs (b.getSample (0, 0)), std::abs (b.getSample (0, 1) - b.getSample (0, 0))); (void) prev;
                if (! std::isfinite (b.getMagnitude (0, 256))) fin2 = false; }
            check (fin2 && jump < 0.02f, "Przelaczanie gitara/bas w trakcie grania: start od ciszy, bez trzasku (" + String (jump, 4) + ")");
        }
        {   // szybkosc: 10 s dzwieku, bloki 128 - ile procesora
            auto cpu = [&] (int prog, double srr) { EltronusProcessor p; p.applyPreset (prog); p.setPlayConfigDetails (2, 2, srr, 128); p.prepareToPlay (srr, 128); MidiBuffer mm; auto g = guitar (srr, 5.0); AudioBuffer<float> b (2, g.getNumSamples()); b.copyFrom (0, 0, g, 0, 0, g.getNumSamples()); b.copyFrom (1, 0, g, 0, 0, g.getNumSamples());
                const auto t0 = Time::getMillisecondCounterHiRes(); for (int o = 0; o + 128 <= b.getNumSamples(); o += 128) { AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, o, 128); p.processBlock (v, mm); } return (Time::getMillisecondCounterHiRes() - t0) / 5000.0 * 100.0; };
            const double g48 = cpu (19, 48000.0), g96 = cpu (19, 96000.0), b48 = cpu (elt::kNumPresets, 48000.0);
            check (g48 < 25.0 && g96 < 25.0 && b48 < 15.0, "Szybkosc (jeden rdzen): gitara 48 kHz " + String (g48, 1) + "%, gitara 96 kHz " + String (g96, 1) + "%, bas " + String (b48, 1) + "%");
        }
    }
    {
        std::printf ("\n== 14. Bramka szumow (okno z ustawieniami) ==\n");
        // "zly sprzet": szum szerokopasmowy -52 dB + przydzwiek 50/100/150 Hz -40 dB; gitara gra 0-2 s i 3-4 s, reszta to sam szum
        auto dirty = [&] (double secs) { auto g = guitar (sr, secs); Random rn (11); AudioBuffer<float> b (1, g.getNumSamples());
            for (int i = 0; i < b.getNumSamples(); ++i) { const double t = i / sr; const bool play = t < 2.0 || (t > 3.0 && t < 4.0);
                const float hum = 0.010f * (float) (std::sin (2 * MathConstants<double>::pi * 50 * t) + 0.6 * std::sin (2 * MathConstants<double>::pi * 100 * t + 1) + 0.4 * std::sin (2 * MathConstants<double>::pi * 150 * t + 2));
                b.setSample (0, i, (play ? g.getSample (0, i) : 0.0f) + 0.0025f * (rn.nextFloat() * 2 - 1) + hum); } return b; };
        const auto in14 = dirty (6.0); const int s0 = (int) (4.6 * sr), sn = (int) (1.2 * sr), p0 = (int) (0.5 * sr), pn = (int) (1.4 * sr);
        { EltronusProcessor a, b2; a.applyPreset (19); b2.applyPreset (19); check (b2.engine.gateSet.isDefault(), "Ustawienia domyslne bramki = dotychczasowa bramka");
          const auto o1 = runProc (a, guitar (sr, 3.0), sr, 512); b2.engine.gateSet.set (-90, 0.8f, 40, 45, 4, 110, 0, 0); const auto o2 = runProc (b2, guitar (sr, 3.0), sr, 512);
          double d = 0; for (int i = 0; i < o1.getNumSamples(); ++i) d = jmax (d, (double) std::abs (o1.getSample (0, i) - o2.getSample (0, i))); check (d < 1.0e-6, "Brzmienia presetow bez zmian po wymianie bramki"); }
        double silStd, silBad, playStd, playBad;
        { EltronusProcessor p; p.applyPreset (19); const auto o = runProc (p, in14, sr, 512); silStd = rmsDb (o.getReadPointer (0) + s0, sn); playStd = rmsDb (o.getReadPointer (0) + p0, pn); }
        { EltronusProcessor p; p.applyPreset (19); const auto& q = eltgate::kQuick[3]; p.engine.gateSet.set (q.range, q.atk, q.hold, q.rel, q.hyst, q.hp, q.den, q.hum); p.setParam ("gate", elt::GateSettings::dbToKnob (q.thrDb));
          const auto o = runProc (p, in14, sr, 512); silBad = rmsDb (o.getReadPointer (0) + s0, sn); playBad = rmsDb (o.getReadPointer (0) + p0, pn); }
        check (silStd > -40.0, "Zly sprzet (szum + przydzwiek 50 Hz), bramka standardowa: w pauzie slychac halas " + String (silStd, 1) + " dB (punkt odniesienia)");
        check (silBad < -85.0, "Ustawienie \"Zly sprzet - mocna\": w pauzie cisza " + String (silBad, 1) + " dB");
        check (std::abs (playBad - playStd) < 2.5, "...a granie zostaje tak samo glosne (" + String (playBad, 1) + " wobec " + String (playStd, 1) + " dB)");
        {   // filtr przydzwieku: sam brum 50 Hz + harmoniczne przy wylaczonej bramce
            auto humOnly = [&] (int hm) { elt::NoiseGate g; elt::GateSettings gs; gs.set (-90, 0.8f, 40, 45, 4, 110, 0, hm); g.prepare (sr); std::vector<float> x ((size_t) (sr * 2));
                for (size_t i = 0; i < x.size(); ++i) { const double t = (double) i / sr; x[i] = 0.05f * (float) (std::sin (2 * MathConstants<double>::pi * 50 * t) + std::sin (2 * MathConstants<double>::pi * 100 * t) + std::sin (2 * MathConstants<double>::pi * 150 * t)); }
                g.process (x.data(), (int) x.size(), -80.0f, gs); return rmsDb (x.data() + (int) sr, (int) sr); };
            const double h0 = humOnly (0), h50 = humOnly (1), h60 = humOnly (2);
            check (h50 < h0 - 40.0, "Filtr przydzwieku 50 Hz tlumi brum o " + String (h0 - h50, 0) + " dB (takze gdy bramka otwarta)"); check (h60 > h50 + 20.0, "Filtr 60 Hz nie rusza 50 Hz (to dwa rozne ustawienia)");
            // ...i nie psuje gitary: ton 82 Hz (struna E) traci malo
            elt::NoiseGate g; elt::GateSettings gs; gs.set (-90, 0.8f, 40, 45, 4, 110, 0, 1); g.prepare (sr); std::vector<float> x ((size_t) (sr * 2)); for (size_t i = 0; i < x.size(); ++i) x[i] = 0.1f * (float) std::sin (2 * MathConstants<double>::pi * 82.41 * (double) i / sr);
            const double before = rmsDb (x.data() + (int) sr, (int) sr); g.process (x.data(), (int) x.size(), -80.0f, gs); const double after = rmsDb (x.data() + (int) sr, (int) sr);
            check (before - after < 1.5, "Filtr przydzwieku prawie nie rusza struny E (82 Hz): strata " + String (before - after, 2) + " dB");
            std::vector<float> y ((size_t) (sr * 2)); for (size_t i = 0; i < y.size(); ++i) y[i] = 0.1f * (float) std::sin (2 * MathConstants<double>::pi * 61.74 * (double) i / sr);
            const double b61 = rmsDb (y.data() + (int) sr, (int) sr); elt::NoiseGate g2; g2.prepare (sr); g2.process (y.data(), (int) y.size(), -80.0f, gs); check (b61 - rmsDb (y.data() + (int) sr, (int) sr) < 1.5, "...ani struny H (62 Hz): strata " + String (b61 - rmsDb (y.data() + (int) sr, (int) sr), 2) + " dB");
        }
        {   // redukcja czesciowa: szum sciszony o zadana wartosc, nie uciety
            elt::NoiseGate g; elt::GateSettings gs; gs.set (-20, 0.8f, 40, 45, 4, 110, 0, 0); g.prepare (sr); Random rn (3); std::vector<float> x ((size_t) (sr * 2)); for (auto& v : x) v = 0.001f * (rn.nextFloat() * 2 - 1);
            const double before = rmsDb (x.data() + (int) sr, (int) sr); g.process (x.data(), (int) x.size(), -50.0f, gs); const double red = before - rmsDb (x.data() + (int) sr, (int) sr);
            check (std::abs (red - 20.0) < 1.0, "Redukcja -20 dB scisza szum o " + String (red, 1) + " dB (zamiast calkowitej ciszy)");
        }
        {   // czasy: podtrzymanie i zanikanie
            auto closeMs = [&] (float hold, float rel) { elt::NoiseGate g; elt::GateSettings gs; gs.set (-90, 0.8f, hold, rel, 4, 110, 0, 0); g.prepare (sr); std::vector<float> x ((size_t) (sr * 3)); for (size_t i = 0; i < x.size(); ++i) x[i] = (i < (size_t) sr ? 0.2f : 0.0005f) * (float) std::sin (2 * MathConstants<double>::pi * 440.0 * (double) i / sr);
                g.process (x.data(), (int) x.size(), -50.0f, gs); for (size_t i = (size_t) sr; i + 48 < x.size(); i += 48) { float pk = 0; for (int k = 0; k < 48; ++k) pk = jmax (pk, std::abs (x[i + (size_t) k])); if (pk < 0.0005f * 0.1f) return (double) (i - (size_t) sr) * 1000.0 / sr; } return 9999.0; };
            const double fast = closeMs (0, 10), slow = closeMs (300, 600);
            check (fast < 80.0 && slow > 600.0 && slow < 3000.0, "Podtrzymanie i zanikanie dzialaja: szybkie zamkniecie po " + String (fast, 0) + " ms, wolne po " + String (slow, 0) + " ms");
        }
        {   // odszumianie gory: przy wygasajacym dzwieku mniej syku powyzej 5 kHz, a glosne granie bez zmian
            auto hiss = [&] (float den, float amp) { elt::NoiseGate g; elt::GateSettings gs; gs.set (-90, 0.8f, 40, 45, 4, 110, den, 0); g.prepare (sr); Random rn (5); AudioBuffer<float> b (1, (int) (sr * 2));
                for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, amp * (float) std::sin (2 * MathConstants<double>::pi * 220.0 * i / sr) + 0.0008f * (rn.nextFloat() * 2 - 1));
                g.process (b.getWritePointer (0), b.getNumSamples(), -50.0f, gs); return bandDb (b, sr, 5000, 12000); };
            const double q0 = hiss (0, 0.006f), q8 = hiss (8, 0.006f), l0 = hiss (0, 0.3f), l8 = hiss (8, 0.3f);
            check (q8 < q0 - 10.0 && std::abs (l8 - l0) < 1.0, "Odszumianie gory: przy cichym wybrzmiewaniu syk nizszy o " + String (q0 - q8, 0) + " dB, przy glosnym graniu bez zmian (" + String (l0 - l8, 1) + " dB)");
        }
        {   // nauka szumu
            elt::NoiseGate g; elt::GateSettings gs; g.prepare (sr); Random rn (9); std::vector<float> x ((size_t) (sr * 3)); for (auto& v : x) v = 0.004f * (rn.nextFloat() * 2 - 1);
            g.process (x.data(), 512, -60.0f, gs); gs.startLearn (2.0); g.process (x.data() + 512, (int) x.size() - 512, -60.0f, gs);
            check (gs.learnDone.load() == 1 && gs.learnedDb.load() > -58.0f && gs.learnedDb.load() < -46.0f, "Nauka szumu: zmierzony szum " + String (gs.learnedDb.load(), 1) + " dB (prawdziwy szczyt ok. -48 dB)");
        }
        {   // zapis w stanie wtyczki + tryb BAS korzysta z tej samej bramki
            EltronusProcessor a; a.engine.gateSet.set (-24, 3, 100, 300, 6, 200, 4, 1); MemoryBlock mb; a.getStateInformation (mb); EltronusProcessor b2; b2.setStateInformation (mb.getData(), (int) mb.getSize());
            check (std::abs (b2.engine.gateSet.rangeDb.load() + 24.0f) < 0.1f && b2.engine.gateSet.hum.load() == 1 && std::abs (b2.engine.gateSet.releaseMs.load() - 300.0f) < 0.1f, "Ustawienia bramki zapisuja sie w projekcie");
            EltronusProcessor old; MemoryBlock m2; old.getStateInformation (m2); auto x = AudioProcessor::getXmlFromBinary (m2.getData(), (int) m2.getSize()); x->removeAttribute ("gate"); b2.setStateXml (*x); check (b2.engine.gateSet.isDefault(), "Projekt ze starszej wersji (bez ustawien bramki) = bramka standardowa");
            EltronusProcessor pb; pb.applyPreset (elt::kNumPresets); const auto& q = eltgate::kQuick[3]; pb.engine.gateSet.set (q.range, q.atk, q.hold, q.rel, q.hyst, q.hp, q.den, q.hum); pb.setParam ("bGate", elt::GateSettings::dbToKnob (q.thrDb));
            const auto o = runProc (pb, in14, sr, 512); check (rmsDb (o.getReadPointer (0) + s0, sn) < -85.0, "Tryb BAS: ta sama bramka wycisza zly sprzet (" + String (rmsDb (o.getReadPointer (0) + s0, sn), 1) + " dB w pauzie)");
        }
        if (argc > 6)
        {
            EltronusProcessor p; p.applyPreset (19); const auto& q = eltgate::kQuick[3]; p.engine.gateSet.set (q.range, q.atk, q.hold, q.rel, q.hyst, q.hp, q.den, q.hum); p.setParam ("gate", elt::GateSettings::dbToKnob (q.thrDb)); runProc (p, in14, sr, 512);
            eltgate::GatePanel pan (p.engine.gateSet, [&p] { return elt::GateSettings::knobToDb (p.apvts.getRawParameterValue ("gate")->load()); }, [&p] (float db) { p.setParam ("gate", elt::GateSettings::dbToKnob (db)); });
            eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true); auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f); File o6 (argv[6]); o6.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s6 (o6.createOutputStream().release());
            check (s6 != nullptr && pg.writeImageToStream (im, *s6), "Zrzut okna bramki: " + o6.getFullPathName()); pan.setLookAndFeel (nullptr);
        }
    }
    {
        std::printf ("\n== 15. Zmiana urzadzenia dzwiekowego (osobny program) ==\n");
        // karta dzwiekowa moze zglosic dziwne wartosci (0 Hz gdy nie da sie jej otworzyc, 0 probek, ogromny bufor), a program ma to przezyc
        EltronusProcessor p; p.applyPreset (19); std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); MidiBuffer mm; bool fin = true; int runs = 0;
        const double rates[] = { 48000.0, 0.0, 44100.0, -1.0, 8000.0, 11025.0, 96000.0, 384000.0, 1.0e9, 22050.0, 192000.0, 48000.0 }; const int blocks[] = { 512, 0, 1, 64, 16384, -5, 480, 100000, 256 };
        for (double srr : rates) for (int bsz : blocks)
        {
            p.setPlayConfigDetails (2, 2, srr > 0 ? srr : 44100.0, jmax (1, bsz)); p.prepareToPlay (srr, bsz); p.refreshCab(); ++runs;
            for (int prog : { 19, elt::kNumPresets, 5 })
            {
                p.applyPreset (prog); p.refreshCab(); const int n = jlimit (1, 5000, bsz <= 0 ? 333 : bsz + 7);          // host podaje tez inny rozmiar niz zapowiedzial
                AudioBuffer<float> b (2, n); for (int i = 0; i < n; ++i) { b.setSample (0, i, 0.2f * (float) std::sin (0.05 * i)); b.setSample (1, i, 0.2f * (float) std::sin (0.05 * i)); }
                p.processBlock (b, mm); if (! std::isfinite (b.getMagnitude (0, n))) fin = false;
                AudioBuffer<float> mono (1, n); mono.clear(); p.processBlock (mono, mm); AudioBuffer<float> none (0, n); p.processBlock (none, mm);
            }
            p.releaseResources();
        }
        check (fin, "Wtyczka przezywa " + String (runs) + " zmian urzadzenia, takze z blednymi wartosciami (0 Hz, 0 probek, 1 000 000 000 Hz)");
        { EltronusProcessor q; AudioBuffer<float> b (2, 256); b.clear(); b.setSample (0, 3, 0.5f); q.processBlock (b, mm); check (std::isfinite (b.getMagnitude (0, 256)), "Granie zanim karta dzwiekowa zostala otwarta: bez awarii"); }
        ed.reset();
    }
    {
        std::printf ("\n== 17. Pedalboard, limiter, STAY BRUTAL ==\n");
        auto rmsOf = [&] (const AudioBuffer<float>& b) { return (double) Decibels::gainToDecibels (b.getRMSLevel (0, (int) sr, (int) (3 * sr)), -120.0f); };
        auto diff = [&] (const AudioBuffer<float>& a, const AudioBuffer<float>& b) { double d = 0; for (int i = (int) sr; i < (int) (4 * sr); ++i) d = jmax (d, (double) std::abs (a.getSample (0, i) - b.getSample (0, i))); return d; };
        EltronusProcessor p0; check (! p0.engine.pedals.anyOn(), "Na starcie wszystkie kostki sa wylaczone (stare brzmienia bez zmian)");
        const auto base = runProc (p0, in, sr, 512);
        { EltronusProcessor p1; p1.engine.pedals.set (eltfx::pdOd, 0, 9.0f); p1.engine.pedals.set (eltfx::pdDelay, 2, 10.0f); const auto o = runProc (p1, in, sr, 512); check (diff (base, o) < 1.0e-6, "Krecenie galkami wylaczonej kostki nic nie zmienia w dzwieku"); }
        for (int pd = 0; pd < eltfx::pdCount; ++pd)
        {
            EltronusProcessor p1; p1.engine.pedals.setOn (pd, true); if (pd == eltfx::pdLimiter) { p1.engine.pedals.set (pd, 0, 6.0f); p1.engine.pedals.set (pd, 1, 5.0f); } if (pd == eltfx::pdEq7) { p1.engine.pedals.set (pd, 3, 9.0f); p1.engine.pedals.set (pd, 0, 2.0f); }
            const auto o = runProc (p1, in, sr, 512); const bool fin = std::isfinite (o.getMagnitude (0, 0, o.getNumSamples()));
            check (fin && diff (base, o) > 1.0e-3 && o.getMagnitude (0, 0, o.getNumSamples()) <= 1.5f && rmsOf (o) > -40.0, String::fromUTF8 (eltfx::kPedals[pd].name) + String::fromUTF8 (": działa (głośność ") + String (rmsOf (o), 1) + " dB, bez kostki " + String (rmsOf (base), 1) + " dB)");
        }
        {   // limiter: szczyt nigdy ponad sufit, takze przy duzym wzmocnieniu i wszystkich kostkach
            for (float ceilKnob : { 10.0f, 7.0f, 3.0f })
            {
                EltronusProcessor p1; for (int pd = 0; pd < eltfx::pdCount; ++pd) p1.engine.pedals.setOn (pd, true); p1.engine.pedals.set (eltfx::pdLimiter, 0, 10.0f); p1.engine.pedals.set (eltfx::pdLimiter, 1, ceilKnob);
                const auto o = runProc (p1, in, sr, 512); const double pk = Decibels::gainToDecibels (o.getMagnitude (0, 0, o.getNumSamples())), want = eltfx::Board::ceilDb (ceilKnob);
                check (pk <= want + 0.05 && pk > want - 3.0, "Limiter trzyma sufit " + String (want, 1) + " dB (szczyt " + String (pk, 2) + " dB), wszystkie kostki wlaczone, wzmocnienie na maks");
            }
        }
        {   // rodzaje poglosu i echa: kazdy brzmi inaczej, ogon poglosu dluzszy w katedrze niz w studiu
            AudioBuffer<float> imp (1, (int) (sr * 6)); imp.clear(); for (int i = 0; i < 2000; ++i) imp.setSample (0, (int) sr + i, 0.3f * (float) std::sin (0.09 * i));
            auto tail = [&] (int pd, int type) { EltronusProcessor p1; p1.setParam ("gate", 0.0f); p1.engine.pedals.setOn (pd, true); p1.engine.pedals.setType (pd, type); p1.engine.pedals.set (pd, 2, 8.0f); const auto o = runProc (p1, imp, sr, 512);
                                                 return std::make_pair ((double) Decibels::gainToDecibels (o.getRMSLevel (0, (int) (sr * 2.0), (int) (sr * 1.0)), -140.0f), (double) Decibels::gainToDecibels (o.getRMSLevel (0, (int) (sr * 1.1), (int) (sr * 0.4)), -140.0f)); };
            std::vector<double> late, early; bool ok2 = true; String txt;
            for (int t = 0; t < eltfx::kNumReverbTypes; ++t) { const auto r = tail (eltfx::pdReverb, t); late.push_back (r.first); early.push_back (r.second); if (! std::isfinite (r.first) || r.second < -70.0) ok2 = false; txt << " " << String (r.first, 0); }
            check (ok2 && late[4] > late[0] + 12.0 && late[3] > late[5] + 6.0, String::fromUTF8 ("Pogłos: 6 rodzajów, ogon po sekundzie [dB]:") + txt + " (katedra i hala dlugie, studio i sala prob krotkie)");
            const auto d0 = tail (eltfx::pdDelay, 0), d1 = tail (eltfx::pdDelay, 1), d2 = tail (eltfx::pdDelay, 2);
            check (std::isfinite (d0.first) && std::isfinite (d1.first) && d2.first < d0.first - 6.0, "Echo: 3 rodzaje (slapback gasnie szybciej: " + String (d2.first, 0) + " dB wobec " + String (d0.first, 0) + " dB)");
            eltfx::Settings a; a.setType (eltfx::pdReverb, 4); a.setType (eltfx::pdDelay, 1); eltfx::Settings b; b.fromString (a.toString()); eltfx::Settings c; c.fromString ("1|012|345|0,5,5,5,0|0,3,5,6,0|0,10,10,10,4|0,3,5,4,0|0,4.5,3.5,3,0|0,5,5,2.5,0|1,0,9,4,0");
            check (b.type[eltfx::pdReverb].load() == 4 && b.type[eltfx::pdDelay].load() == 1 && c.type[eltfx::pdReverb].load() == 0 && c.on[eltfx::pdLimiter].load(), "Rodzaj poglosu i echa zapisuje sie; stary zapis bez rodzaju tez sie wczytuje");
        }
        {   // 0.9.12: 16 nowych kostek - glosnosc w rozsadnych granicach, deska, kolejnosc, zapis
            String lv; bool okLv = true;
            for (int pd = eltfx::pdMetal; pd < eltfx::pdCount; ++pd)
            {
                EltronusProcessor p1; p1.engine.pedals.setOn (pd, true); const auto o = runProc (p1, in, sr, 512); const double r = rmsOf (o), b0 = rmsOf (base);
                if (std::abs (r - b0) > 6.0) okLv = false; lv << " " << String (r - b0, 1);
            }
            check (okLv, "Nowe kostki na ustawieniach domyslnych nie zmieniaja glosnosci o wiecej niz 6 dB (roznice:" + lv + ")");
            eltfx::Settings z; check (z.placed[eltfx::pdComp].load() && ! z.placed[eltfx::pdMetal].load() && z.placed[eltfx::pdLimiter].load(), "Na desce startowo 6 dotychczasowych kostek + limiter, nowe czekaja w szufladzie");
            z.setOn (eltfx::pdMetal, true); z.setOn (eltfx::pdFlanger, true); z.set (eltfx::pdEq7, 3, 8.0f); z.setPlaced (eltfx::pdEq7, true); z.setType (eltfx::pdHarm, 5); z.setType (eltfx::pdSpace, 2);
            for (int i = 0; i < 20; ++i) z.move (eltfx::pdMetal, -1); z.move (eltfx::pdFlanger, -1);
            eltfx::Settings y; y.fromString (z.toString());
            check (y.toString() == z.toString() && y.orderPre[0].load() == eltfx::pdMetal && y.on[eltfx::pdFlanger].load() && y.placed[eltfx::pdEq7].load() && ! y.on[eltfx::pdEq7].load() && std::abs (y.v[eltfx::pdEq7][3].load() - 8.0f) < 0.01f && y.type[eltfx::pdHarm].load() == 5, "Nowe kostki: deska, kolejnosc, galki i rodzaje zapisuja sie i wczytuja");
            z.setPlaced (eltfx::pdMetal, false); check (! z.on[eltfx::pdMetal].load() && ! z.placed[eltfx::pdMetal].load(), "Zdjecie kostki z deski wylacza ja");
            eltfx::Settings bad; for (auto* t : { "2|99,1,1,x|,,|7:1:1:0:5,5", "2|||", "2|0,1,2|3,4,5|500:1:1:1:1|7:1", "3|a|b|c" }) bad.fromString (t);
            bool perm = true; { std::set<int> a; for (auto& o : bad.orderPre) a.insert (o.load()); std::set<int> b; for (auto& o : bad.orderPost) b.insert (o.load()); perm = a.size() == (size_t) eltfx::kNumPre && b.size() == (size_t) eltfx::kNumPost; }
            check (perm, "Uszkodzony zapis nowych kostek nie psuje kolejnosci");
            // oktawer: przy dzwieku 110 Hz pojawia sie 55 Hz
            { eltfx::Board bd; eltfx::Settings st; bd.prepare (sr); st.setOn (eltfx::pdOct, true); st.set (eltfx::pdOct, 2, 0.0f); std::vector<float> v ((size_t) sr); for (size_t i = 0; i < v.size(); ++i) v[i] = 0.3f * (float) std::sin (2.0 * MathConstants<double>::pi * 110.0 * (double) i / sr);
              bd.processPre (v.data(), (int) v.size(), st); double c55 = 0, s55 = 0, c110 = 0, s110 = 0; for (size_t i = v.size() / 2; i < v.size(); ++i) { const double t = (double) i / sr; c55 += v[i] * std::cos (2 * MathConstants<double>::pi * 55 * t); s55 += v[i] * std::sin (2 * MathConstants<double>::pi * 55 * t); c110 += v[i] * std::cos (2 * MathConstants<double>::pi * 110 * t); s110 += v[i] * std::sin (2 * MathConstants<double>::pi * 110 * t); }
              check (std::hypot (c55, s55) > 3.0 * std::hypot (c110, s110), "Oktawer: z dzwieku 110 Hz robi 55 Hz (oktawa nizej)"); }
            // harmonizer: kwinta w gore z 220 Hz daje okolo 330 Hz
            { eltfx::Board bd; eltfx::Settings st; bd.prepare (sr); st.setOn (eltfx::pdHarm, true); st.setType (eltfx::pdHarm, 5); st.set (eltfx::pdHarm, 0, 10.0f); std::vector<float> v ((size_t) sr * 2), d; for (size_t i = 0; i < v.size(); ++i) v[i] = 0.3f * (float) std::sin (2.0 * MathConstants<double>::pi * 220.0 * (double) i / sr); d = v;
              bd.processPre (v.data(), (int) v.size(), st); auto mag = [&] (double f) { double c = 0, q = 0; for (size_t i = v.size() / 2; i < v.size(); ++i) { const double t = (double) i / sr; c += (v[i] - d[i]) * std::cos (2 * MathConstants<double>::pi * f * t); q += (v[i] - d[i]) * std::sin (2 * MathConstants<double>::pi * f * t); } return std::hypot (c, q); };
              double best = 0, bf = 0; for (double f = 322.0; f <= 338.0; f += 0.25) { const double m = mag (f); if (m > best) { best = m; bf = f; } }
              check (best > 2.5 * mag (220.0) && best > 4.0 * mag (440.0) && std::abs (1200.0 * std::log2 (bf / 329.63)) < 12.0, "Harmonizer: kwinta w gore z 220 Hz daje " + String (bf, 1) + " Hz (powinno byc 329,6; odchylka " + String (1200.0 * std::log2 (bf / 329.63), 0) + " centow)"); }
            // tlumik szumow: cichy szum znika, glosny dzwiek przechodzi
            { eltfx::Board bd; eltfx::Settings st; bd.prepare (sr); st.setOn (eltfx::pdNs, true); Random rn (5); std::vector<float> q ((size_t) sr), ld ((size_t) sr); for (auto& x : q) x = 0.0008f * (rn.nextFloat() * 2 - 1); for (size_t i = 0; i < ld.size(); ++i) ld[i] = 0.2f * (float) std::sin (0.05 * (double) i);
              bd.processPre (q.data(), (int) q.size(), st); bd.processPre (ld.data(), (int) ld.size(), st); float qm = 0, lm = 0; for (size_t i = q.size() / 2; i < q.size(); ++i) { qm = jmax (qm, std::abs (q[i])); lm = jmax (lm, std::abs (ld[i])); }
              check (qm < 1.0e-5f && lm > 0.19f, "Tlumik szumow: cichy szum wyciety, glosne granie przechodzi"); }
            // wszystkie 23 kostki naraz, rozne karty
            bool fin = true; for (double s2 : { 22050.0, 48000.0, 192000.0 }) for (int bsz : { 1, 96, 4096 }) for (int ch : { 1, 2 })
            { EltronusProcessor p1; for (int pd = 0; pd < eltfx::pdCount; ++pd) p1.engine.pedals.setOn (pd, true); const auto g2 = guitar (s2, 0.5); const auto o = runProc (p1, g2, s2, bsz, ch); const float m = o.getMagnitude (0, 0, o.getNumSamples()); if (! std::isfinite (m) || m > 1.0f) fin = false; }
            check (fin, "Wszystkie 23 kostki naraz: stabilnie przy 22-192 kHz, blokach 1-4096, mono i stereo");
            { EltronusProcessor p1; for (int pd = 0; pd < eltfx::pdCount; ++pd) { p1.engine.pedals.setOn (pd, true); for (int k = 0; k < eltfx::kPedals[pd].nKnobs; ++k) p1.engine.pedals.set (pd, k, 10.0f); } const auto o = runProc (p1, in, sr, 512); const float m = o.getMagnitude (0, 0, o.getNumSamples());
              check (std::isfinite (m) && m <= 1.0f, "Wszystkie kostki i wszystkie galki na maksa: bez awarii, limiter trzyma (szczyt " + String (Decibels::gainToDecibels (m), 1) + " dB)"); }
        }
        {   // tryb BAS z kostkami
            EltronusProcessor p1; p1.applyPreset (elt::kNumPresets); for (int pd = 0; pd < eltfx::pdCount; ++pd) p1.engine.pedals.setOn (pd, true); const auto o = runProc (p1, in, sr, 256);
            check (std::isfinite (o.getMagnitude (0, 0, o.getNumSamples())) && o.getMagnitude (0, 0, o.getNumSamples()) <= 1.0f, "Kostki dzialaja tez w trybie BAS");
        }
        {   // zapis i odczyt, kolejnosc
            EltronusProcessor a; a.engine.pedals.setOn (eltfx::pdSaw, true); a.engine.pedals.set (eltfx::pdDelay, 0, 7.3f); a.engine.pedals.move (eltfx::pdSaw, -1); a.engine.pedals.move (eltfx::pdSaw, -1); a.engine.pedals.move (eltfx::pdReverb, -1);
            MemoryBlock mb; a.getStateInformation (mb); EltronusProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
            check (b.engine.pedals.on[eltfx::pdSaw].load() && ! b.engine.pedals.on[eltfx::pdOd].load() && std::abs (b.engine.pedals.v[eltfx::pdDelay][0].load() - 7.3f) < 0.01f && b.engine.pedals.orderPre[0].load() == eltfx::pdSaw && b.engine.pedals.orderPost[1].load() == eltfx::pdReverb,
                   "Kostki zapisuja sie z projektem (wlaczenie, galki, kolejnosc): " + b.engine.pedals.toString());
            eltfx::Settings z; z.fromString ("bzdura|||,,,"); z.fromString (""); check (! z.anyOn() && z.orderPre[0].load() == eltfx::pdComp, "Uszkodzony zapis kostek nie psuje ustawien");
        }
        {   // rozne karty: 44.1/96/192 kHz, male bloki
            bool fin = true; for (double s2 : { 22050.0, 44100.0, 96000.0, 192000.0 }) for (int bsz : { 1, 64, 4096 })
            { EltronusProcessor p1; for (int pd = 0; pd < eltfx::pdCount; ++pd) p1.engine.pedals.setOn (pd, true); const auto g2 = guitar (s2, 0.5); const auto o = runProc (p1, g2, s2, bsz); if (! std::isfinite (o.getMagnitude (0, 0, o.getNumSamples())) || o.getMagnitude (0, 0, o.getNumSamples()) > 1.0f) fin = false; }
            check (fin, "Wszystkie kostki naraz: stabilnie przy 22-192 kHz i blokach 1-4096");
        }
        {   // STAY BRUTAL
            EltronusProcessor p1; const int sb = elt::kNumPresets - 1; p1.applyPreset (sb); const auto o = runProc (p1, in, sr, 512);
            check (p1.getProgramName (sb).startsWith ("STAY BRUTAL") && (int) p1.apvts.getRawParameterValue ("cab")->load() == 11 && String::fromUTF8 (elt::cabDefs()[11].name).startsWith ("STAY BRUTAL"), "Preset i kolumna STAY BRUTAL sa na liscie");
            const double r = rmsOf (o), pk = Decibels::gainToDecibels (o.getMagnitude (0, 0, o.getNumSamples()));
            EltronusProcessor pn; pn.applyPreset (19); const double rn = rmsOf (runProc (pn, in, sr, 512));
            check (std::abs (r - rn) < 1.5 && pk < -0.3, "STAY BRUTAL: glosnosc jak inne brzmienia (" + String (r, 1) + " dB, NOKAUT " + String (rn, 1) + " dB), szczyt " + String (pk, 1) + " dB");
        }
        if (argc > 7)
        {
            EltronusProcessor p1; p1.engine.pedals.setOn (eltfx::pdComp, true); p1.engine.pedals.setOn (eltfx::pdSaw, true); p1.engine.pedals.setOn (eltfx::pdReverb, true); p1.engine.pedals.setOn (eltfx::pdLimiter, true);
            p1.engine.pedals.setOn (eltfx::pdMetal, true); p1.engine.pedals.setPlaced (eltfx::pdEq7, true); p1.engine.pedals.setOn (eltfx::pdOct, true); p1.engine.pedals.setOn (eltfx::pdFlanger, true); p1.engine.pedals.setOn (eltfx::pdSpace, true); p1.engine.pedals.setPlaced (eltfx::pdHarm, true);
            eltpedal::PedalPanel pan (p1.engine.pedals); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true); auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f);
            File o7 (argv[7]); o7.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s7 (o7.createOutputStream().release()); check (s7 != nullptr && pg.writeImageToStream (im, *s7), "Zrzut pedalboardu zapisany"); pan.setLookAndFeel (nullptr);
        }
    }
    {
        std::printf ("\n== 18. Automatyczne otwieranie karty dzwiekowej ==\n");
        AudioDeviceManager dm; dm.initialise (2, 2, nullptr, true); const String before = dm.getCurrentAudioDeviceType();
        const auto none = eltaudio::openBest (dm, { "nie-ma-takiej-karty-xyz" });
        check (! none.ok && none.tries == 0 && dm.getCurrentAudioDeviceType() == before && eltaudio::describe (none, false).isNotEmpty(), "Brak szukanej karty: nic nie zmienione, jest czytelny komunikat");
        const auto any = eltaudio::openBest (dm, {}); const String txt = eltaudio::describe (any, any.tries > 0);
        check (txt.isNotEmpty() && (any.ok ? dm.getCurrentAudioDevice() != nullptr : true), String ("Dowolna karta: ") + (any.ok ? "otwarta (" + any.type + ", bufor " + String (any.buffer) + ")" : "brak dzialajacej karty w tym srodowisku, bez awarii, prob: " + String (any.tries)));
        dm.closeAudioDevice();
    }
    {
        std::printf ("\n== 19. Czy slychac gitare przy kazdej czestotliwosci karty i kazdym buforze ==\n");
        for (int prog : { 19, elt::kNumPresets - 1, 0, elt::kNumPresets })
        {
            String txt; bool allOk = true;
            for (double s2 : { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 }) for (int bsz : { 32, 64, 480, 1024 }) for (int ch : { 1, 2 })
            {
                EltronusProcessor p1; p1.applyPreset (prog); const auto g2 = guitar (s2, 2.0); const auto o = runProc (p1, g2, s2, bsz, ch);
                const double r = Decibels::gainToDecibels (o.getRMSLevel (0, (int) s2, (int) (s2 * 0.9)), -140.0f); if (r < -30.0 || ! std::isfinite (r)) { allOk = false; txt << " [" << String (s2 / 1000.0, 1) << " kHz, bufor " << bsz << ", kanaly " << ch << ": " << String (r, 0) << " dB, napraw: " << p1.engine.recoveries << "]"; }
            }
            EltronusProcessor pn; check (allOk, pn.getProgramName (prog).substring (0, 30) + ": slychac przy 44,1-192 kHz, buforach 32-1024, mono i stereo" + txt);
        }
    }
    {
        std::printf ("\n== 20. AUDYT: zepsute i zlosliwe dane (projekt, preset, plik IR), skrajne ustawienia, praca ciagla ==\n");
        auto runOk = [] (EltronusProcessor& q, double s2 = 48000.0, int bsz = 256, int blocks = 3) -> bool
        {
            q.prepareToPlay (s2, bsz); q.refreshCab(); AudioBuffer<float> b (2, bsz); MidiBuffer mb; Random rr (7); bool fine = true;
            for (int k = 0; k < blocks; ++k)
            {
                for (int c = 0; c < 2; ++c) for (int i = 0; i < bsz; ++i) b.setSample (c, i, 0.4f * std::sin (0.02f * (float) (i + k * bsz)) + 0.1f * (rr.nextFloat() - 0.5f));
                q.processBlock (b, mb);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < bsz; ++i) { const float v = b.getSample (c, i); if (! std::isfinite (v) || std::abs (v) > 1.51f) fine = false; }
            }
            return fine;
        };
        // wzorcowy stan
        std::unique_ptr<XmlElement> base; { EltronusProcessor p0; p0.applyPreset (elt::kNumPresets - 1); for (int pd = 0; pd < eltfx::pdCount; ++pd) p0.engine.pedals.setOn (pd, true); MemoryBlock mb; p0.getStateInformation (mb); base = AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize()); }
        check (base != nullptr, "Stan wtyczki da sie odczytac jako XML");
        const char* evil[] = { "nan", "-nan", "inf", "-inf", "1e30", "-1e30", "1e-40", "", "abc", "999999999999999999999", "-999999999999999999999", "0x7fffffff", "1,5", "\xff\xfe", "%s%s%n" };
        {   // a) kazdy parametr z kazda zla wartoscia
            int n = 0, badN = 0;
            for (auto* e : evil)
            {
                XmlElement x (*base); for (auto* c : x.getChildIterator()) c->setAttribute ("value", String::fromUTF8 (e));
                x.setAttribute ("program", String::fromUTF8 (e));
                EltronusProcessor q; q.setStateXml (x); ++n; if (! runOk (q)) ++badN;
                for (auto* ap : q.getParameters()) if (! std::isfinite (ap->getValue())) ++badN;
            }
            check (badN == 0, "Zle liczby we wszystkich parametrach projektu (NaN, nieskonczonosc, smieci): dzwiek poprawny, " + String (n) + " prob, bledow " + String (badN));
        }
        {   // b) zle teksty ustawien korektora, bramki i pedalboardu
            StringArray hostile { "nan|nan,nan,nan,nan,nan|inf,inf,inf,inf,inf", "1|-1,1e30,-1e30,0,1", "2|99,-5,1000,7,7,7|8,8,8,-1|9999:1:1:99:nan,inf,-inf,1e30", "2|||0:1:1:0:", "1|", "|||||||||||||||||||||", "2|0,1,2|3,4,5|-1:1:1:1:5|23:1:1:1:5|22:1:1:2147483647:5,5,5,5,5,5,5,5,5,5,5,5,5,5", "1|nan|nan|nan|nan|nan|nan|nan|nan", "1|1e30|1e30|1e30|1e30|1e30|1e30|1e30|2147483648" };
            { String big; for (int i = 0; i < 20000; ++i) big << "9:1:1:9:9,9,9,9|"; hostile.add ("2|1|2|" + big); String commas; for (int i = 0; i < 50000; ++i) commas << ","; hostile.add (commas); }
            { Random rr (11); for (int k = 0; k < 300; ++k) { String t; const int len = rr.nextInt (120); for (int i = 0; i < len; ++i) t << String::charToString ((juce_wchar) ("0123456789|,:.-enaif "[rr.nextInt (22)])); hostile.add (t); } }
            int badN = 0;
            for (auto& h : hostile) for (auto* attr : { "eq", "gate", "pedals" })
            { XmlElement x (*base); x.setAttribute (attr, h); EltronusProcessor q; q.setStateXml (x); if (! runOk (q, 48000.0, 128, 2)) ++badN; }
            check (badN == 0, "Zepsute ustawienia korektora, bramki i pedalboardu: " + String (hostile.size() * 3) + " prob, bledow " + String (badN));
        }
        {   // c) losowo uszkodzony plik stanu (jak uszkodzony projekt)
            EltronusProcessor p0; MemoryBlock good; p0.getStateInformation (good); Random rr (2026); int badN = 0; const int N = 1500;
            for (int k = 0; k < N; ++k)
            {
                MemoryBlock m (good); auto* d = (uint8*) m.getData(); const int sz = (int) m.getSize();
                const int flips = 1 + rr.nextInt (12); for (int i = 0; i < flips; ++i) d[rr.nextInt (sz)] = (uint8) rr.nextInt (256);
                const int useSz = rr.nextInt (5) == 0 ? rr.nextInt (sz + 1) : sz;
                EltronusProcessor q; q.setStateInformation (d, useSz); if (k % 25 == 0 && ! runOk (q, 48000.0, 64, 1)) ++badN;
            }
            { EltronusProcessor q; q.setStateInformation (nullptr, 0); uint8 z[4] = { 0, 0, 0, 0 }; q.setStateInformation (z, 4); q.setStateInformation (z, 0); if (! runOk (q)) ++badN; }
            check (badN == 0, "Losowo uszkodzony zapis projektu: " + String (N) + " prob bez awarii, bledow " + String (badN));
        }
        {   // d) sciezka pliku IR z cudzego projektu
            check (! elt::Engine::irPathAllowed ("\\\\obcy-serwer\\udzial\\ir.wav") && ! elt::Engine::irPathAllowed ("//obcy-serwer/udzial/ir.wav") && ! elt::Engine::irPathAllowed ("\\\\?\\C:\\ir.wav"), "Plik IR: adresy sieciowe sa odrzucane (wtyczka nie laczy sie z obcym serwerem)");
            check (! elt::Engine::irPathAllowed ("/etc/passwd") && ! elt::Engine::irPathAllowed ("C:\\Windows\\system32\\config\\SAM") && ! elt::Engine::irPathAllowed ("ir.wav") && ! elt::Engine::irPathAllowed ("") && ! elt::Engine::irPathAllowed ("/dev/zero"), "Plik IR: tylko pliki dzwiekowe (wav, aif, flac) z pelna sciezka");
            auto tmp = File::getSpecialLocation (File::tempDirectory).getChildFile ("eltronus_audyt"); tmp.createDirectory(); int badN = 0;
            { auto f = tmp.getChildFile ("smieci.wav"); Random rr (5); MemoryBlock g (40000); for (size_t i = 0; i < g.getSize(); ++i) ((uint8*) g.getData())[i] = (uint8) rr.nextInt (256); f.replaceWithData (g.getData(), g.getSize());
              EltronusProcessor q; if (q.loadIR (f)) ++badN; if (! runOk (q)) ++badN; }
            { auto f = tmp.getChildFile ("uciety.wav"); const unsigned char hd[] = { 'R','I','F','F', 0x24,0,0,0x7f, 'W','A','V','E','f','m','t',' ', 16,0,0,0, 1,0,2,0, 0x44,0xac,0,0 }; f.replaceWithData (hd, sizeof (hd)); EltronusProcessor q; q.loadIR (f); if (! runOk (q)) ++badN; }
            { auto f = tmp.getChildFile ("pusty.wav"); f.replaceWithText (""); EltronusProcessor q; if (q.loadIR (f)) ++badN; if (! runOk (q)) ++badN; }
            {   // bardzo dlugi plik (60 s): ma zostac przyciety, a wtyczka ma grac dalej
                auto f = tmp.getChildFile ("dlugi.wav"); f.deleteFile(); { WavAudioFormat wf; std::unique_ptr<AudioFormatWriter> w (wf.createWriterFor (new FileOutputStream (f), 48000.0, 1, 16, {}, 0)); AudioBuffer<float> b (1, 48000 * 60); Random rr (9); for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, (rr.nextFloat() - 0.5f) * std::exp (-(float) i / 200000.0f)); if (w != nullptr) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
                EltronusProcessor q; const auto t0 = Time::getMillisecondCounterHiRes(); const bool okLoad = q.loadIR (f); const bool okRun = runOk (q, 48000.0, 256, 40); const double ms = Time::getMillisecondCounterHiRes() - t0;
                check (okLoad && okRun, "Plik IR 60 s: wczytany (przyciety do 2 s) i dzwiek poprawny, czas " + String (ms, 0) + " ms");
            }
            { XmlElement x (*base); x.setAttribute ("ir", "\\\\obcy-serwer\\udzial\\ir.wav"); EltronusProcessor q; q.setStateXml (x); if (q.irPath.isNotEmpty()) ++badN; if (! runOk (q)) ++badN; }
            check (badN == 0, "Zepsute pliki IR (smieci, uciety, pusty) i sieciowa sciezka w projekcie: bez awarii, bledow " + String (badN));
            tmp.deleteRecursively();
        }
        {   // e) skrajne i losowe ustawienia wszystkiego naraz
            Random rr (77); int badN = 0, n = 0;
            for (double s2 : { 8000.0, 22050.0, 44100.0, 48000.0, 96000.0, 192000.0, 384000.0 }) for (int k = 0; k < 40; ++k)
            {
                EltronusProcessor q; const int mode = k % 4;
                for (auto* ap : q.getParameters()) ap->setValueNotifyingHost (mode == 0 ? 0.0f : mode == 1 ? 1.0f : rr.nextFloat());
                for (int pd = 0; pd < eltfx::pdCount; ++pd) { q.engine.pedals.setOn (pd, mode != 3 || rr.nextBool()); q.engine.pedals.setType (pd, rr.nextInt (9)); for (int kn = 0; kn < eltfx::kMaxKnobs; ++kn) q.engine.pedals.set (pd, kn, mode == 0 ? 0.0f : mode == 1 ? 10.0f : rr.nextFloat() * 10.0f); }
                for (int bnd = 0; bnd < elt::kEqBands; ++bnd) q.engine.eq.set (bnd, rr.nextInt (3), 20.0f + rr.nextFloat() * 19980.0f, mode == 1 ? 18.0f : rr.nextFloat() * 36.0f - 18.0f, mode == 1 ? 8.0f : 0.3f + rr.nextFloat() * 7.7f, true);
                const int bs[] = { 1, 7, 64, 333, 2048 }; ++n; if (! runOk (q, s2, bs[k % 5], k % 5 == 0 ? 600 : 6)) { ++badN; std::printf ("   zle: %.0f Hz, proba %d\n", s2, k); }
            }
            check (badN == 0, "Skrajne i losowe ustawienia wszystkich galek i 23 kostek naraz, 8-384 kHz, bloki 1-2048: " + String (n) + " prob, bledow " + String (badN));
        }
        {   // f) host podaje inne bloki niz zapowiedzial + sygnal wejsciowy z bledami
            EltronusProcessor q; q.applyPreset (19); for (int pd = 0; pd < eltfx::pdCount; ++pd) q.engine.pedals.setOn (pd, true); q.prepareToPlay (48000.0, 64); q.refreshCab(); MidiBuffer mb; bool fine = true; Random rr (3);
            for (int n : { 0, 1, 64, 65, 4096, 20000, 3, 512 })
            {
                AudioBuffer<float> b (2, jmax (1, n)); b.setSize (2, n, false, true, true); for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, rr.nextFloat() - 0.5f);
                if (n > 8) { b.setSample (0, 2, std::numeric_limits<float>::quiet_NaN()); b.setSample (1, 3, std::numeric_limits<float>::infinity()); b.setSample (0, 5, 1.0e30f); b.setSample (1, 6, -1.0e30f); b.setSample (0, 7, 1.0e-42f); }
                q.processBlock (b, mb);
            }
            for (int k = 0; k < 40; ++k) { AudioBuffer<float> b (2, 512); for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, 0.3f * std::sin (0.03f * (float) i)); q.processBlock (b, mb); for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 1.51f) fine = false; if (k == 39 && b.getRMSLevel (0, 0, 512) < 1.0e-4f) fine = false; }
            check (fine, "Bloki wieksze niz zapowiedziane (do 20000 probek), pusty blok, NaN i nieskonczonosc na wejsciu: wtyczka wraca do gry");
            for (auto bad2 : { std::make_pair (0.0, 0), std::make_pair (-1.0, -5), std::make_pair ((double) std::numeric_limits<float>::quiet_NaN(), 512), std::make_pair (1.0e12, 1 << 30), std::make_pair (48000.0, 0) }) { EltronusProcessor q2; q2.prepareToPlay (bad2.first, bad2.second); AudioBuffer<float> b (2, 256); b.clear(); q2.processBlock (b, mb); if (! std::isfinite (b.getSample (0, 0))) fine = false; }
            check (fine, "Bledne dane od karty (0 Hz, ujemne, NaN, gigantyczny bufor): bez awarii");
        }
        {   // g) okno zmienia wszystko w trakcie grania (dwa watki naraz)
            EltronusProcessor q; q.prepareToPlay (48000.0, 256); q.refreshCab(); std::atomic<bool> stop { false }; std::atomic<int> badS { 0 };
            std::thread audio ([&] { MidiBuffer mb; AudioBuffer<float> b (2, 256); int t = 0; while (! stop.load()) { for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) b.setSample (c, i, 0.4f * std::sin (0.02f * (float) (t + i))); t += 256; q.processBlock (b, mb); for (int i = 0; i < 256; ++i) if (! std::isfinite (b.getSample (0, i))) ++badS; } });
            Random rr (41); MemoryBlock st; q.getStateInformation (st); const auto t0 = Time::getMillisecondCounter(); int ops = 0;
            while (Time::getMillisecondCounter() - t0 < 4000)
            {
                switch (rr.nextInt (9))
                {
                    case 0: q.applyPreset (rr.nextInt (q.getNumPrograms())); break;
                    case 1: q.refreshCab(); break;
                    case 2: q.setStateInformation (st.getData(), (int) st.getSize()); break;
                    case 3: { const int pd = rr.nextInt (eltfx::pdCount); q.engine.pedals.setOn (pd, rr.nextBool()); q.engine.pedals.set (pd, rr.nextInt (eltfx::kMaxKnobs), rr.nextFloat() * 10.0f); q.engine.pedals.setType (pd, rr.nextInt (8)); break; }
                    case 4: q.engine.eq.set (rr.nextInt (elt::kEqBands), rr.nextInt (3), 20.0f + rr.nextFloat() * 15000.0f, rr.nextFloat() * 36.0f - 18.0f, 0.3f + rr.nextFloat() * 7.0f, rr.nextBool()); break;
                    case 5: if (rr.nextInt (30) == 0) q.prepareToPlay (rr.nextBool() ? 44100.0 : 96000.0, 64 << rr.nextInt (5)); break;
                    case 6: q.engine.gateSet.set (-rr.nextFloat() * 90.0f, 0.1f + rr.nextFloat() * 40.0f, rr.nextFloat() * 400.0f, 5.0f + rr.nextFloat() * 1000.0f, rr.nextFloat() * 12.0f, 20.0f + rr.nextFloat() * 400.0f, rr.nextFloat() * 10.0f, rr.nextInt (3)); break;
                    case 7: { MemoryBlock m2; q.getStateInformation (m2); break; }
                    default: for (auto* ap : q.getParameters()) if (rr.nextInt (6) == 0) ap->setValueNotifyingHost (rr.nextFloat()); break;
                }
                ++ops;
            }
            stop = true; audio.join();
            check (badS.load() == 0, "Zmiany ustawien w trakcie grania (dwa watki, 4 s, " + String (ops) + " operacji): bez awarii i bez zepsutych probek");
        }
        {   // h) praca ciagla: 3 minuty dzwieku ze wszystkimi kostkami, potem cisza - wynik ma byc stabilny
            EltronusProcessor q; q.applyPreset (elt::kNumPresets - 1); for (int pd = 0; pd < eltfx::pdCount; ++pd) q.engine.pedals.setOn (pd, true); q.prepareToPlay (48000.0, 512); q.refreshCab(); MidiBuffer mb; AudioBuffer<float> b (2, 512); bool fine = true; float pk = 0.0f; int t = 0;
            const int blocks = (int) (180.0 * 48000.0 / 512.0);
            for (int k = 0; k < blocks; ++k) { for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, 0.5f * std::sin (0.0108f * (float) (t + i)) * (((t + i) / 24000) % 3 == 2 ? 0.0f : 1.0f)); t += 512; q.processBlock (b, mb); const float m = b.getMagnitude (0, 512); pk = jmax (pk, m); if (! std::isfinite (m)) fine = false; }
            check (fine && pk <= 1.51f && q.engine.recoveries == 0, "Praca ciagla 3 minuty ze wszystkimi 23 kostkami: stabilnie, szczyt " + String (pk, 2) + ", napraw awaryjnych " + String (q.engine.recoveries));
        }
    }
    {
        std::printf ("\n== 21. Automat perkusyjny: siatka, plik MIDI, tempo, zapis, wlasna wtyczka VST3, zgloszenie bledu ==\n");
        auto tmp = File::getSpecialLocation (File::tempDirectory).getChildFile ("eltronus_perkusja"); tmp.deleteRecursively(); tmp.createDirectory();
        // gra sam automat (wejscie gitary = cisza); zwraca nagranie stereo
        auto play = [] (EltronusProcessor& q, double s2, int bsz, double secs, bool hostSync = false, double hostBpm = 120.0) -> AudioBuffer<float>
        {
            struct PH : AudioPlayHead { double ppq = 0, bpm = 120; Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setIsPlaying (true); i.setPpqPosition (ppq); i.setBpm (bpm); return i; } } ph; ph.bpm = hostBpm;
            if (hostSync) q.setPlayHead (&ph);
            q.prepareToPlay (s2, bsz); q.refreshCab(); const int total = (int) (secs * s2); AudioBuffer<float> out (2, total); out.clear(); MidiBuffer mb;
            for (int o = 0; o < total; o += bsz) { const int n = jmin (bsz, total - o); AudioBuffer<float> b (2, n); b.clear(); q.processBlock (b, mb); out.copyFrom (0, o, b, 0, 0, n); out.copyFrom (1, o, b, 1, 0, n); ph.ppq += n * hostBpm / 60.0 / s2; }
            if (hostSync) q.setPlayHead (nullptr); return out;
        };
        auto onsets = [] (const AudioBuffer<float>& b, float thr = 0.05f)                      // poczatek uderzenia = poziom skacze ponad 2x wzgledem poprzednich 5 ms
        { std::vector<int> o; float env = 0.0f; int last = -100000; for (int i = 0; i < b.getNumSamples(); ++i) { const float v = std::abs (b.getSample (0, i)); if (v > thr && v > 2.0f * env && i - last > 3000) { o.push_back (i); last = i; } env = jmax (v, env * 0.9990f); } return o; };
        auto onlyKick = [] (eltdrums::Machine& m, std::initializer_list<int> steps) { m.clearGrid(); for (int st : steps) m.setStep (nd::dKick, st, 3); };
        {
            EltronusProcessor q; q.drums.buildNow(); const auto silent = play (q, 48000.0, 256, 1.0);
            check (silent.getMagnitude (0, 48000) < 1.0e-3f, "Automat wylaczony: cisza, wzmacniacz gra jak dotad");
            q.drums.on = true; q.drums.sync = false; q.drums.playing = true; q.drums.bpm = 120.0f; q.drums.humanize = 0.0f; onlyKick (q.drums, { 0, 8 });
            const auto o = play (q, 48000.0, 256, 2.4); const auto on = onsets (o);
            String t; for (int v : on) t << v << " "; const bool okT = on.size() >= 3 && std::abs (on[0]) < 400 && std::abs (on[1] - 48000) < 400 && std::abs (on[2] - 96000) < 400;
            check (okT, "Siatka: stopa na 1 i 3 przy 120 BPM pada co sekunde (probki: " + t + ")");
            check (o.getMagnitude (0, o.getNumSamples()) > 0.1f && o.getMagnitude (0, o.getNumSamples()) <= 1.5f, "Wbudowane bebny slychac, poziom bezpieczny: szczyt " + String (o.getMagnitude (0, o.getNumSamples()), 2));
            q.drums.playing = false; const auto st = play (q, 48000.0, 256, 3.0); check (st.getMagnitude (0, 96000, 48000) < 1.0e-3f, "STOP: po wybrzmieniu cisza");
        }
        {   // tempo z programu muzycznego + wyrownanie opoznienia wzmacniacza
            EltronusProcessor q; q.drums.buildNow(); q.drums.on = true; q.drums.sync = true; q.drums.humanize = 0.0f; onlyKick (q.drums, { 0, 4, 8, 12 });
            const auto o = play (q, 48000.0, 512, 2.0, true, 150.0); const auto on = onsets (o); const int lat = q.getLatencySamples(); const int beat = (int) (48000.0 * 60.0 / 150.0);
            String t; for (int v : on) t << v << " "; const bool okT = on.size() >= 4 && std::abs (on[0] - lat) < 400 && std::abs (on[1] - lat - beat) < 400 && std::abs (on[3] - lat - 3 * beat) < 400;
            check (okT, "Tempo z programu muzycznego (150 BPM): uderzenia rowno z taktem, z poprawka na opoznienie " + String (lat) + " probek (probki: " + t + ")");
        }
        const File midiFile = tmp.getChildFile ("rytm_testowy.mid");
        {   // plik MIDI
            MidiMessageSequence sq; sq.addEvent (MidiMessage::tempoMetaEvent (60000000 / 140), 0.0);
            for (int b = 0; b < 4; ++b) { sq.addEvent (MidiMessage::noteOn (10, 36, (uint8) 120), b * 480.0); sq.addEvent (MidiMessage::noteOff (10, 36), b * 480.0 + 100.0); }
            sq.addEvent (MidiMessage::noteOn (10, 38, (uint8) 110), 480.0); sq.addEvent (MidiMessage::noteOn (10, 38, (uint8) 110), 3 * 480.0); sq.addEvent (MidiMessage::noteOn (10, 99, (uint8) 110), 100.0);
            MidiFile mf; mf.setTicksPerQuarterNote (480); mf.addTrack (sq); { FileOutputStream os (midiFile); mf.writeTo (os); }
            EltronusProcessor q; q.drums.buildNow(); String err; const bool okL = q.drums.loadMidiFile (midiFile, err); auto sqq = q.drums.seqForUi();
            check (okL && sqq != nullptr && sqq->ev.size() == 6 && sqq->lenTicks == 4 * eltdrums::kTicks && std::abs (sqq->fileBpm - 140.0) < 0.5 && std::abs (q.drums.bpm.load() - 140.0f) < 0.5f, "Plik MIDI wczytany: 6 uderzen (obca nuta pominieta), 1 takt, tempo 140 z pliku" + (err.isNotEmpty() ? " [" + err + "]" : String()));
            q.drums.on = true; q.drums.sync = false; q.drums.playing = true; q.drums.humanize = 0.0f;
            const auto o = play (q, 48000.0, 256, 2.2); const auto on = onsets (o); const int beat = (int) (48000.0 * 60.0 / 140.0);
            String t; for (int v : on) t << v << " "; check (on.size() >= 5 && std::abs (on[1] - beat) < 400 && std::abs (on[4] - 4 * beat) < 400, "Plik MIDI gra w petli w tempie 140 BPM (probki: " + t + ")");
            // zapis i odczyt stanu
            q.drums.swing = 0.2f; q.drums.kit = 1; q.drums.vol = 0.5f; MemoryBlock mb; q.getStateInformation (mb); EltronusProcessor q2; q2.setStateInformation (mb.getData(), (int) mb.getSize()); auto s2 = q2.drums.seqForUi();
            bool same = s2 != nullptr && s2->ev.size() == sqq->ev.size() && s2->lenTicks == sqq->lenTicks && q2.drums.on.load() && q2.drums.mode.load() == eltdrums::modeMidi && q2.drums.kit.load() == 1 && std::abs (q2.drums.vol.load() - 0.5f) < 0.01f && std::abs (q2.drums.swing.load() - 0.2f) < 0.01f && q2.drums.midiName == "rytm_testowy.mid" && ! q2.drums.playing.load();
            for (int p = 0; p < eltdrums::kPieces && same; ++p) for (int stp = 0; stp < eltdrums::kMaxSteps; ++stp) if (q.drums.step (p, stp) != q2.drums.step (p, stp)) same = false;
            check (same, "Zapis w projekcie: ustawienia automatu, siatka i wczytany plik MIDI wracaja po ponownym otwarciu (automat startuje zatrzymany)");
            // MIDI -> siatka -> MIDI
            check (q.drums.midiToGrid() && q.drums.step (nd::dKick, 0) == 3 && q.drums.step (nd::dKick, 4) == 3 && q.drums.step (nd::dSnare, 4) == 2 && q.drums.step (nd::dSnare, 12) == 2 && q.drums.bars.load() == 1 && q.drums.mode.load() == eltdrums::modeGrid, "MIDI -> siatka: uderzenia trafiaja w dobre kroki");
            const File outF = tmp.getChildFile ("z_siatki.mid"); const bool okS = q.drums.saveGridAsMidi (outF); FileInputStream is (outF); String e2; auto back = eltdrums::Machine::readMidi (is, e2);
            check (okS && back != nullptr && back->ev.size() == 6 && back->lenTicks == 4 * eltdrums::kTicks, "Siatka -> plik MIDI: zapisany plik daje sie wczytac z powrotem (6 uderzen)");
        }
        {   // zepsute pliki MIDI i zepsute ustawienia automatu
            MemoryBlock good; midiFile.loadFileAsData (good); Random rr (606); int badN = 0, loaded = 0; const File f = tmp.getChildFile ("zepsuty.mid");
            for (int k = 0; k < 600; ++k)
            {
                MemoryBlock m (good); auto* d = (uint8*) m.getData(); const int sz = (int) m.getSize(); const int flips = 1 + rr.nextInt (10); for (int i = 0; i < flips; ++i) d[rr.nextInt (sz)] = (uint8) rr.nextInt (256);
                f.replaceWithData (d, (size_t) (rr.nextInt (4) == 0 ? rr.nextInt (sz + 1) : sz)); eltdrums::Machine m2; String e; if (m2.loadMidiFile (f, e)) { ++loaded; auto sq = m2.seqForUi(); if (sq == nullptr || sq->lenTicks < eltdrums::kTicks) ++badN; for (auto& ev : sq->ev) if (ev.tick < 0 || ev.tick > sq->lenTicks || nd::pieceFromMidi (ev.note) < 0) ++badN; }
            }
            { Random r2 (1); MemoryBlock g (3000); for (size_t i = 0; i < g.getSize(); ++i) ((uint8*) g.getData())[i] = (uint8) r2.nextInt (256); f.replaceWithData (g.getData(), g.getSize()); eltdrums::Machine m2; String e; if (m2.loadMidiFile (f, e)) ++badN; if (m2.loadMidiFile (tmp.getChildFile ("nie_ma.mid"), e)) ++badN; if (m2.loadMidiFile (tmp, e)) ++badN; }
            check (badN == 0, "Zepsute pliki MIDI: 600 prob bez awarii (wczytalo sie mimo uszkodzen: " + String (loaded) + "), bledow " + String (badN));
            StringArray hostile { "nan|nan|nan|nan|nan|nan|nan|nan|nan|nan|nan|nan|nan", "1|1|1|1e30|-1e30|99999|9|9|9|9|9|9|9", "1|1|0|0|0|-5|0|7|0|0|7|0|0", "", "|||||||||||||||", "9999999999:9999:9999,", "960|4|0|-5:36:100,5:300:100,99999999999999999999:36:100,7:36:0,::::,", "3840|0|0|0:36:100", "1|2|3|" };
            { String big; for (int i = 0; i < 40000; ++i) big << i * 10 << ":36:100,"; hostile.add ("3840|4|120000|" + big); Random r3 (5); for (int k = 0; k < 200; ++k) { String t; const int len = r3.nextInt (200); for (int i = 0; i < len; ++i) t << String::charToString ((juce_wchar) ("0123456789|,:.-enaif "[r3.nextInt (22)])); hostile.add (t); } }
            int bad2 = 0; EltronusProcessor p0; p0.drums.on = true; MemoryBlock mb0; p0.getStateInformation (mb0); auto base2 = AudioProcessor::getXmlFromBinary (mb0.getData(), (int) mb0.getSize());
            for (auto& h : hostile) for (auto* attr : { "drums", "drumGrid", "drumMidi", "drumMidiName", "drumPlugin", "drumPluginState" })
            {
                XmlElement x (*base2); x.setAttribute (attr, h); EltronusProcessor q; q.setStateXml (x); q.drums.loadSavedPlugin(); q.drums.on = true; q.drums.sync = false; q.drums.playing = true;
                q.prepareToPlay (48000.0, 256); AudioBuffer<float> b (2, 256); MidiBuffer mb; for (int k = 0; k < 3; ++k) { b.clear(); q.processBlock (b, mb); for (int i = 0; i < 256; ++i) if (! std::isfinite (b.getSample (0, i)) || std::abs (b.getSample (0, i)) > 1.51f) ++bad2; }
                if (auto sq = q.drums.seqForUi()) { if ((int) sq->ev.size() > eltdrums::kMaxEvents || sq->lenTicks < eltdrums::kTicks) ++bad2; }
                if (q.drums.hasPlugin()) ++bad2;                                   // zadna z tych sciezek nie moze wczytac wtyczki
            }
            check (bad2 == 0, "Zepsute ustawienia automatu w projekcie: " + String (hostile.size() * 6) + " prob, bledow " + String (bad2));
        }
        {   // kazda czestotliwosc i bufor, wszystkie zestawy
            int badN = 0; for (double s2 : { 44100.0, 48000.0, 96000.0, 192000.0 }) for (int bsz : { 32, 480, 2048 })
            { EltronusProcessor q; q.drums.kit = ((int) s2 / 1000 + bsz) % nd::kNumKits; q.drums.buildNow(); q.drums.on = true; q.drums.sync = false; q.drums.playing = true; q.drums.bpm = 220.0f; q.drums.applyStarter (5); const auto o = play (q, s2, bsz, 1.0);
              const float pk = o.getMagnitude (0, o.getNumSamples()); if (! std::isfinite (pk) || pk > 1.51f || pk < 0.05f) { ++badN; std::printf ("   zle: %.0f Hz bufor %d szczyt %.3f\n", s2, bsz, pk); } }
            check (badN == 0, "Automat przy 44,1-192 kHz i buforach 32-2048: slychac, bez przesterowania, bledow " + String (badN));
        }
        {   // wlasna wtyczka VST3: wczytanie, granie, zapis, zaufane sciezki
            const String vst = SystemStats::getEnvironmentVariable ("ELTRONUS_VST3", {});
            if (vst.isNotEmpty() && File (vst).exists())
            {
                EltronusProcessor q; String err; const bool okL = q.drums.loadPlugin (vst, err); check (okL && q.drums.hasPlugin() && q.drums.pluginName.isNotEmpty(), "Wlasna wtyczka VST3 wczytana do automatu: " + q.drums.pluginName + (err.isNotEmpty() ? " [" + err + "]" : String()));
                q.drums.source = eltdrums::srcPlugin; q.drums.on = true; q.drums.sync = false; q.drums.playing = true; const auto o = play (q, 48000.0, 256, 0.5); const float pk = o.getMagnitude (0, o.getNumSamples());
                check (std::isfinite (pk) && pk <= 1.51f, "Granie przez wlasna wtyczke: bez awarii, dzwiek poprawny");
                MemoryBlock mb; q.getStateInformation (mb);
                { EltronusProcessor q2; q2.setStateInformation (mb.getData(), (int) mb.getSize()); const bool r = q2.drums.loadSavedPlugin(); check (! r && ! q2.drums.hasPlugin() && q2.drums.waitingPath == vst && q2.drums.source.load() == eltdrums::srcBuiltIn, "Wtyczka z projektu, ktorej uzytkownik nie wybieral na tym komputerze: NIE wczytuje sie sama"); }
                eltdrums::Trusted::add (vst);
                { EltronusProcessor q2; q2.setStateInformation (mb.getData(), (int) mb.getSize()); const bool r = q2.drums.loadSavedPlugin(); check (r && q2.drums.hasPlugin(), "Wtyczka wybrana wczesniej przez uzytkownika (zaufana): wraca razem z projektem"); const auto o2 = play (q2, 44100.0, 128, 0.3); check (std::isfinite (o2.getMagnitude (0, o2.getNumSamples())), "Po powrocie z projektu wtyczka gra bez awarii"); q2.drums.unloadPlugin(); check (! q2.drums.hasPlugin() && q2.drums.source.load() == eltdrums::srcBuiltIn, "Odlaczenie wtyczki: powrot do wbudowanych bebnow"); }
                { EltronusProcessor q3; String e3; check (! q3.drums.loadPlugin (midiFile.getFullPathName(), e3) && ! q3.drums.loadPlugin ("\\\\obcy\\udzial\\x.vst3", e3) && ! q3.drums.loadPlugin (tmp.getChildFile ("pusta.vst3").getFullPathName(), e3) && e3.isNotEmpty(), "Zly plik zamiast wtyczki: czytelny komunikat, bez awarii"); }
            }
        }
        {   // zgloszenie bledu
            const String det = "wersja 1.5.0 | wyjatek 0xc0000005 | miejsce +0x1a2b3c\nw trakcie: automatyczne ustawianie karty\n0: C:\\Users\\Jan Kowalski\\Desktop\\NAPIERDALATOR Eltronus.exe + 0x1234\n1: /home/ktos/tajne/modul.so (funkcja)";
            const auto r1 = eltlog::makeReport ("awaria programu", det), r2 = eltlog::makeReport ("awaria programu", det), r3 = eltlog::makeReport ("awaria programu", det.replace ("1a2b3c", "ffffff"));
            check (r1.code == r2.code && r1.code != r3.code && r1.code.startsWith ("E100-") && r1.code.length() == 13, "Kod bledu: ten sam blad = ten sam kod, inny blad = inny kod (" + r1.code + ", " + r3.code + ")");
            check (! r1.text.contains ("Kowalski") && ! r1.text.contains ("ktos") && ! r1.text.contains ("tajne") && r1.text.contains ("0x1a2b3c") && r1.text.contains ("Eltronus.exe"), "Zgloszenie nie zawiera sciezek z nazwa uzytkownika, zawiera miejsce bledu");
            const String url = eltlog::issueUrl (r1); check (url.startsWith ("https://github.com/strzygaTV/eltronus/issues/new?title=") && url.length() < 7000 && ! url.containsChar (' ') && ! url.containsChar ('\n'), "Adres gotowego zgloszenia na GitHubie jest poprawny (" + String (url.length()) + " znakow)");
        }
        {   // ekran powitalny
            eltsplash::Splash::shownOnce() = false; EltronusProcessor q; std::unique_ptr<AudioProcessorEditor> ed (q.createEditor()); ed->setVisible (true); auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            { eltsplash::AboutPanel ap ("tekst", "RON CYANIDE"); auto ai = ap.createComponentSnapshot (ap.getLocalBounds(), true, 1.0f); int lit = 0; for (int y = 40; y < 380; y += 4) for (int x = 20; x < 270; x += 4) if (ai.getPixelAt (x, y).getBrightness() > 0.5f) ++lit;
              check (lit > 300, "Okno O wtyczce pokazuje portret autora (jasnych punktow " + String (lit) + ")");
              if (argc > 9) { File f = File::getCurrentWorkingDirectory().getChildFile ("about.png"); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (ai, o); } }
            check (eltupd::isNewer ("1.5.2", "1.5.1") && eltupd::isNewer ("2.0.0", "1.99.99") && ! eltupd::isNewer ("1.5.1", "1.5.1") && ! eltupd::isNewer ("1.5.0", "1.5.1"), "Nowa wersja: porownanie numerow");
            { bool bad = false; for (auto* t : { "", "abc", "1.5", "1.5.1.2", "9999.1.1", "1.5.1<script>", "-1.5.1", "1..1", "1.5.1 ; rm", "https://zle.example/1.5.9" }) bad = bad || eltupd::isNewer (t, "1.5.1") || eltupd::parseVersion (t) >= 0;
              check (! bad, "Nowa wersja: smieci zamiast numeru sa odrzucane"); }
            { const File cf = eltupd::consentFile(); cf.deleteFile(); const int c0 = eltupd::consent(); eltupd::setConsent (1); const int c1 = eltupd::consent(); eltupd::setConsent (0); const int c2 = eltupd::consent(); eltupd::setConsent (2); const int c4 = eltupd::consent(); cf.replaceWithText ("1; cos"); const int c3 = eltupd::consent(); cf.deleteFile();
              check (c0 == -1 && c1 == 1 && c2 == 0 && c3 == -1 && c4 == 2, "Nowa wersja: bez zgody brak polaczenia (zgoda zapisywana: nie pytano/nie/powiadamiaj/instaluj)"); }
            {   // autoaktualizacja: suma kontrolna, rozpakowanie paczki, podmiana pliku
                const String good = "34dd1f279e5ef8ce5e64ef3e76bd035a7da6082d4c0a709d611e9b3d85537916";
                check (eltupd::parseSum (good + "\n") == good && eltupd::parseSum (good.substring (1)).isEmpty() && eltupd::parseSum (good + "00").isEmpty() && eltupd::parseSum ("zz" + good.substring (2)).isEmpty() && eltupd::parseSum ("").isEmpty(), "Autoaktualizacja: suma ze strony musi miec dokladnie 64 znaki szesnastkowe");
                { MemoryBlock mb ("abc", 3); check (eltupd::sha256 (mb) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "Autoaktualizacja: SHA-256 liczone poprawnie (wektor testowy abc)"); }
                bool eo = eltupd::entryOk ("NAPIERDALATOR_Eltronus/Osobny program/NAPIERDALATOR Eltronus.exe");
                for (auto* t : { "", "../x.exe", "a/../../x", "/etc/passwd", "C:/Windows/x.dll", "a\\b.exe", "\\\\serwer\\x" }) eo = eo && ! eltupd::entryOk (t);
                check (eo, "Autoaktualizacja: plik w paczce nie moze wyjsc poza folder (.., dysk, ukosnik)");
                const File td = File::getSpecialLocation (File::tempDirectory).getChildFile ("eltronus_upd_test"); td.deleteRecursively(); td.createDirectory();
                auto makeZip = [&td] (const String& zipName, const StringArray& names) { const File zf = td.getChildFile (zipName); ZipFile::Builder b; for (auto& n : names) b.addEntry (new MemoryInputStream (String ("zawartosc pliku " + n + String::repeatedString (" x", 700)).toRawUTF8(), 1400, true), 5, n, Time::getCurrentTime()); FileOutputStream o (zf); b.writeToStream (o, nullptr); return zf; };
                const File z1 = makeZip ("dobra.zip", { String (eltupd::kTop()) + "/" + eltupd::kExeInZip(), String (eltupd::kTop()) + "/" + eltupd::kVstInZip(), String (eltupd::kTop()) + "/CZYTAJ.txt" });
                const File d1 = td.getChildFile ("wyj1"); const bool u1 = eltupd::unpack (z1, d1);
                check (u1 && d1.getChildFile (eltupd::kTop()).getChildFile (eltupd::kExeInZip()).getSize() == 1400 && d1.getChildFile (eltupd::kTop()).getChildFile (eltupd::kVstInZip()).existsAsFile(), "Autoaktualizacja: poprawna paczka rozpakowuje sie w calosci");
                const File z2 = makeZip ("zla.zip", { "ok.txt", "../ucieczka.txt" }); const File d2 = td.getChildFile ("wyj2"); const bool u2 = eltupd::unpack (z2, d2);
                check (! u2 && ! td.getChildFile ("ucieczka.txt").exists() && ! d2.getChildFile ("ok.txt").exists(), "Autoaktualizacja: paczka z plikiem wychodzacym poza folder jest odrzucana w calosci");
                { const File junk = td.getChildFile ("smieci.zip"); junk.replaceWithText ("to nie jest zip " + String::repeatedString ("q", 5000)); check (! eltupd::unpack (junk, td.getChildFile ("wyj3")), "Autoaktualizacja: uszkodzona paczka jest odrzucana"); }
                const File cur = td.getChildFile ("program.exe"), fresh = td.getChildFile ("nowy.exe"); cur.replaceWithText ("STARA" + String::repeatedString ("s", 3000)); fresh.replaceWithText ("NOWA" + String::repeatedString ("n", 4000));
                const bool s1 = eltupd::swapFile (cur, fresh); const bool newIn = cur.loadFileAsString().startsWith ("NOWA"), oldKept = td.getChildFile ("program.exe.stare").loadFileAsString().startsWith ("STARA");
                eltupd::cleanOld (cur); check (s1 && newIn && oldKept && ! td.getChildFile ("program.exe.stare").exists(), "Autoaktualizacja: podmiana pliku (stary jako .stare, potem sprzatniety)");
                const bool s2 = eltupd::swapFile (cur, td.getChildFile ("nie_ma.exe")); const File tiny = td.getChildFile ("maly.exe"); tiny.replaceWithText ("x"); const bool s3 = eltupd::swapFile (cur, tiny);
                check (! s2 && ! s3 && cur.loadFileAsString().startsWith ("NOWA"), "Autoaktualizacja: przy bledzie dzialajacy plik zostaje nietkniety");
                td.deleteRecursively();
            }
            check (eltsplash::Splash::holdMs >= 3000, "Ekran powitalny trzyma sie co najmniej 3 sekundy (" + String (eltsplash::Splash::holdMs / 1000) + " s)");
            const Colour c1 = im.getPixelAt (400, 400), c2 = im.getPixelAt (20, 20); check (eltsplash::Splash::shownOnce() && c2.getBrightness() < 0.2f && im.isValid(), "Ekran powitalny pokazuje sie raz po uruchomieniu");
            if (argc > 9) { File o9 (argv[9]); o9.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s9 (o9.createOutputStream().release()); if (s9 != nullptr) pg.writeImageToStream (im, *s9); }
            ed.reset(); std::unique_ptr<AudioProcessorEditor> ed2 (q.createEditor()); ed2->setVisible (true); auto im2 = ed2->createComponentSnapshot (ed2->getLocalBounds(), true, 1.0f); check (im2.getPixelAt (20, 20) != c2 || im2.getPixelAt (400, 400) != c1, "Przy kolejnym otwarciu okna ekranu powitalnego juz nie ma");
        }
        if (argc > 8)
        {
            EltronusProcessor q; q.drums.on = true; q.drums.bars = 2; q.drums.applyStarter (3); eltdrumui::DrumPanel pan (q.drums, false); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f);
            File o8 (argv[8]); o8.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s8 (o8.createOutputStream().release()); check (s8 != nullptr && pg.writeImageToStream (im, *s8), "Zrzut automatu perkusyjnego zapisany"); pan.setLookAndFeel (nullptr);
        }
        tmp.deleteRecursively();
    }
    if (eltlang::lang() == eltlang::langEn)
    {
        std::printf ("\n== 16. Wersja angielska: czy wszystko przetlumaczone ==\n");
        EltronusProcessor p; p.prepareToPlay (sr, 512); for (int i = 0; i < p.getNumPrograms(); ++i) p.getProgramName (i);
        for (int bm = 0; bm < 2; ++bm) { p.applyPreset (bm ? elt::kNumPresets : 19); std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); ed->setVisible (true); auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); (void) im; }
        { elteq::EqPanel a (p.engine.eq, p.engine.tapPre, p.engine.tapPost); a.setSize (800, 500); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
        { elttuner::TunerPanel a (p.engine.tapIn, p.engine.tunerMute); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
        { eltgate::GatePanel a (p.engine.gateSet, [] { return -50.0f; }, [] (float) {}); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
        { for (int sb = 0; sb < 2; ++sb) for (int md = 0; md < 2; ++md) { p.drums.source = md; p.drums.mode = md; eltdrumui::DrumPanel a (p.drums, sb == 1); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; } p.drums.source = 0; p.drums.mode = 0;
          for (int i = 0; i < eltdrums::kNumStarters; ++i) eltlang::tr (eltdrums::kStarters[i].name);
          for (auto* e : { "Nie udało się odczytać pliku MIDI.", "Ten plik MIDI ma zapis czasu, którego automat nie obsługuje (SMPTE).", "W tym pliku MIDI nie ma nut perkusyjnych (standard General MIDI).", "To nie jest plik MIDI (.mid).", "Plik MIDI jest za duży (ponad 4 MB).", "Nie udało się otworzyć pliku.", "Nie znaleziono pliku wtyczki VST3.", "Ten plik nie jest wtyczką VST3, którą da się wczytać.", "Wtyczka nie dała się uruchomić.", "Projekt prosi o wtyczkę, której jeszcze nie wybierałeś na tym komputerze. Kliknij „Wybierz wtyczkę VST3…”.", "Najpierw wczytaj plik MIDI.", "Nie udało się zapisać pliku.", "Zgłoś błąd autorowi…", "Zgłoszenie błędu", "Poprzednim razem program zamknął się z błędem", "Kod błędu: ", "Otwórz zgłoszenie", "Kopiuj", "Nie teraz", "z programu" }) eltlang::tr (e); }
        { for (int pd = 0; pd < eltfx::pdCount; ++pd) p.engine.pedals.setOn (pd, true); eltpedal::PedalPanel a (p.engine.pedals); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
        StringArray real; for (auto& m : eltlang::misses()) if (m.containsNonWhitespaceChars() && m.retainCharacters (String::fromUTF8 ("abcdefghijklmnopqrstuvwxyząęółśżźćńABCDEFGHIJKLMNOPQRSTUVWXYZ")).length() > 1 && ! m.startsWith ("NAPIERDALATOR")) real.add (m);
        for (auto& m : real) std::printf ("   BRAK TLUMACZENIA: %s\n", m.toRawUTF8());
        check (real.isEmpty(), "Wszystkie napisy maja wersje angielska (brakuje: " + String (real.size()) + ")");
    }
    std::printf ("\nWYNIK: %d OK, %d bledow\n", ok, bad);
    return bad == 0 ? 0 : 1;
}
