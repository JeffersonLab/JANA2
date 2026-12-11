
add_jana_library(podio_timeframe_splitter_common
    SOURCES
        EventIdentification_Coincidence_factory.cc
        TimeframeSplitter.cc
    PUBLIC_HEADER
        EventIdentification_Coincidence_factory.h
        TimeframeSplitter.h
    TESTS
        tests/event_identification_coincidence_tests.cc
        tests/timeframe_splitter_tests.cc
)

target_link_libraries(podio_timeframe_splitter_common PUBLIC jana2_tutorial_podio_datamodel)

add_jana_plugin(podio_timeframe_splitter SOURCES timeframe_splitter_plugin.cc)
target_link_libraries(podio_timeframe_splitter PUBLIC podio_timeframe_splitter_common)
