// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

#include <JANA/JEventUnfolder.h>
#include <JANA/Components/JLightweightOutput.h>
#include <CalorimeterHit.h>
#include <EventBoundary.h>
#include <EventHeader.h>


// Physics events are numbered as: timeframe_number * MAX + child_idx.
// Tests use this constant to predict event numbers without coupling to internals.
static constexpr uint64_t JANA2_TUTORIAL_MAX_EVENTS_PER_TIMEFRAME = 10000;


struct TimeframeSplitter : public JEventUnfolder {

    Input<EventBoundary> m_boundaries_in {this};

    VariadicInput<CalorimeterHit> m_hits_in {this};

    VariadicOutput<CalorimeterHit> m_hits_out {this};
    Output<EventHeader> m_header_out {this};

    TimeframeSplitter();
    Result Unfold(const JEvent& parent, JEvent& child, int child_idx) override;

};
