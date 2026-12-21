// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#include "TimeframeSplitter.h"
#include <JANA/Utils/JEventLevel.h>


TimeframeSplitter::TimeframeSplitter() {
    SetTypeName(NAME_OF_THIS);
    SetParentLevel(JEventLevel::Timeframe);
    SetChildLevel(JEventLevel::PhysicsEvent);

    // m_boundaries_in defaults to looking for "EventBoundary" (the type name),
    // which matches the unique name set by EventIdentification_Coincidence_factory.
    m_boundaries_in.SetLevel(JEventLevel::Timeframe);

    m_hits_in.SetRequestedCollectionNames({"detA", "detB"});
    m_hits_in.SetLevel(JEventLevel::Timeframe);

    m_hits_out.SetShortNames({"detA", "detB"});
    m_header_out.SetShortName("header");
}


TimeframeSplitter::Result TimeframeSplitter::Unfold(const JEvent& parent, JEvent& child, int child_idx) {

    const auto* boundaries = m_boundaries_in();

    // A timeframe may contain no coincident bunch-crossings at all.
    // KeepChildNextParent releases the parent without emitting a child event,
    // and DoUnfold resets m_child_number to 0 for this result, so the
    // unfolder is in a valid state for the next timeframe.
    if (boundaries->size() == 0) {
        return Result::KeepChildNextParent;
    }

    // Assign a deterministic event number so processors and tests can key off it.
    child.SetEventNumber(parent.GetEventNumber() * JANA2_TUTORIAL_MAX_EVENTS_PER_TIMEFRAME + child_idx);

    // Record provenance so downstream components know which timeframe and
    // bunch-crossing index produced this physics event.
    m_header_out()->create(
        static_cast<int>(parent.GetRunNumber()),
        static_cast<int>(parent.GetEventNumber()),
        child_idx
    );

    const auto boundary = boundaries->at(child_idx);
    const auto windows  = boundary.getWindows();

    // Clone hits that fall inside each detector's window into the child event's
    // collections.  Windows are indexed to match the VariadicInput detector
    // sequence (detA=0, detB=1, …), so no name lookup is needed.
    // Cloning gives each child event independent ownership, which is required
    // for concurrent downstream processing.
    const auto hits_per_det = m_hits_in();
    for (size_t i = 0; i < hits_per_det.size(); ++i) {
        if (i >= windows.size()) continue;
        const uint64_t begin_ns = windows[i].begin_ns;
        const uint64_t end_ns   = windows[i].end_ns;
        for (const CalorimeterHit hit : *hits_per_det[i]) {
            if (hit.getTime() >= begin_ns && hit.getTime() < end_ns) {
                auto cloned_hit = hit.clone();
                cloned_hit.setTime(hit.getTime() - windows[i].time_offset_ns);
                m_hits_out()[i]->push_back(cloned_hit);
            }
        }
    }

    if (child_idx + 1 < static_cast<int>(boundaries->size())) {
        return Result::NextChildKeepParent;
    }
    return Result::NextChildNextParent;
}
