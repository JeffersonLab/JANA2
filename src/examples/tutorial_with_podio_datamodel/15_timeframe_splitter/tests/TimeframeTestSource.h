// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

// TimeframeTestSource emits one Timeframe-level JEvent per entry in
// fixture.inputs, in ascending order of timeframe number.
//
// Each hit is copied from the fixture's plain HitData struct into a fresh
// MutableCalorimeterHit before being pushed to a CalorimeterHitCollection.
// This avoids any PODIO ownership issues that would arise from reusing the
// same mutable object across events.
//
// THREADING NOTE: JANA serialises calls to Emit(), so the counter below does
// not need to be atomic.

#include "TimeframeTestFixture.h"
#include <JANA/JEventSource.h>
#include <jana2_tutorial_podio_datamodel/CalorimeterHitCollection.h>
#include <jana2_tutorial_podio_datamodel/MutableCalorimeterHit.h>


struct TimeframeTestSource : public JEventSource {

    TimeframeTestFixture* fixture;

    // Plain counter is safe because Emit() calls are serialised by JANA.
    uint64_t m_next_tf_nr = 0;

    explicit TimeframeTestSource(TimeframeTestFixture* fixture) : fixture(fixture) {
        SetTypeName(NAME_OF_THIS);
        SetCallbackStyle(CallbackStyle::ExpertMode);
        SetLevel(JEventLevel::Timeframe);
    }

    Result Emit(JEvent& event) override {

        auto it = fixture->inputs.find(m_next_tf_nr);
        if (it == fixture->inputs.end()) {
            return Result::FailureFinished;
        }

        const uint64_t tf_nr = m_next_tf_nr++;
        event.SetEventNumber(tf_nr);

        // Build a fresh CalorimeterHitCollection for each detector and
        // insert it into the event.  Collection names follow the
        // "TypeName:shortName" convention so VariadicPodioInput can find
        // them by short name ("detA", "detB").

        CalorimeterHitCollection detA_coll;
        for (const auto& h : it->second.detA_hits) {
            detA_coll.push_back(MutableCalorimeterHit(
                h.cell_id, h.row, h.col, h.x, h.y, h.z, h.energy, h.time));
        }
        event.InsertCollection<CalorimeterHit>(std::move(detA_coll), "CalorimeterHit:detA");

        CalorimeterHitCollection detB_coll;
        for (const auto& h : it->second.detB_hits) {
            detB_coll.push_back(MutableCalorimeterHit(
                h.cell_id, h.row, h.col, h.x, h.y, h.z, h.energy, h.time));
        }
        event.InsertCollection<CalorimeterHit>(std::move(detB_coll), "CalorimeterHit:detB");

        return Result::Success;
    }
};
