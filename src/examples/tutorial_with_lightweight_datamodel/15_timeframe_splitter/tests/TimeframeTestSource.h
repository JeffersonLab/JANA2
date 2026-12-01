// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

// TimeframeTestSource emits one Timeframe-level JEvent per entry in
// fixture.inputs, in ascending order of timeframe number.
//
// THREADING NOTE: JANA serialises calls to Emit(), so the counter below does
// not need to be atomic. Each emitted event gets its event number set to the
// timeframe number so that downstream components (and the fixture) can key off it.

#include "TimeframeTestFixture.h"
#include <JANA/JEventSource.h>
#include <CalorimeterHit.h>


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

        // Copy the value-type hits from the fixture into heap objects so the
        // event can take ownership. CalorimeterHit is trivially copyable.
        std::vector<CalorimeterHit*> detA, detB;
        for (const auto& h : it->second.detA_hits) detA.push_back(new CalorimeterHit(h));
        for (const auto& h : it->second.detB_hits) detB.push_back(new CalorimeterHit(h));

        event.Insert(detA, "detA");
        event.Insert(detB, "detB");

        return Result::Success;
    }
};
