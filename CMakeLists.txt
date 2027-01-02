# =============================================================================
# Avaruusradio – VST3 instrument (JUCE 8, CMake)
# =============================================================================
# Build (from the project root):
#   cmake -B build -G "Visual Studio 18 2026" -A x64
#   cmake --build build --config Debug --target Avaruusradio_VST3 Avaruusradio_Standalone
#   cmake --build build --config Debug --target AudioPluginHost
# =============================================================================

cmake_minimum_required(VERSION 3.22)

project(Avaruusradio VERSION 4.2.0 LANGUAGES C CXX)   # haara v4 = versio 4 (kehitys); v3 = versio 3; main = versio 2

# JUCE 8 requires C++17; we use C++20 for nicer language features.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Group targets into folders inside the Visual Studio solution.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# -----------------------------------------------------------------------------
# JUCE via FetchContent, pinned to an exact release tag.
# Changing the version is a deliberate decision: edit GIT_TAG and rebuild.
# -----------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15        # latest stable 8.0.x at project creation
    GIT_SHALLOW    TRUE          # download only this tag, not full history
    GIT_PROGRESS   TRUE
)
FetchContent_MakeAvailable(JUCE)

# -----------------------------------------------------------------------------
# The plugin
# -----------------------------------------------------------------------------
juce_add_plugin(Avaruusradio
    COMPANY_NAME              "Attic Workshop"
    PRODUCT_NAME              "Avaruusradio"

    # Four-character IDs. Hosts identify the plugin by these:
    # NEVER change them after the plugin has been used in real projects.
    PLUGIN_MANUFACTURER_CODE  Avru
    PLUGIN_CODE               Avr1

    IS_SYNTH                  TRUE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE

    # Copying into C:\Program Files\Common Files\VST3 needs admin rights,
    # so we leave the .vst3 in the build folder.
    COPY_PLUGIN_AFTER_BUILD   FALSE

    VST3_CATEGORIES           Instrument Synth
    FORMATS                   VST3 Standalone
)

target_sources(Avaruusradio
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/MainPanel.cpp
        Source/MainPanel.h
        Source/UiComponents.cpp
        Source/UiComponents.h
        Source/UiTheme.h
        Source/Parameters.cpp
        Source/Parameters.h
        Source/SafetyChain.cpp
        Source/SafetyChain.h
        Source/SquareOscillator.h
        Source/AudioEngine.cpp
        Source/AudioEngine.h
        Source/KeyboardReceivers.h
        Source/Presets.h
        Source/DevTestFocus.h
        Source/Drift.h
        Source/FlowDiagram.h
        Source/GuidePage.h
        Source/ParamHelp.h
        Source/PanelHelp.h
        Source/TunerFilter.h
        Source/Envelope.h
        Source/Lfo.h
        Source/MixerPage.h
)

# v4 build 3: yhteinen kirjasto (git submodule, s2000591/kirjasto): radioefektit RadioFx.h.
# Vain header-tiedostoja. Huom: omat Source/-tiedostot löytyvät ensin (lainausmerkki-include).
set(KIRJASTO_INCLUDE ${CMAKE_CURRENT_SOURCE_DIR}/lib/kirjasto/include)
if(NOT EXISTS ${KIRJASTO_INCLUDE}/RadioFx.h)
    message(FATAL_ERROR "Kirjasto puuttuu: aja  git submodule update --init")
endif()
target_include_directories(Avaruusradio PUBLIC ${KIRJASTO_INCLUDE})

target_compile_definitions(Avaruusradio
    PUBLIC
        JUCE_WEB_BROWSER=0              # not needed, avoids WebView2 dependency
        JUCE_USE_CURL=0                 # not needed on Windows
        JUCE_VST3_CAN_REPLACE_VST2=0    # we never had a VST2 version
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

# Tehdaspresetit: factory-presets/*.avr upotetaan pluginiin (BinaryData).
# Uusi tehdaspreset = kopioi .avr-tiedosto kansioon ja käännä (nimi = tiedostonimi).
file(GLOB AVARUUSRADIO_FACTORY_PRESETS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/factory-presets/*.avr")
juce_add_binary_data(AvaruusradioFactoryPresets
    HEADER_NAME FactoryPresetData.h
    NAMESPACE FactoryPresetData
    SOURCES ${AVARUUSRADIO_FACTORY_PRESETS})

# v4-sarja omana pakettinaan: lisätään vanhojen perään (numerot säilyvät).
file(GLOB AVARUUSRADIO_V4_PRESETS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/factory-presets/v4/*.avr")
juce_add_binary_data(AvaruusradioFactoryPresetsV4
    HEADER_NAME FactoryPresetDataV4.h
    NAMESPACE FactoryPresetDataV4
    SOURCES ${AVARUUSRADIO_V4_PRESETS})

# Kehitysversion työkalut (presettien DELETE-nappi). Julkaisuun: -DAVARUUSRADIO_DEV_TOOLS=OFF
option(AVARUUSRADIO_DEV_TOOLS "Preset clean-up tools in the top bar" ON)
if(AVARUUSRADIO_DEV_TOOLS)
    target_compile_definitions(Avaruusradio PUBLIC AVARUUSRADIO_DEV_TOOLS=1)
else()
    target_compile_definitions(Avaruusradio PUBLIC AVARUUSRADIO_DEV_TOOLS=0)
endif()

target_link_libraries(Avaruusradio
    PRIVATE
        AvaruusradioFactoryPresetsV4
        AvaruusradioFactoryPresets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# -----------------------------------------------------------------------------
# JUCE AudioPluginHost (for testing the VST3 without a DAW)
# -----------------------------------------------------------------------------
option(AVARUUSRADIO_BUILD_PLUGINHOST "Also build JUCE's AudioPluginHost" ON)

if(AVARUUSRADIO_BUILD_PLUGINHOST)
    add_subdirectory(
        ${juce_SOURCE_DIR}/extras/AudioPluginHost
        ${CMAKE_BINARY_DIR}/AudioPluginHost
    )
endif()

# -----------------------------------------------------------------------------
# Savutestit (v3): ajaa pluginia ilman DAW:ia ja tarkistaa, että ääni pysyy
# rajoissa, presetit latautuvat ja vanha tila muunnetaan. Oletuksena pois päältä.
#   cmake -B build -DAVARUUSRADIO_BUILD_TESTS=ON && cmake --build build --target AvaruusradioTests
# -----------------------------------------------------------------------------
option(AVARUUSRADIO_BUILD_TESTS "Build the headless smoke tests" OFF)
if(AVARUUSRADIO_BUILD_TESTS)
    juce_add_console_app(AvaruusradioTests PRODUCT_NAME "AvaruusradioTests")
    target_sources(AvaruusradioTests PRIVATE Tests/SmokeTests.cpp)
    target_compile_definitions(AvaruusradioTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(AvaruusradioTests PRIVATE Avaruusradio juce::juce_audio_utils juce::juce_dsp
                          juce::juce_recommended_config_flags)
endif()
