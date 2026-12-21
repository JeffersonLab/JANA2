// Copyright 2025, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#include "EventIdentification_Coincidence_factory.h"


EventIdentification_Coincidence_factory::EventIdentification_Coincidence_factory() {
    SetTypeName(NAME_OF_THIS);
    SetLevel(JEventLevel::Timeframe);

    m_hits_in.SetRequestedDatabundleNames({"detA", "detB"});
    m_hits_in.SetLevel(JEventLevel::Timeframe);
}


void EventIdentification_Coincidence_factory::Process(const JEvent& /*event*/) {

    const auto& det_names = m_hits_in.GetRealizedDatabundleNames();
    const uint64_t window  = m_window_ns();

    // Accumulate per-detector energy sums for each bunch crossing.
    // Bunch crossing index bc covers the half-open interval [bc*window, (bc+1)*window) ns.
    std::map<uint64_t, std::vector<double>> sums; // bc_idx -> energy[det_i]
    for (size_t det_i = 0; det_i < det_names.size(); ++det_i) {
        for (const CalorimeterHit* hit : m_hits_in()[det_i]) {
            uint64_t bc = hit->time / window;
            sums[bc].resize(det_names.size(), 0.0);
            sums[bc][det_i] += hit->energy;
        }
    }

    // Build a name->index lookup so thresholds can be accessed by detector name.
    std::map<std::string, size_t> det_index;
    for (size_t i = 0; i < det_names.size(); ++i) {
        det_index[det_names[i]] = i;
    }

    // Emit one EventBoundary per bunch crossing that passes the coincidence criterion.
    for (const auto& [bc, energy] : sums) {
        bool passes = true;
        for (const std::string& det : m_coincide_detectors()) {
            auto it = det_index.find(det);
            if (it == det_index.end()) continue; // detector not in input list, skip
            size_t i = it->second;
            double threshold = (i < m_thresholds().size()) ? m_thresholds()[i] : 0.0;
            if (energy[i] < threshold) {
                passes = false;
                break;
            }
        }

        if (passes) {
            uint64_t begin_ns = bc * window;
            uint64_t end_ns   = (bc + 1) * window;
            auto* boundary = new EventBoundary;
            for (const std::string& det : det_names) {
                boundary->intervals[det] = {begin_ns, end_ns};
            }
            m_boundaries_out().push_back(boundary);
        }
    }
}
