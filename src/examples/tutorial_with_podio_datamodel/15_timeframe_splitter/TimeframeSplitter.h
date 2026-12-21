// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

#include <JANA/JEventUnfolder.h>
#include <JANA/Components/JHasInputs.h>
#include <JANA/Components/JPodioOutput.h>
#include <jana2_tutorial_podio_datamodel/CalorimeterHitCollection.h>
#include <jana2_tutorial_podio_datamodel/EventBoundaryCollection.h>
#include <jana2_tutorial_podio_datamodel/EventHeaderCollection.h>


// Physics events are numbered as: timeframe_number * MAX + child_idx.
// Tests use this constant to predict event numbers without coupling to internals.
static constexpr uint64_t JANA2_TUTORIAL_MAX_EVENTS_PER_TIMEFRAME = 10000;


// TimeframeSplitter unfolds each Timeframe JEvent into zero or more
// PhysicsEvent JEvents.  For every EventBoundary produced by
// EventIdentification_Coincidence_factory it emits one child event containing:
//   - cloned CalorimeterHit collections (detA, detB) filtered to the window
//     with timestamps shifted by each detector window's time offset
//   - an EventHeader recording provenance
//
// Hits are deep-copied via clone() so the child events are fully independent
// of the parent and can be processed or written concurrently.

struct TimeframeSplitter : public JEventUnfolder {

    PodioInput<EventBoundary>          m_boundaries_in {this};
    VariadicPodioInput<CalorimeterHit> m_hits_in       {this};

    VariadicPodioOutput<CalorimeterHit> m_hits_out    {this};
    PodioOutput<EventHeader>            m_header_out  {this};

    TimeframeSplitter();
    Result Unfold(const JEvent& parent, JEvent& child, int child_idx) override;
};
