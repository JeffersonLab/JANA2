
add_jana_plugin(lw_timeframe_splitter
    SOURCES timeframe_splitter_plugin.cc
)
target_link_libraries(lw_timeframe_splitter PUBLIC lw_datamodel)
