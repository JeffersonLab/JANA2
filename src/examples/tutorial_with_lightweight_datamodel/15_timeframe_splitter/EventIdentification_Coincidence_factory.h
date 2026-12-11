// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

#include <JANA/JFactory.h>
#include <CalorimeterHit.h>
#include <EventBoundary.h>


class EventIdentification_Coincidence_factory : public JFactory {

    VariadicInput<CalorimeterHit> m_hits_in {this};

    Output<EventBoundary> m_boundaries_out {this};

    Parameter<uint64_t> m_window_ns {this, "window_ns", 1000,
        "Bunch-crossing window size [ns]"};

    Parameter<std::vector<double>> m_thresholds {this, "thresholds", {0.1, 0.1},
        "Energy threshold per detector [GeV], in the same order as the input collections"};

    Parameter<std::vector<std::string>> m_coincide_detectors {this, "coincide_detectors", {"detA", "detB"},
        "Detectors that must all exceed their threshold for a bunch crossing to become a PhysicsEvent"};

public:
    EventIdentification_Coincidence_factory();
    void Process(const JEvent& event) override;
};

