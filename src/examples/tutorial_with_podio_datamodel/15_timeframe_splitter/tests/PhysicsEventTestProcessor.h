// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

// PhysicsEventTestProcessor validates each PhysicsEvent against the
// expectations stored in a TimeframeTestFixture.
//
// THREADING NOTE: ProcessSequential() runs with one event at a time, but
// JANA may call it from different worker threads across events.  All reads
// come from the fixture's pre-populated (const during run) `expected` map,
// which requires no locking.  The only shared write is fixture->fail(),
// which is internally mutex-protected.

#include "TimeframeTestFixture.h"
#include <JANA/JEventProcessor.h>
#include <jana2_tutorial_podio_datamodel/CalorimeterHit.h>
#include <jana2_tutorial_podio_datamodel/CalorimeterHitCollection.h>


struct PhysicsEventTestProcessor : public JEventProcessor {

    TimeframeTestFixture* fixture;

    explicit PhysicsEventTestProcessor(TimeframeTestFixture* fixture) : fixture(fixture) {
        SetTypeName(NAME_OF_THIS);
        SetCallbackStyle(CallbackStyle::ExpertMode);
        // Default level is PhysicsEvent, which is what we want.
    }

    void ProcessSequential(const JEvent& event) override {

        const uint64_t event_nr = event.GetEventNumber();

        auto it = fixture->expected.find(event_nr);
        if (it == fixture->expected.end()) {
            fixture->fail("Unexpected physics event #" + std::to_string(event_nr));
            return;
        }

        const auto& exp  = it->second;
        const auto* detA = event.GetCollection<CalorimeterHit>("CalorimeterHit:detA");
        const auto* detB = event.GetCollection<CalorimeterHit>("CalorimeterHit:detB");

        if (detA->size() != exp.detA_hit_count) {
            fixture->fail("Event #" + std::to_string(event_nr)
                + ": detA expected " + std::to_string(exp.detA_hit_count)
                + " hits, got "      + std::to_string(detA->size()));
        }
        if (detB->size() != exp.detB_hit_count) {
            fixture->fail("Event #" + std::to_string(event_nr)
                + ": detB expected " + std::to_string(exp.detB_hit_count)
                + " hits, got "      + std::to_string(detB->size()));
        }
    }
};
