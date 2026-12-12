NAPIERDALATOR – Eltronus
guitar and bass amp for death metal: VST3 plugin + standalone program (Windows 10/11, 64-bit)
VERSION 1.6.3 – stable version (security audit: see AUDYT.txt). Free, open source (GNU GPL 3).

WHO IS WHO
  Idea, concept, tones, names, testing:  Ron Cyanide / FEKALIA DIABŁA (Poland)
  The code was generated with the help of AI (Claude) following the author's instructions and feedback.
  The name is Polish slang, roughly "the thing that hits hard". Eltronus was a Polish solid-state amp from the 1970s.

LIKE IT?
  Follow FEKALIA DIABŁA on Facebook – that is the best thank-you:
  https://www.facebook.com/share/1BoDjJRAUF/
  Report bugs and ideas there too.

LANGUAGE AND SKIN
  On a non-Polish Windows the plugin starts in English. To change it, click "Language / skin" in the top right corner:
  Polski / English, and the skin: "Eltronus" (looks like the real amp) or "modern" (flat, dark).
  The skin changes at once. The language changes after you reopen the plugin window (standalone: after a restart).

NEW IN 1.6.3: TUNER: choice of reference pitch (A = 440 Hz, 432 Hz and others: 415, 430, 435, 438, 442, 444, 446).
The choice is remembered. All tunings re-checked note by note.

NEW IN 1.6.2: note "The only official source" added (see RIGHTS AND LICENCE).
New splash screen: the photo sheet is burnt as if pulled out of a fire, ash, a concert in the background. Sounds unchanged.

NEW IN 1.6.1: SOUND POLISH: all guitar presets are level-matched (no volume jumps when switching), the noise gate
now silences the pauses in the Vox AC30, Marshall JMP and Unitros presets, no preset clips the output.

NEW IN 1.6.0: NEW NAME: NAPIERDALATOR(TM) - Eltronus. Your settings and presets move over automatically.

NEW IN 1.5.3: AUTO-UPDATE (only with your consent). On first start choose "Yes, update", "Only notify me" or "No".
With "Yes" the program downloads a new version from its GitHub page, verifies its checksum and replaces its own
file; the new version runs after a restart. A plugin in the protected Windows plugin folder needs administrator
permission, so the program shows an "Install" button. Change it under "Language / skin".

NEW IN 1.5.1: the splash screen stays for a full 5 seconds; the author's portrait is also shown in the
"About / rights" window. UPDATE CHECK: on first start the program asks whether it may check on the internet
for a new version. If you agree, it downloads one small file with the version number from the program's GitHub
page (GitHub sees your IP address, like any website). It sends nothing about you and installs nothing by
itself: it only shows a notice with a "Download" button. Switch it off under "Language / skin".

NEW IN 1.5.0: DRUM MACHINE ("Drums" button)
  - "Drum machine on" + START: plays a looped beat along with your guitar. In the plugin you can enable
    "Tempo from the host program": the drums then start, stop and keep tempo with the host.
  - BEAT "Grid": program it yourself. Click a cell = hit, further clicks = accent, soft, off. 1, 2 or 4 bars.
    "Starter beats" give you a starting point (rock, thrash, d-beat, double kick, blast beat, doom).
  - BEAT "MIDI file": "Load MIDI…" and the file plays in a loop (General MIDI drum notes). "MIDI → grid" copies
    the start of the file into the grid. "Save as MIDI…" saves your beat.
  - SOUND "Built-in drums": 7 kits. SOUND "Your own VST3 plugin": point to your VST3 drum plugin
    (e.g. MT Power Drum Kit, Steven Slate Drums) and the machine plays its sound.
    A plugin saved in someone else's project is never loaded until you choose it yourself on your computer.
  - BUG REPORTS (standalone): after a crash the program shows an ERROR CODE on the next start and asks whether you
    want to report it. Nothing is ever sent automatically. "Open the report" opens the program's GitHub page with
    the text filled in (public, needs a GitHub account); "Copy" copies it. The report holds only the error code,
    program version, Windows version and a technical trace - no folder names, recordings or personal data.

NEW IN 1.0.0: STABLE VERSION AFTER A SECURITY AUDIT
  - Fixed a memory bug when loading a damaged project. An IR file path coming from someone else's project can no
    longer point to a network address; an over-long IR file is trimmed; broken numbers in a project fall back to
    defaults. Built with the Windows protections CFG, ASLR and DEP. The tones are unchanged.

