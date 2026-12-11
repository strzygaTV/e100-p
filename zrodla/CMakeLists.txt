cmake_minimum_required(VERSION 3.22)
project(Eltronus VERSION 1.6.1)
set(CMAKE_CXX_STANDARD 17)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # /MT: program dziala bez instalowania bibliotek VC++
endif()

include(FetchContent)
# Jesli masz juz pobrany JUCE 8.0.12, mozna go podac:
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_JUCE=sciezka\do\juce-src
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Eltronus
    FORMATS VST3 Standalone
    PRODUCT_NAME "NAPIERDALATOR"
    COMPANY_NAME "Ron Cyanide - FEKALIA DIABLA"
    BUNDLE_ID com.roncyanide.napierdalator.eltronus
    DESCRIPTION "NAPIERDALATOR Eltronus - wzmacniacz gitarowy i automat perkusyjny"
    PLUGIN_MANUFACTURER_CODE Rcyn
    PLUGIN_CODE Elt1
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx Distortion
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/ikona/icon_512.png"
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Eltronus PRIVATE EltronusPlugin.cpp)
target_compile_definitions(Eltronus PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_PLUGINHOST_VST3=1)   # PLUGINHOST: automat perkusyjny moze wczytac wtyczke perkusyjna VST3 uzytkownika
# ASIO: od 0.9.15 program jest na licencji GNU GPL v3 (otwarty kod), wiec ASIO SDK (dolaczone do JUCE 8.0.12) jest uzywane na GPL v3.
# ASIO is a trademark and software of Steinberg Media Technologies GmbH.
option(ELTRONUS_ASIO "Wbuduj ASIO (Windows)" ON)
if(ELTRONUS_ASIO AND WIN32)
    target_compile_definitions(Eltronus PUBLIC JUCE_ASIO=1 ELTRONUS_ASIO_BUILD=1)
endif()
if(MSVC)
    target_compile_options(Eltronus PRIVATE /utf-8)
    # Zabezpieczenia systemowe Windows: ochrona przeplywu sterowania (CFG), losowy uklad pamieci (ASLR), zakaz wykonywania danych (DEP), ochrona stosu (/GS).
    target_compile_options(Eltronus PUBLIC /guard:cf /GS /Zi)
    # /DEBUG + /Zi: obok programu powstaje plik .pdb (mapa kodu). Nie trafia do paczki; sluzy autorowi do odczytania "miejsca" ze zgloszenia bledu.
    target_link_options(Eltronus PUBLIC /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /DEBUG /OPT:REF /OPT:ICF "/PDBALTPATH:%_PDB%")
endif()
target_link_libraries(Eltronus PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_cryptography juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Testy (Linux): cmake -DELTRONUS_TESTS=ON ; cel EltronusTest
option(ELTRONUS_TESTS "Buduj testy" OFF)
if(ELTRONUS_TESTS)
    juce_add_console_app(EltronusTest PRODUCT_NAME "EltronusTest")
    target_sources(EltronusTest PRIVATE test/test_eltronus.cpp)
    target_include_directories(EltronusTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(EltronusTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(EltronusTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_cryptography juce::juce_recommended_config_flags)
    juce_add_console_app(EltronusPomiary PRODUCT_NAME "EltronusPomiary")
    target_sources(EltronusPomiary PRIVATE test/pomiary_brzmien.cpp)
    target_include_directories(EltronusPomiary PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(EltronusPomiary PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 ELT_DSP="EltronusDSP.h" ELT_PRE="EltronusPresets.h")
    target_link_libraries(EltronusPomiary PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
