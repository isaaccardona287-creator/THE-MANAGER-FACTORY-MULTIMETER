cmake_minimum_required(VERSION 3.22)
project(TMFMultiMeter VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(TMF_BUILD_PLUGIN "Compilar el plugin (descarga JUCE)" ON)
option(TMF_BUILD_AAX "Compilar AAX (leer docs/ARQUITECTURA.md: licencia de Avid)" OFF)

enable_testing()
add_executable(dsp_tests Tests/dsp_tests.cpp)
target_include_directories(dsp_tests PRIVATE Source)
add_test(NAME dsp COMMAND dsp_tests)

if(TMF_BUILD_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                            GIT_TAG 9.0.7 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)

  set(TMF_FORMATS VST3)
  if(TMF_BUILD_AAX)
    list(APPEND TMF_FORMATS AAX)
  endif()

  juce_add_plugin(TMFMultiMeter
    PRODUCT_NAME "THE MANAGER FACTORY MULTIMETER"
    COMPANY_NAME "The Manager Factory"
    PLUGIN_MANUFACTURER_CODE Tmfa
    PLUGIN_CODE Tmmm
    BUNDLE_ID com.themanagerfactory.multimeter
    AAX_IDENTIFIER com.themanagerfactory.multimeter
    VST3_CATEGORIES Fx Analyzer
    AAX_CATEGORY SoundField
    FORMATS ${TMF_FORMATS})

  target_sources(TMFMultiMeter PRIVATE Source/PluginProcessor.cpp)
  target_compile_definitions(TMFMultiMeter PUBLIC
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(TMFMultiMeter
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

  # Prueba del procesador real: audio intacto y recuperacion de sesion.
  juce_add_console_app(processor_tests)
  target_sources(processor_tests PRIVATE Tests/processor_tests.cpp Source/PluginProcessor.cpp)
  target_include_directories(processor_tests PRIVATE Source)
  target_compile_definitions(processor_tests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JucePlugin_Name="TMF")
  target_link_libraries(processor_tests PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
  add_test(NAME processor COMMAND processor_tests)
endif()
