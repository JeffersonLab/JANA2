// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

// TimeframeTestFixture is the shared contract between TimeframeTestSource and
// PhysicsEventTestProcessor. The test author populates it before calling app.Run(),
// and inspects it afterwards.
//
// THREADING MODEL
// ---------------
// JANA processes physics events in parallel across many threads. The fixture is
// designed so that every read during app.Run() is lock-free:
//
//   - `inputs`  is written once by the test, then only read by the source.
//   - `expected` is written once by the test, then only read by the processor.
//   - `failures` is the only write-during-run field; it is protected by a mutex.
//
// Because inputs and expected are keyed by event number, each worker thread can
// look up its own data without coordination.

#include <CalorimeterHit.h>
#include <map>
#include <mutex>
#include <string>
#include <vector>


struct TimeframeTestFixture {

    // -----------------------------------------------------------------------
    // Input side: one entry per Timeframe event emitted by TimeframeTestSource
    // -----------------------------------------------------------------------
    struct TimeframeInput {
        std::vector<CalorimeterHit> detA_hits;
        std::vector<CalorimeterHit> detB_hits;
    };
    std::map<uint64_t, TimeframeInput> inputs;  // key = timeframe number


    // -----------------------------------------------------------------------
    // Output side: one entry per expected PhysicsEvent
    //
    // Physics event numbers are assigned by TimeframeSplitter as:
    //   event_nr = timeframe_nr * JANA2_TUTORIAL_MAX_EVENTS_PER_TIMEFRAME + child_idx
    //
    // child_idx is the 0-based position of the EventBoundary in the vector
    // produced by EventIdentification_Coincidence_factory, which iterates bunch
    // crossings in ascending time order.
    // -----------------------------------------------------------------------
    struct PhysicsEventExpectation {
        size_t detA_hit_count = 0;
        size_t detB_hit_count = 0;
    };
    std::map<uint64_t, PhysicsEventExpectation> expected;  // key = physics event number


    // -----------------------------------------------------------------------
    // Validation results (written during app.Run(), checked afterwards)
    // -----------------------------------------------------------------------
    std::mutex            failures_mutex;
    std::vector<std::string> failures;

    void fail(const std::string& msg) {
        std::lock_guard<std::mutex> lock(failures_mutex);
        failures.push_back(msg);
    }
};
