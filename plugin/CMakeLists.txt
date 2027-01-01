# logo, recordings (CC0) and fonts (SIL Open Font Licence, see Resources/fonts)
set(RES ${CMAKE_SOURCE_DIR}/Resources)
juce_add_binary_data(MusicData SOURCES ${RES}/strange_loop_mobius.png ${RES}/fonts/pixelify.ttf ${RES}/fonts/rubik.ttf ${RES}/fonts/rubik-medium.ttf ${RES}/fonts/fell.ttf ${RES}/fonts/alegreya.ttf ${RES}/fonts/alegreyabold.ttf ${RES}/samples/violin.ogg ${RES}/samples/viola.ogg ${RES}/samples/cello.ogg ${RES}/samples/keys.ogg ${RES}/samples/ravi.ogg ${RES}/samples/otto.ogg ${RES}/samples/slainte.ogg ${RES}/samples/piano.ogg ${RES}/samples/bass.ogg ${RES}/samples/jazz.ogg ${RES}/samples/mud.ogg ${RES}/samples/metal.ogg)
set_target_properties(MusicData PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/Source)
set(MUSIC_SOURCES ${SRC}/Processor.cpp ${SRC}/Editor.cpp)
set(MUSIC_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 MUSIC_VERSION="${PROJECT_VERSION}")
set(PLAIN_DEFS ${MUSIC_DEFS} JUCE_PLUGINHOST_VST3=0)

# The plugin codes are stored in projects: never change them.
function(music_plugin target code bundle name)
    juce_add_plugin(${target}
        COMPANY_NAME "Strange Loop"
        PLUGIN_MANUFACTURER_CODE Stlp
        PLUGIN_CODE ${code}
        BUNDLE_ID ${bundle}
        PRODUCT_NAME "${name}"
        FORMATS VST3 Standalone
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Instrument Synth)
    target_sources(${target} PRIVATE ${MUSIC_SOURCES})
    target_link_libraries(${target} PRIVATE MusicData musiccore juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
endfunction()
music_plugin(MusicPeople Mspl com.strangeloop.musicpeople "Music People")
target_compile_definitions(MusicPeople PUBLIC ${PLAIN_DEFS})

if(NOT WIN32)
    # developer checks: the processor driven like a host would, and the window drawn to PNGs
    function(music_check target name)
        juce_add_console_app(${target})
        target_sources(${target} PRIVATE ${CMAKE_SOURCE_DIR}/tests/plugin_tests.cpp ${MUSIC_SOURCES})
        target_include_directories(${target} PRIVATE Source)
        target_compile_definitions(${target} PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="${name}")
        target_link_libraries(${target} PRIVATE MusicData musiccore juce::juce_audio_utils juce::juce_recommended_config_flags)
    endfunction()
    music_check(MusicPluginTest "Music People")
    target_compile_definitions(MusicPluginTest PRIVATE ${PLAIN_DEFS})
endif()
