// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#include "EventIdentification_Coincidence_factory.h"
#include <JANA/Utils/JEventLevel.h>

#include <map>


EventIdentification_Coincidence_factory::EventIdentification_Coincidence_factory() {
    SetTypeName(NAME_OF_THIS);
    SetLevel(JEventLevel::Timeframe);

    // Look for collections named "detA" and "detB" in the Timeframe event.
    m_hits_in.SetRequestedCollectionNames({"detA", "detB"});
    m_hits_in.SetLevel(JEventLevel::Timeframe);

    // Publish with unique name "EventBoundary" (no tag suffix).
    m_boundaries_out.SetShortName("");
}


void EventIdentification_Coincidence_factory::Process(const JEvent& /*event*/) {

    const uint64_t window        = m_window_ns();
    const auto&    det_names     = m_hits_in.GetRealizedCollectionNames();
    const auto&    coinc_dets    = m_coincide_detectors();
    const auto&    thresholds    = m_thresholds();

    // Map detector name → index into det_names / m_hits_in()
    std::map<std::string, size_t> det_index;
    for (size_t i = 0; i < det_names.size(); ++i) {
        det_index[det_names[i]] = i;
    }

    // Accumulate per-bunch-crossing energy deposit per detector.
    // sums[bc][i] = total energy deposited by detector i in bunch crossing bc.
    std::map<uint64_t, std::vector<double>> sums;
    const auto hits_per_det = m_hits_in();
    for (size_t i = 0; i < hits_per_det.size(); ++i) {
        for (const CalorimeterHit hit : *hits_per_det[i]) {
            uint64_t bc = hit.getTime() / window;
            auto& row = sums[bc];
            if (row.empty()) row.resize(det_names.size(), 0.0);
            row[i] += hit.getEnergy();
        }
    }

    // Emit one EventBoundary for every BC where every required detector
    // exceeded its threshold.
    for (const auto& [bc, energy] : sums) {
        bool passes = true;
        for (size_t ci = 0; ci < coinc_dets.size(); ++ci) {
            auto it = det_index.find(coinc_dets[ci]);
            if (it == det_index.end()) { passes = false; break; }
            size_t i         = it->second;
            double threshold = (ci < thresholds.size()) ? thresholds[ci] : 0.0;
            if (energy[i] < threshold) { passes = false; break; }
        }
        if (!passes) continue;

        // Emit one EventBoundary with one DetectorWindow per coincidence detector.
        // Windows are added in coinc_dets order, which matches the VariadicInput
        // detector sequence so splitters can use direct index access.
        auto boundary = m_boundaries_out()->create();
        const uint64_t begin_ns = bc * window;
        const uint64_t end_ns   = (bc + 1) * window;
        for (size_t ci = 0; ci < coinc_dets.size(); ++ci) {
            // Express each cloned hit's timestamp relative to this BC's start.
            boundary.addToWindows({begin_ns, end_ns, begin_ns});
        }
    }
}
