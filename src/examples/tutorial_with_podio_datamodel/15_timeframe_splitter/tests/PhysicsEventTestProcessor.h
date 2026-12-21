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

        auto check_times = [&](const auto* hits, const std::vector<uint64_t>& expected_times,
                               const std::string& detector) {
            if (expected_times.empty()) return;
            if (hits->size() != expected_times.size()) {
                fixture->fail("Event #" + std::to_string(event_nr)
                    + ": " + detector + " expected " + std::to_string(expected_times.size())
                    + " hit timestamps, got " + std::to_string(hits->size()));
                return;
            }
            for (size_t i = 0; i < expected_times.size(); ++i) {
                if (hits->at(i).getTime() != expected_times[i]) {
                    fixture->fail("Event #" + std::to_string(event_nr)
                        + ": " + detector + " hit " + std::to_string(i)
                        + " expected timestamp " + std::to_string(expected_times[i])
                        + ", got " + std::to_string(hits->at(i).getTime()));
                }
            }
        };
        check_times(detA, exp.detA_hit_times_ns, "detA");
        check_times(detB, exp.detB_hit_times_ns, "detB");
    }
};
