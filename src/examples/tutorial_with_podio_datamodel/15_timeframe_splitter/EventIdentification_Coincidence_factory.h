// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

#include <JANA/JFactory.h>
#include <JANA/Components/JHasInputs.h>
#include <JANA/Components/JPodioOutput.h>
#include <jana2_tutorial_podio_datamodel/CalorimeterHitCollection.h>
#include <jana2_tutorial_podio_datamodel/EventBoundaryCollection.h>

#include <string>
#include <vector>


// EventIdentification_Coincidence_factory runs at Timeframe level.  It reads
// CalorimeterHit collections from two detectors and emits one EventBoundary
// object per bunch-crossing in which all required detectors fire above the
// energy threshold simultaneously.
//
// Each passing EventBoundary holds one DetectorWindow VectorMember per
// coincidence detector.  All windows cover the same bunch-crossing window
// (coincidence logic), but the per-detector structure lets future
// time-alignment code shift individual windows without changing the splitter.
// Windows are ordered to match the VariadicPodioInput detector sequence so
// the splitter can use direct index access instead of name lookups.

class EventIdentification_Coincidence_factory : public JFactory {

    VariadicPodioInput<CalorimeterHit> m_hits_in {this};

    PodioOutput<EventBoundary> m_boundaries_out {this};

    Parameter<uint64_t> m_window_ns {
        this, "window_ns", 1000,
        "Width of one bunch-crossing window [ns]"
    };

    Parameter<std::vector<double>> m_thresholds {
        this, "thresholds", {0.1, 0.1},
        "Per-detector minimum energy deposit required for coincidence [GeV] "
        "(index matches the order of coincide_detectors)"
    };

    Parameter<std::vector<std::string>> m_coincide_detectors {
        this, "coincide_detectors", {"detA", "detB"},
        "Names of the detector collections that must all fire above threshold"
    };

public:

    EventIdentification_Coincidence_factory();
    void Process(const JEvent& event) override;
};
