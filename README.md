# NAPIERDALATOR™ – Eltronus

> 🇬🇧 **ENGLISH:** free death metal guitar amp, VST3 plugin + standalone program for Windows 10/11 (64-bit). The plugin has an English version (button "Language / skin"), a modern skin, a pedalboard with 23 stompboxes (overdrive, distortion, fuzz, Swedish saw, octaver, harmonizer, flanger, phaser, tape echo, reverbs and more) a limiter and, since 1.5, a **drum machine** (step grid, plays MIDI files, built-in kits or your own VST3 drum plugin). **[DOWNLOAD the ZIP](https://github.com/strzygaTV/eltronus/releases/download/v1.6.3/NAPIERDALATOR_Eltronus_1.6.3.zip)**, unpack it and read `README_EN.txt`.

**Wzmacniacz gitarowy do death metalu z automatem perkusyjnym: wtyczka VST3 + osobny program (Windows 10/11, 64-bit).**
**WERSJA 1.6.3** – z automatem perkusyjnym, po audycie bezpieczeństwa ([AUDYT.txt](zrodla/dystrybucja/AUDYT.txt)). Bezpłatny, otwarty kod (GNU GPL 3).

by **Ron Cyanide / FEKALIA DIABŁA**

## ⬇️ [POBIERZ: NAPIERDALATOR_Eltronus_1.6.3.zip](https://github.com/strzygaTV/eltronus/releases/download/v1.6.3/NAPIERDALATOR_Eltronus_1.6.3.zip)

Suma kontrolna SHA-256 pliku ZIP: `12ead99c2d639cc475438d0ff55ee404a93ec0694b4472c306cb0b3624b96100`

Gotowe do użycia, niczego nie trzeba kompilować.

![Ron Cyanide – ekran powitalny](ekran_powitalny.png)

![NAPIERDALATOR – Eltronus](zrzut_okna.png)

![Automat perkusyjny](zrzut_perkusji.png)

![Korektor i analizator](zrzut_korektora.png)

![Tryb BAS](zrzut_basu.png)

![Pedalboard](zrzut_pedalboard.png)

![Bramka szumów](zrzut_bramki.png)

![Modern skin, English version](zrzut_nowoczesna_en.png)

## Jedyne oryginalne źródło

**Oryginalny program pobierzesz tylko stąd, z tej strony na GitHubie** (link powyżej). Plik z innego miejsca albo od innej osoby mógł zostać przez kogoś zmieniony i autor za niego nie odpowiada. Jeśli masz plik skądinąd, porównaj jego sumę SHA-256 z podaną wyżej. Gdy się różni, to nie jest oryginał.

**English:** the only official source of this program is this GitHub page. A file from anywhere else may have been altered; compare its SHA-256 with the one above.

## Jak zainstalować

Najpierw rozpakuj cały plik ZIP (prawy przycisk myszy, „Wyodrębnij wszystkie”).

**Wtyczka VST3** (Reaper, Cubase, FL Studio, Ableton, Studio One itd.)
1. Kliknij dwa razy `ZAINSTALUJ_WTYCZKE.bat` i zgódź się na uprawnienia administratora. Plik kopiuje wtyczkę do `C:\Program Files\Common Files\VST3`.
2. W swoim programie muzycznym (Reaper, Cubase, FL Studio…) przeskanuj wtyczki. Szukaj nazwy **NAPIERDALATOR**.

**Osobny program** (nic więcej nie trzeba)
1. Uruchom `Osobny program\NAPIERDALATOR Eltronus.exe`. Nic nie trzeba instalować.
2. Kliknij czerwony przycisk „Ustawienia dźwięku…” u góry okna i wybierz swój interfejs audio (wejście z gitarą i wyjście na słuchawki albo głośniki).
3. Gitara gra od razu. Używaj słuchawek albo monitorów, nie głośników laptopa obok mikrofonu.

Windows może pokazać niebieskie okno „System Windows ochronił ten komputer”, bo program nie ma płatnego podpisu cyfrowego. Kliknij „Więcej informacji”, a potem „Uruchom mimo to”.

## Co jest w środku

- 7 modeli wzmacniacza, w tym Eltronus (tranzystor, PRL), Buzzsaw (szwedzka piła), Brutal Death i NOKAUT.
- Gałki: Gain, Bass, Mid, Treble, Presence, Poziom, Bramka, Tight. Boost przed piecem.
- Kolumna i mikrofony: 11 kolumn (w tym 3 deathmetalowe), 2 mikrofony z miksem, pozycja mikrofonu na membranie, odległość, rezonans kolumny, low cut, high cut, wykres na żywo. Można wczytać własny plik IR (WAV).
- 50 gotowych brzmień: 9 „BAS” (gitara basowa), 14 „KAPELE” (mięsisty death metal na wzór znanych zespołów: Cannibal Corpse, Death, Obituary, Entombed, Dismember, Grave, Bolt Thrower, Suffocation, Deicide, Carcass, Autopsy, Asphyx, Morbid Angel, Decapitated), 8 „NOKAUT” i 19 klasycznych. Własne presety: Zapisz / Usuń.
- Tryb BAS: przycisk „Tryb: GITARA / BAS” u góry przełącza wzmacniacz na basowy. Wpinasz gitarę basową tak jak gitarę, bez oktawera. 6 głów basowych, 8 paczek, przester, blend, kompresor, korektor, bramka.
- Stroik pod niskie stroje (H, A, dropy, 7 strun, bas 4 i 5 strun) z wyciszeniem na czas strojenia.
- Bramka szumów z pełnymi ustawieniami (przycisk „Bramka”), na zły, szumiący sprzęt: próg, redukcja, atak, podtrzymanie, zanikanie, histereza, filtr przydźwięku sieci 50/60 Hz, odszumianie góry, „Naucz się szumu”, 6 gotowych ustawień.
- Korektor i analizator widma w osobnym oknie: złap punkt na krzywej i przesuń (góra/dół = głośność pasma, lewo/prawo = częstotliwość, kółko myszy = szerokość, dwuklik = wyzeruj, prawy przycisk = rodzaj pasma).
- **Automat perkusyjny** (przycisk „Perkusja”, od 1.5): siatka do wyklikania rytmu (15 bębnów i blach, do 4 taktów, akcenty, swing, „ludzka ręka”), gotowe rytmy, wczytywanie plików MIDI i granie ich w kółko, zamiana MIDI na siatkę, zapis siatki jako MIDI. 7 wbudowanych zestawów bębnów albo własna wtyczka perkusyjna w formacie VST3. We wtyczce automat może iść równo z tempem programu muzycznego.
- Wszystkie gałki da się automatyzować w programie muzycznym.

## Nazwa

**NAPIERDALATOR™** jest znakiem towarowym autora (Ron Cyanide / FEKALIA DIABŁA) i pozostaje jego własnością, sam i w każdej nazwie programu, także „NAPIERDALATOR™ Eltronus”. Otwarta licencja kodu nie daje praw do tej nazwy.

## Kto jest kto

- Pomysł, koncepcja, brzmienia, nazwy, testy: **Ron Cyanide / FEKALIA DIABŁA**.
- Kod został wygenerowany przy pomocy sztucznej inteligencji (Claude) według poleceń i uwag autora.
- Program i wtyczka są dalej rozwijane. Będą kolejne wersje.

## Dedykacja

**Przede wszystkim dedykuję ten program Sękaczowi – mojemu zajebistemu druhowi i przyjacielowi. Trzymaj się, Bracie, mam nadzieję, że się jeszcze spotkamy.**

Ukłon i hołd dla wszystkich ziomali ze starej ekipy z parku z lat 90.
Pamięci tych, co odeszli: **Sękacz, Praezy, Marek, Brzoza** – R.I.P.
I dla wszystkich innych, których zapomniałem – tych, co są, i tych, co już odeszli. **Ave Ziomy!**

Specjalne pozdrowienia dla: Kurczak Niszczyciel, Death Reich, Imprecation, Saligia, Torment Christ, Innocent Cry, Xedryles, Beerhead. Salut!

## Podoba się?

Zaobserwuj **FEKALIA DIABŁA** na Facebooku – to najlepsze podziękowanie: https://www.facebook.com/share/1BoDjJRAUF/
Tam też zgłaszaj pomysły.

## Zgłaszanie błędów

Program niczego nie wysyła sam. Jeśli się wysypie, przy następnym uruchomieniu pokaże okno z kodem błędu (np. `E100-1A2B3C4D`) i krótkim raportem technicznym: wersja programu, system, rodzaj błędu, ostatnie wiersze dziennika. W raporcie nie ma Twoich plików, nagrań ani nazwy użytkownika. Możesz wtedy kliknąć „Otwórz zgłoszenie” (otworzy się [formularz na GitHubie](https://github.com/strzygaTV/eltronus/issues), zgłoszenie jest publiczne i wysyłasz je sam) albo „Kopiuj” i wkleić raport autorowi. Możesz też nic nie robić.

## Nowe wersje i internet

Przy pierwszym uruchomieniu program pyta, co ma robić z nowymi wersjami:

- **Tak, aktualizuj** – program sam pobiera nową wersję z tej strony, sprawdza jej sumę kontrolną i podmienia swój plik. Nowa wersja działa po ponownym uruchomieniu. Wtyczka w chronionym folderze Windows potrzebuje zgody administratora, więc program pokaże wtedy przycisk „Zainstaluj”.
- **Tylko powiadamiaj** – program tylko powie, że jest nowa wersja, i pokaże przycisk „Pobierz”.
- **Nie** – program w ogóle nie łączy się z internetem.

Program niczego o Tobie nie wysyła. GitHub widzi przy pobieraniu adres IP komputera, jak każda strona w internecie. Wybór zmienisz pod przyciskiem „Język / wygląd”. Sama aktualizacja działa od wersji 1.5.3; starsze wersje trzeba raz pobrać ręcznie.

## Historia wersji

- **1.6.3** (12.12.2026) – **stroik z wyborem wzorca stroju:** A = 440 Hz, 432 Hz i inne (415, 430, 435, 438, 442, 444, 446), wybór jest zapamiętywany. Wszystkie stroje sprawdzone nuta po nucie.
- **1.6.2** (12.12.2026) – dopisek „Jedyne oryginalne źródło”. Nowy ekran powitalny: kartka ze zdjęciem wypalona jak wyjęta z ognia, popiół, w tle koncert. Brzmienia bez zmian.
- **1.6.1** (11.12.2026) – **szlif brzmień.** Wszystkie brzmienia gitarowe wyrównane głośnością (przełączanie presetów nie skacze głośnością), bramka szumów ucisza przerwy w brzmieniach Vox AC30, Marshall JMP i Unitros, żadne brzmienie nie przesterowuje wyjścia. Charakter brzmień bez zmian.
- **1.6.0** (11.12.2026) – **nowa nazwa: NAPIERDALATOR™ Eltronus.** Nowe napisy na wzmacniaczu i kolumnie, nowa nazwa pliku programu i paczki. Ustawienia i własne presety przenoszą się same. Brzmienia bez zmian.
- **1.5.3** (11.12.2026) – autoaktualizacja (tylko za zgodą), własny znak „UNITROS ELTRUS” na wzmacniaczu i kolumnie.
- **1.5.2** (11.12.2026) – zdjęcie autora bez ramki: wygląda jak podarta, zniszczona kartka z ksero.
- **1.5.1** (11.12.2026) – ekran powitalny widać pełne 5 sekund, portret autora także w oknie „O wtyczce / prawa” i w zgłoszeniu błędu, sprawdzanie nowej wersji przez internet (tylko za zgodą).
- **1.5.0** (11.12.2026) – **automat perkusyjny** (siatka, pliki MIDI, wbudowane bębny albo własna wtyczka VST3), zgłaszanie błędów z kodem, ekran powitalny. Wzmacniacz i brzmienia bez zmian.
- **1.0.0** (11.12.2026) – **wersja stabilna po audycie bezpieczeństwa.** Naprawiony błąd pamięci przy wczytywaniu uszkodzonego projektu, plik IR z cudzego projektu nie może wskazywać adresu w sieci, za długi plik IR jest przycinany, zepsute liczby w projekcie zamieniają się na domyślne. Zabezpieczenia Windows (CFG, ASLR, DEP). Brzmienia bez zmian.
- **0.9.16 BETA** (10.12.2026) – porządki w nazwach i opisach: wzmacniacz jest w pełni samodzielnym programem i wtyczką.
- **0.9.15 BETA** (10.12.2026) – osobny program obsługuje ASIO (sterownik karty, najmniejsze opóźnienie); automat próbuje go jako pierwszego, potem ASIO4ALL / FlexASIO, potem zwykłe tryby Windows. Licencja GNU GPL 3 i otwarty kod (folder `zrodla`). Nowa ikona.
- **0.9.14 BETA** (10.12.2026) – osobny program: tryb bezpieczny po awarii przy otwieraniu karty, automat ustawia wejście i wyjście na tym samym interfejsie, dziennik błędów w pliku (Ustawienia dźwięku > Pokaż dziennik błędów).
- **0.9.13 BETA** (10.12.2026) – osobny program: „Ustawienia dźwięku” ma opcję „Ustaw kartę automatycznie” (próbuje kolejnych sterowników Windows i buforów, a przy błędzie pokazuje odpowiedź sterownika).
- **0.9.12 BETA** (10.12.2026) – 16 nowych kostek w pedalboardzie: Strefa metalu, Distortion, Korektor 7 pasm, Tłumik szumów, Oktawer, Blues Drive, Fuzz, Auto-wah, Smyczek, Harmonizer, Flanger, Phaser, Tremolo, Super Chorus, Vibrato, Echo taśmowe. Kostki dokłada się przyciskiem „+”, zdejmuje „×”.
- **0.9.11 BETA** (10.12.2026) – Pedalboard: kompresor, overdrive, szwedzka piła, chorus, delay, pogłos (studio nagraniowe, płyta lat 70, sprężyna, hala, katedra, sala prób), echo cyfrowe / taśmowe lat 70 / slapback, limiter na końcu toru. Nowe brzmienie i kolumna STAY BRUTAL. Nazwa NAPIERDALATOR™.
- **0.9.10 BETA** (10.12.2026) – wersja angielska i polska do wyboru oraz druga, nowoczesna skórka (przycisk „Język / wygląd”); w paczce README_EN.txt.
- **0.9.9 BETA** (10.12.2026) – osobny program: poprawka awarii przy zmianie urządzenia dźwiękowego; w pliku CZYTAJ porady, gdy Windows nie chce otworzyć karty.
- **0.9.8 BETA** (10.12.2026) – porządna bramka szumów w osobnym oknie: filtr przydźwięku 50/60 Hz, odszumianie góry, nauka szumu.
- **0.9.7 BETA** (10.12.2026) – szlif: gałki bez trzasków przy kręceniu, przełączanie gitara/bas bez trzasku, czystszy przester basowy, mniejsze zużycie procesora.
- **0.9.6 BETA** (10.12.2026) – tryb BAS do prawdziwej gitary basowej (bez oktawera) i 9 brzmień basowych.
- **0.9.5 BETA** (10.12.2026) – stroik pod niskie stroje.
- **0.9.4 BETA** (10.12.2026) – nowe okno „Korektor i analizator…”: żywe widmo dźwięku i korektor 8-pasmowy z punktami przesuwanymi myszką.
- **0.9.3 BETA** (10.12.2026) – 14 nowych mięsistych brzmień „KAPELE” na wzór znanych zespołów death metalowych. Razem 41 brzmień.
- **0.9.2 BETA** (10.12.2026) – szlif brzmień: czystszy przester (mniej cyfrowych „śmieci”), nowa bramka szumów (cisza w pauzach, nie reaguje na przydźwięk 50 Hz), wyrównana głośność presetów.
- **0.9.1 BETA** (10.12.2026) – wygląd jak prawdziwy Eltronus (czarny panel, kolumna z tabliczką, działający miernik), przycisk „Ustawienia dźwięku…” w osobnym programie, gitara słyszalna od razu, nowa dedykacja.
- **0.9.0 BETA** (09.12.2026) – pierwsze publiczne wydanie.

Numer wersji widać w oknie programu, u góry po prawej.

## Prawa i licencja

© Ron Cyanide / FEKALIA DIABŁA. Program jest bezpłatny i ma otwarty kod na licencji **GNU GPL w wersji 3** ([LICENSE](LICENSE)) z warunkami dodatkowymi autora ([LICENCJA_WARUNKI_DODATKOWE.txt](LICENCJA_WARUNKI_DODATKOWE.txt)). Wolno go używać, kopiować, zmieniać i rozdawać dalej na warunkach tej licencji. Warunki autora, które obowiązują każdego:

1. Autor (Ron Cyanide / FEKALIA DIABŁA) i link do jego strony muszą zostać w kodzie, w opisie i w oknie „O wtyczce / prawa”.
2. Zmieniona wersja musi być wyraźnie oznaczona jako zmieniona: kto i kiedy.
3. Nazwa i znak towarowy NAPIERDALATOR™ nie są objęte licencją. Zmienioną wersję trzeba wydać pod inną nazwą.

Kod źródłowy wtyczki i osobnego programu jest w folderze [zrodla](zrodla). Program jest udostępniany „tak jak jest”, bez gwarancji.

**English:** free and open source under the GNU GPL version 3 with the author's additional terms (attribution must be kept, modified versions must be marked and released under a different name, no rights to the NAPIERDALATOR™ name and mark). Source code: folder [zrodla](zrodla).

Zbudowano na JUCE (licencja AGPL 3). ASIO is a trademark and software of Steinberg Media Technologies GmbH. VST is a registered trademark of Steinberg Media Technologies GmbH.

Kolumny i mikrofony to model matematyczny, a nie pomiary prawdziwego sprzętu. Nazwy „57”, „421”, „V30”, „Greenback” oraz nazwy zespołów i sprzętu w presetach opisują tylko styl brzmienia; należą do swoich właścicieli, a program nie jest z nimi powiązany. Wygląd nawiązuje do polskiego wzmacniacza Eltronus jako hołd; grafika jest narysowana od zera (render komputerowy), to nie są zdjęcia. Znak „UNITROS ELTRUS” na obudowie jest własny, zmyślony; program nie jest powiązany z żadnym producentem sprzętu. Zbudowano na bibliotece JUCE 8. VST jest znakiem towarowym Steinberg Media Technologies GmbH.
