
add_jana_library(lw_timeframe_splitter_common
    SOURCES
        TimeframeSplitter.cc
        EventIdentification_Coincidence_factory.cc
    PUBLIC_HEADER
        TimeframeSplitter.h
        EventIdentification_Coincidence_factory.h
    TESTS
        tests/timeframe_splitter_tests.cc
        tests/event_identification_coincidence_tests.cc
)
target_link_libraries(lw_timeframe_splitter_common PUBLIC lw_datamodel)

add_jana_plugin(lw_timeframe_splitter
    SOURCES timeframe_splitter_plugin.cc
)
target_link_libraries(lw_timeframe_splitter PUBLIC lw_timeframe_splitter_common)
