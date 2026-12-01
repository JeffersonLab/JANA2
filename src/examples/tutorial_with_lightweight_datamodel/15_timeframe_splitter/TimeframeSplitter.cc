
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

TimeframeSplitter::Result TimeframeSplitter::Unfold(const JEvent&, JEvent&, int child_idx) {

    const auto& boundaries = m_boundaries_in();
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


