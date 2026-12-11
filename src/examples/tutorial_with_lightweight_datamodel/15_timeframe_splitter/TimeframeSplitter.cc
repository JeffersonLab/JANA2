
#include "TimeframeSplitter.h"
#include "JANA/Utils/JEventLevel.h"


TimeframeSplitter::TimeframeSplitter() {
    SetTypeName(NAME_OF_THIS);
    SetParentLevel(JEventLevel::Timeframe);
    SetChildLevel(JEventLevel::PhysicsEvent);

    m_boundaries_in.SetLevel(JEventLevel::Timeframe);

    m_hits_in.SetRequestedDatabundleNames({"detA", "detB"});
    m_hits_in.SetLevel(JEventLevel::Timeframe);
    m_hits_out.SetShortNames({"detA", "detB"});
    m_hits_out.SetNotOwnerFlag(true);
    m_header_out.SetShortName("header");
}

TimeframeSplitter::Result TimeframeSplitter::Unfold(const JEvent& parent, JEvent& child, int child_idx) {

    const auto& boundaries = m_boundaries_in();

    // A timeframe may contain no coincident bunch-crossings at all.
    // KeepChildNextParent releases the parent without emitting a child event,
    // and DoUnfold resets m_child_number to 0 for this result, so the
    // unfolder is in a valid state for the next timeframe.
    if (boundaries.empty()) {
        return Result::KeepChildNextParent;
    }

    // Assign a deterministic event number so processors and tests can key off it.
    child.SetEventNumber(parent.GetEventNumber() * JANA2_TUTORIAL_MAX_EVENTS_PER_TIMEFRAME + child_idx);

    // Record provenance so downstream components know which timeframe and
    // bunch-crossing index produced this physics event.
    auto* header = new EventHeader;
    header->run_number       = parent.GetRunNumber();
    header->timeframe_number = parent.GetEventNumber();
    header->event_number     = child_idx;
    m_header_out().push_back(header);

    const EventBoundary* boundary = boundaries[child_idx];
    const auto& det_names = m_hits_in.GetRealizedDatabundleNames();

    for (size_t i = 0; i < det_names.size(); ++i) {
        const auto& [begin_ns, end_ns] = boundary->intervals.at(det_names[i]);
        for (const CalorimeterHit* hit : m_hits_in()[i]) {
            if (hit->time >= begin_ns && hit->time < end_ns) {
                m_hits_out()[i].push_back(const_cast<CalorimeterHit*>(hit));
            }
        }
    }

    if (child_idx + 1 < (int) boundaries.size()) {
        return Result::NextChildKeepParent;
    }
    return Result::NextChildNextParent;
}


