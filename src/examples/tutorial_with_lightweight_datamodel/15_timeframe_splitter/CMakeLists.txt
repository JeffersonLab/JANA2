
add_jana_library(lw_timeframe_splitter_common
    SOURCES
        EventIdentification_Coincidence_factory.cc
    PUBLIC_HEADER
        EventIdentification_Coincidence_factory.h
        TimeframeSplitter.h
)
target_link_libraries(lw_timeframe_splitter_common PUBLIC lw_datamodel)

add_jana_plugin(lw_timeframe_splitter
    SOURCES timeframe_splitter_plugin.cc
)
target_link_libraries(lw_timeframe_splitter PUBLIC lw_timeframe_splitter_common)
