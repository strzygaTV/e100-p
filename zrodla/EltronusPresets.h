// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - gotowe brzmienia. Pierwsze 19 = brzmienia klasyczne
// z mikrofonem "Neutralny". Dalej nowe brzmienia "NOKAUT".
#pragma once
namespace elt
{
struct Preset
{
    const char* name; int model; float gain, bass, mid, treble, presence, level, gate, tight; int cab;
    int mic1 = 0, mic2 = 0; float mix = 0, pos = 5, dist = 0, thump = 5, lowCut = 0, highCut = 10; int boost = 0;
};
static const Preset kPresets[] = {
    { "Szwedzki death metal – Left Hand Path (piła)", 4, 9.5f, 8.5f, 3.0f, 7.5f, 6.0f, 5.1f, 3.0f, 3.5f, 0 },
    { "Angielski death metal – Bolt Thrower", 2, 8.0f, 6.5f, 6.5f, 5.5f, 5.0f, 4.67f, 3.0f, 6.0f, 0 },
    { "Amerykański death metal – Morrisound (Scott Burns)", 3, 8.0f, 5.5f, 3.5f, 6.5f, 6.5f, 5.0f, 4.0f, 7.5f, 0 },
    { "Amerykański death – Immolation / Autopsy", 3, 7.5f, 7.5f, 5.5f, 3.5f, 3.0f, 5.13f, 3.0f, 3.0f, 2 },
    { "War metal – Blasphemy / Vasaeleth", 4, 10.0f, 3.5f, 6.0f, 8.5f, 8.0f, 4.77f, 3.0f, 7.0f, 1 },
    { "Eltronus – brzmienie Unitrosa (PRL, tranzystor)", 5, 5.5f, 7.0f, 5.0f, 6.5f, 4.0f, 6.07f, 3.0f, 1.0f, 5 },
    { "Zespół: Incantation (Onward to Golgotha)", 3, 8.0f, 7.5f, 4.5f, 4.0f, 3.5f, 5.0f, 3.0f, 3.0f, 6 },
    { "Zespół: Morbid Angel (Altars / Blessed Are the Sick)", 2, 9.0f, 6.0f, 5.0f, 6.5f, 6.0f, 4.73f, 3.0f, 6.0f, 0 },
    { "Zespół: Vader (Necropolis / De Profundis)", 3, 8.5f, 6.5f, 5.0f, 6.0f, 6.0f, 4.8f, 3.0f, 7.0f, 0 },
    { "Zespół: Darkthrone (Transilvanian Hunger)", 4, 8.0f, 5.0f, 6.0f, 7.5f, 7.0f, 4.5f, 3.0f, 4.0f, 7 },
    { "Zespół: Venom (Black Metal)", 2, 7.0f, 5.0f, 6.5f, 6.5f, 5.0f, 4.6f, 3.0f, 3.0f, 6 },
    { "Sprzęt: styl Marshall JMP 100 W (Plexi / Super Lead)", 1, 7.0f, 6.0f, 7.0f, 6.5f, 5.0f, 4.83f, 3.0f, 4.0f, 0 },
    { "Sprzęt: styl Marshall JCM800 2203", 2, 7.5f, 5.5f, 7.0f, 6.0f, 6.0f, 4.57f, 3.0f, 5.0f, 0 },
    { "Sprzęt: styl Marshall JCM900", 2, 8.0f, 6.0f, 6.0f, 6.5f, 6.0f, 4.6f, 3.0f, 5.0f, 0 },
    { "Sprzęt: styl Peavey 5150 / EVH 5150", 3, 8.5f, 6.0f, 4.5f, 6.5f, 6.5f, 4.87f, 3.0f, 6.0f, 0 },
    { "Sprzęt: styl Mesa/Boogie Rectifier", 3, 8.0f, 7.5f, 3.5f, 6.0f, 5.5f, 5.0f, 3.0f, 5.0f, 0 },
    { "Sprzęt: styl Fender Twin (czysty)", 0, 3.0f, 5.0f, 4.0f, 6.5f, 5.0f, 8.07f, 1.0f, 2.0f, 1 },
    { "Sprzęt: styl Vox AC30 (crunch)", 1, 5.0f, 4.0f, 6.0f, 7.0f, 5.5f, 4.87f, 3.0f, 3.0f, 1 },
    { "Sprzęt: styl Boss HM-2 + Marshall (piła)", 4, 8.5f, 5.5f, 6.0f, 7.5f, 6.5f, 4.5f, 3.0f, 4.0f, 7 },
    // ---- NOKAUT: nowe brzmienia z nowymi kolumnami i mikrofonami (punkt wyjscia - dostroj gain i bramke do gitary)
    //  name                                                  mdl gain bass mid  treb pres lvl  gate tight cab mic1 mic2 mix  pos  dist thump lc   hc  boost
    { "NOKAUT – Death 4x12 V30, 57 + 421 (podstawa)",          6, 7.5f, 6.0f, 5.5f, 6.0f, 6.0f, 4.0f, 3.5f, 6.5f, 8,  1,  2, 3.5f, 4.0f, 1.0f, 7.0f, 2.5f, 7.5f, 0 },
    { "NOKAUT – Downtune B/A: dół bez błota",                  6, 7.0f, 5.5f, 6.0f, 5.5f, 5.5f, 4.0f, 4.0f, 8.0f, 8,  1,  2, 3.0f, 4.5f, 0.5f, 6.0f, 3.5f, 7.0f, 0 },
    { "NOKAUT – Szwedzka piła na Greenbackach",                4, 9.0f, 7.5f, 4.0f, 7.0f, 6.0f, 4.3f, 3.0f, 4.0f, 9,  1,  4, 2.5f, 3.5f, 2.0f, 6.0f, 2.0f, 8.0f, 0 },
    { "NOKAUT – Tampa / Morrisound: ciasno i do przodu",       3, 8.0f, 6.0f, 4.5f, 6.5f, 6.5f, 4.1f, 4.0f, 7.5f, 10, 1,  2, 4.0f, 4.0f, 1.0f, 6.5f, 3.0f, 7.5f, 2 },
    { "NOKAUT – Brutal / slam: gruby dół, wstęga",             3, 8.5f, 7.0f, 4.5f, 5.5f, 5.0f, 4.6f, 4.5f, 6.0f, 8,  1,  3, 4.5f, 5.5f, 1.5f, 8.0f, 3.0f, 6.5f, 2 },
    { "NOKAUT – Old school UK: środek jak taran",              6, 6.5f, 6.0f, 7.5f, 5.5f, 5.0f, 4.2f, 3.0f, 6.0f, 8,  2,  1, 3.0f, 5.0f, 1.0f, 6.0f, 2.5f, 7.0f, 0 },
    { "NOKAUT – Eltronus + death 4x12 (PRL na sterydach)",   5, 6.0f, 6.5f, 5.5f, 6.0f, 5.0f, 4.7f, 3.0f, 4.0f, 8,  2,  1, 3.0f, 4.5f, 1.0f, 6.5f, 2.5f, 7.5f, 2 },
    { "NOKAUT – War metal: surowo, środek membrany",           4, 10.0f, 4.5f, 6.0f, 7.5f, 7.0f, 3.33f, 3.0f, 7.0f, 7, 1,  0, 0.0f, 2.0f, 0.0f, 5.0f, 2.0f, 8.5f, 0 },
    // ---- KAPELE: miesiste brzmienia na wzor znanych zespolow death metalowych (interpretacje ze sluchu plyt, nie kopie sprzetu)
    { "KAPELA: Cannibal Corpse (Tomb of the Mutilated) – rzeźnia z Tampy", 3, 8.5f, 7.5f, 4.0f, 6.5f, 6.0f, 4.2f, 4.0f, 6.5f, 10, 1, 2, 4.0f, 4.0f, 1.0f, 7.0f, 3.0f, 7.5f, 2 },
    { "KAPELA: Death (Human) – czytelny, środek do przodu", 6, 7.0f, 6.5f, 6.5f, 6.0f, 6.0f, 4.0f, 3.5f, 7.0f, 10, 1, 2, 3.0f, 4.5f, 1.0f, 6.0f, 3.0f, 8.0f, 0 },
    { "KAPELA: Obituary (Cause of Death) – gęsty, ciemny walec", 2, 9.0f, 7.5f, 6.0f, 5.0f, 4.5f, 4.4f, 3.5f, 4.5f, 8, 2, 3, 4.0f, 5.5f, 1.5f, 8.0f, 2.5f, 6.5f, 2 },
    { "KAPELA: Entombed (Clandestine) – piła z mięsem", 4, 9.5f, 8.0f, 3.5f, 7.5f, 6.0f, 4.3f, 3.0f, 4.0f, 9, 1, 2, 4.0f, 4.0f, 1.5f, 7.0f, 2.0f, 7.5f, 0 },
    { "KAPELA: Dismember (Like an Ever Flowing Stream) – piła na maksa", 4, 10.0f, 8.5f, 4.5f, 8.0f, 6.5f, 4.17f, 3.0f, 3.5f, 9, 1, 4, 3.0f, 3.0f, 2.0f, 7.5f, 2.0f, 8.0f, 0 },
    { "KAPELA: Grave (Into the Grave) – grobowy dół", 4, 9.0f, 7.5f, 3.0f, 7.0f, 5.0f, 4.2f, 3.0f, 3.0f, 8, 2, 3, 3.5f, 5.0f, 1.5f, 6.5f, 3.2f, 6.5f, 0 },
    { "KAPELA: Bolt Thrower (The IVth Crusade) – czołg", 6, 7.5f, 7.0f, 7.0f, 5.0f, 4.5f, 4.1f, 3.0f, 5.5f, 8, 2, 1, 3.5f, 5.5f, 1.0f, 7.5f, 2.5f, 6.5f, 0 },
    { "KAPELA: Suffocation (Effigy of the Forgotten) – brutalny, ciasny", 3, 9.0f, 6.5f, 4.5f, 6.0f, 5.5f, 4.5f, 4.5f, 7.5f, 10, 1, 3, 3.5f, 4.5f, 1.0f, 7.5f, 3.5f, 7.0f, 2 },
    { "KAPELA: Deicide (Legion) – ostry i szybki", 3, 8.5f, 6.5f, 5.0f, 7.0f, 6.5f, 3.9f, 4.0f, 8.0f, 10, 1, 2, 2.5f, 3.5f, 0.5f, 7.0f, 3.5f, 8.0f, 2 },
    { "KAPELA: Carcass (Heartwork) – melodyjny death, gruby środek", 6, 7.5f, 6.0f, 6.0f, 6.5f, 6.5f, 3.9f, 3.5f, 6.5f, 8, 1, 2, 4.0f, 4.0f, 1.0f, 6.5f, 3.0f, 8.0f, 2 },
    { "KAPELA: Autopsy (Mental Funeral) – brudny, bagnisty", 2, 8.0f, 8.0f, 6.5f, 5.0f, 4.5f, 4.7f, 3.0f, 3.0f, 6, 2, 3, 5.0f, 6.0f, 2.0f, 8.0f, 2.0f, 6.5f, 0 },
    { "KAPELA: Asphyx (The Rack) – ciężki death/doom", 4, 8.5f, 7.5f, 6.0f, 6.0f, 5.0f, 3.9f, 3.0f, 4.5f, 8, 2, 1, 3.0f, 5.0f, 1.5f, 8.0f, 2.5f, 7.0f, 0 },
    { "KAPELA: Morbid Angel (Covenant) – nisko i potężnie", 3, 8.5f, 7.0f, 4.0f, 6.0f, 6.0f, 4.1f, 4.0f, 6.5f, 8, 1, 2, 4.5f, 4.5f, 1.0f, 7.5f, 3.0f, 7.0f, 2 },
    { "KAPELA: Decapitated (Winds of Creation) – techniczny, precyzyjny", 6, 8.0f, 6.5f, 5.0f, 6.5f, 6.5f, 4.0f, 4.5f, 8.0f, 10, 1, 2, 3.0f, 4.0f, 0.5f, 7.0f, 3.5f, 8.0f, 2 },
    // ---- STAY BRUTAL: najgrubsze brzmienie - ciemny walec Incantation + uderzenie i czytelnosc NOKAUT-ow, wlasna kolumna
    { "STAY BRUTAL – najgrubsza rzeźnia", 3, 8.8f, 7.5f, 5.0f, 5.5f, 5.0f, 4.4f, 4.0f, 5.5f, 11, 1, 3, 4.5f, 5.0f, 1.5f, 8.5f, 2.5f, 6.5f, 2 } };
static const int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
static const int kNumClassicPresets = 19;
} // namespace elt