NEW IN 0.9.15: ASIO + OPEN SOURCE
  - The standalone program now supports ASIO (the card's own driver, lowest latency). The automatic setup tries it
    first, then ASIO4ALL / FlexASIO, then the normal Windows modes.
  - The program is now licensed under the GNU GPL 3 (see RIGHTS AND LICENCE). New icon.

NEW IN 0.9.14: SAFE MODE (standalone)
  If the program closes while opening the sound card, next time it starts with plain Windows audio and tells you so.
  An error log is kept in a file: Audio settings > "Show the error log" (send it to the author if something fails).

NEW IN 0.9.13: AUTOMATIC SOUND CARD SETUP (standalone)
  "Audio settings" now offers "Set up the sound card automatically". The program tries the Windows driver types and
  buffer sizes one by one until the card opens, and shows the driver's own error text if it cannot.

NEW IN 0.9.12: 16 MORE PEDALS
  Before the amp: Metal Zone style, Distortion, 7-band EQ, Noise suppressor, Octaver, Blues Drive, Fuzz, Auto-wah,
  Slow attack, Harmonizer (8 intervals). After the amp: Flanger, Phaser, Tremolo, Super Chorus, Vibrato, Tape echo
  (1-3 heads + spring reverb). Click "+" on the board to add a pedal, "×" to take it off, arrows to reorder.
  The pedals have their own names; the sound is "in the style of" well-known stompboxes, not a copy of any circuit.

NEW IN 0.9.11: PEDALBOARD, LIMITER, "STAY BRUTAL"
  The "Pedalboard" button opens a board of stompboxes. Before the amp: compressor, overdrive, Swedish saw (HM-2 style).
  After the amp: chorus, delay, reverb. Click the footswitch to turn a pedal on, arrows change the order.
  Reverb types: recording studio, 70s plate, spring, large hall, cathedral, rehearsal room.
  Echo types: digital, 70s tape, slapback. The limiter sits last in the chain and keeps the peaks under the ceiling.
  All pedals start switched off, so the existing tones sound the same as before.
  New preset and new cabinet "STAY BRUTAL" (the thickest one) at the top of the preset list.

HOW TO INSTALL
  VST3 plugin (for Reaper, Cubase, FL Studio, Ableton, Studio One etc.):
    1. Copy the whole "NAPIERDALATOR.vst3" folder from "Wtyczka VST3" to:
         C:\Program Files\Common Files\VST3
       (Windows will ask for administrator permission.) Or run ZAINSTALUJ_WTYCZKE.bat.
    2. Rescan plugins in your music software (Reaper, Cubase, FL Studio…). Look for NAPIERDALATOR (vendor: Ron Cyanide - FEKALIA DIABLA).
  Standalone program (nothing else needed):
    1. Run "NAPIERDALATOR Eltronus.exe" from the "Osobny program" folder. Nothing to install.
    2. Click the red "Audio settings…" button at the top and choose your audio interface
       (guitar input, output for headphones or speakers). Smaller buffer = lower latency.
    3. The guitar is live at once. Use headphones or monitors, not laptop speakers next to a microphone.
  Windows may show a blue "Windows protected your PC" window because the program has no paid code signature.
  Click "More info", then "Run anyway".

IF "AUDIO SETTINGS" SHOWS AN ERROR OR THE DEVICE WILL NOT OPEN
  1. Windows 11 blocks the microphone: Settings > Privacy & security > Microphone > turn on
     "Let desktop apps access your microphone".
  2. Input and output must use the same sample rate, e.g. 48000 Hz for both (Sound settings > device properties > Advanced).
  3. Choose the "Windows Audio" type. If it fails, try "DirectSound" (works almost always, more latency).
  4. Close other programs that hold the sound card.

WHAT IS INSIDE
  - 7 amp models, including Eltronus, Buzzsaw (Swedish chainsaw), Brutal Death and NOKAUT.
  - Knobs: Gain, Bass, Mid, Treble, Presence, Level, Gate, Tight. Boost in front of the amp.
  - Cabinet and mics: 11 cabinets, 2 microphones with a mix, mic position and distance, cabinet resonance,
    low cut, high cut, live response curve. You can load your own IR file (WAV).
  - 50 factory tones: 14 "BANDS" (meaty death metal in the style of well-known bands), 8 "NOKAUT", 9 "BASS"
    and 19 classics. Your own presets: Save / Delete.
  - BASS mode: the "Mode: GUITAR" button switches to a bass amp. Plug in a real bass, no octaver.
    6 bass heads, 8 bass cabinets, drive, blend, compressor, EQ, gate.
  - Noise gate with full controls ("Gate" button), made for bad, noisy gear: threshold, reduction, attack, hold,
    release, hysteresis, 50/60 Hz mains hum filter, high-end denoiser, "Learn the noise", 6 gate presets.
  - EQ and spectrum analyser in a separate window: 8 points you drag with the mouse.
  - Tuner for low tunings (E to A, drops, 7 strings, 4 and 5 string bass).
  - All knobs can be automated in the host program.

QUICK START FOR DEATH METAL
  - Start with "NOKAUT – Death 4x12 V30, 57 + 421 (start here)". Adjust GAIN and GATE to your guitar.
  - Boomy in a low tuning: turn up TIGHT or LOW CUT.
  - Too harsh, fizzy: move the mic POSITION towards the edge or lower HIGH CUT.
  - Noisy gear: "Gate" button, choose "Bad gear – strong", mute the strings and click "Learn the noise".

RIGHTS AND LICENCE
  © Ron Cyanide / FEKALIA DIABŁA. Free and open source under the GNU GPL version 3.
  You may use, copy, modify and share it under that licence. The author's terms that apply to everyone:
    1. The author (Ron Cyanide / FEKALIA DIABŁA) and the link to his page must stay in the code, the description
       and the "About / rights" window.
    2. A modified version must be clearly marked as modified: by whom and when.
    3. NAPIERDALATOR™ is a trade mark of the author (Ron Cyanide / FEKALIA DIABŁA) and remains his property, on its own and in every product name, including "NAPIERDALATOR™ Eltronus". The name and the mark are not covered by the licence. A modified version must be released
       under a different name.
  THE ONLY OFFICIAL SOURCE of this program is https://github.com/strzygaTV/eltronus
  A file from anywhere else may have been altered and the author is not responsible for it.
  Compare its SHA-256 checksum with the one on that page; if it differs, it is not the original.
  Full text: LICENSE.txt and LICENCJA_WARUNKI_DODATKOWE.txt in this package. Source: https://github.com/strzygaTV/eltronus
  No warranty. Built with JUCE (AGPL 3). ASIO is a trademark and software of Steinberg Media Technologies GmbH.
  VST is a registered trademark of Steinberg Media Technologies GmbH.
  Gear and band names in the presets only describe a style of tone; they belong to their owners
  and the program is not affiliated with them.
