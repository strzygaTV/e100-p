cmake_minimum_required(VERSION 3.22)
project(Eltron100 VERSION 1.5.3)
set(CMAKE_CXX_STANDARD 17)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # /MT: program dziala bez instalowania bibliotek VC++
endif()

include(FetchContent)
# Jesli masz juz pobrany JUCE 8.0.12, mozna go podac:
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_JUCE=sciezka\do\juce-src
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Eltron100
    FORMATS VST3 Standalone
    PRODUCT_NAME "NAPIERDALATOR"
    COMPANY_NAME "Ron Cyanide - FEKALIA DIABLA"
    BUNDLE_ID com.roncyanide.napierdalator.eltron100
    DESCRIPTION "NAPIERDALATOR Eltron 100 - wzmacniacz gitarowy i automat perkusyjny"
    PLUGIN_MANUFACTURER_CODE Rcyn
    PLUGIN_CODE Elt1
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx Distortion
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/ikona/icon_512.png"
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Eltron100 PRIVATE EltronPlugin.cpp)
target_compile_definitions(Eltron100 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_PLUGINHOST_VST3=1)   # PLUGINHOST: automat perkusyjny moze wczytac wtyczke perkusyjna VST3 uzytkownika
# ASIO: od 0.9.15 program jest na licencji GNU GPL v3 (otwarty kod), wiec ASIO SDK (dolaczone do JUCE 8.0.12) jest uzywane na GPL v3.
# ASIO is a trademark and software of Steinberg Media Technologies GmbH.
option(ELTRON_ASIO "Wbuduj ASIO (Windows)" ON)
if(ELTRON_ASIO AND WIN32)
    target_compile_definitions(Eltron100 PUBLIC JUCE_ASIO=1 ELTRON_ASIO_BUILD=1)
endif()
if(MSVC)
    target_compile_options(Eltron100 PRIVATE /utf-8)
    # Zabezpieczenia systemowe Windows: ochrona przeplywu sterowania (CFG), losowy uklad pamieci (ASLR), zakaz wykonywania danych (DEP), ochrona stosu (/GS).
    target_compile_options(Eltron100 PUBLIC /guard:cf /GS /Zi)
    # /DEBUG + /Zi: obok programu powstaje plik .pdb (mapa kodu). Nie trafia do paczki; sluzy autorowi do odczytania "miejsca" ze zgloszenia bledu.
    target_link_options(Eltron100 PUBLIC /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /DEBUG /OPT:REF /OPT:ICF "/PDBALTPATH:%_PDB%")
endif()
target_link_libraries(Eltron100 PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_cryptography juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Testy (Linux): cmake -DELTRON_TESTS=ON ; cel EltronTest
option(ELTRON_TESTS "Buduj testy" OFF)
if(ELTRON_TESTS)
    juce_add_console_app(EltronTest PRODUCT_NAME "EltronTest")
    target_sources(EltronTest PRIVATE test/test_eltron.cpp)
    target_include_directories(EltronTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(EltronTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(EltronTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_cryptography juce::juce_recommended_config_flags)
endif()
