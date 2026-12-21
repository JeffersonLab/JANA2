// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

// =============================================================================
// Integration tests for TimeframeSplitter (full Timeframe → PhysicsEvent
// pipeline, PODIO datamodel)
//
// Testing a JEventUnfolder requires exercising two event hierarchy levels.
// The pattern uses three parts:
//
//  1. TimeframeTestFixture  — shared contract between source and processor.
//  2. TimeframeTestSource   — JEventSource at JEventLevel::Timeframe that
//     emits one event per fixture.inputs entry and inserts PODIO hit
//     collections.
//  3. PhysicsEventTestProcessor — JEventProcessor at JEventLevel::PhysicsEvent
//     that validates hit counts against fixture.expected.
//
// A test case wires them together, calls app.Run(true), then checks
// fixture.failures with a standard Catch2 REQUIRE.
//
// PHYSICS EVENT NUMBERING
// -----------------------
// TimeframeSplitter assigns children numbers as:
//   event_nr = timeframe_nr * JANA2_TUTORIAL_MAX_EVENTS_PER_TIMEFRAME + child_idx
//
// child_idx is the 0-based position of the passing bunch crossing in the
// EventBoundary collection, sorted by ascending time (std::map order in the
// factory).
//
// HIT OWNERSHIP
// -------------
// Unlike the lightweight version (which uses NOT_OBJECT_OWNER / subset
// collections), hits are deep-copied via CalorimeterHit::clone() so each
// child event owns independent data suitable for concurrent processing.
// =============================================================================

#include <catch.hpp>

#include <JANA/JApplication.h>
#include <JANA/JFactoryGenerator.h>

#include "EventIdentification_Coincidence_factory.h"
#include "TimeframeSplitter.h"
#include "TimeframeTestFixture.h"
#include "TimeframeTestSource.h"
#include "PhysicsEventTestProcessor.h"


static TimeframeTestFixture::HitData make_hit(uint64_t cell_id, double energy, uint64_t time_ns) {
    return {cell_id, 0, 0, 0.0, 0.0, 0.0, energy, time_ns};
}

static bool run_pipeline(TimeframeTestFixture& fixture) {
    JApplication app;
    app.SetParameterValue("jana:loglevel", "trace");
    app.Add(new TimeframeTestSource(&fixture));
    app.Add(new JFactoryGeneratorT<EventIdentification_Coincidence_factory>());
    app.Add(new TimeframeSplitter);
    app.Add(new PhysicsEventTestProcessor(&fixture));
    app.Run(true);
    return fixture.failures.empty();
}


TEST_CASE("Integration: single timeframe produces one physics event") {
    // Timeframe 0 has one coincident BC → child_idx=0
    // Physics event number = 0 * JANA2_TUTORIAL_MAX_EVENTS_PER_TIMEFRAME + 0 = 0
    TimeframeTestFixture fixture;

    fixture.inputs[0] = {
        .detA_hits = {make_hit(0, 0.5, 100)},
        .detB_hits = {make_hit(0, 0.5, 100)},
    };

    fixture.expected[0] = {.detA_hit_count = 1, .detB_hit_count = 1};

    REQUIRE(run_pipeline(fixture));
}


TEST_CASE("Integration: hits outside the window are excluded and timestamps are aligned") {
    // BC 0 [0, 1000): detA=0.5 GeV, detB=0.5 GeV → passes.
    // BC 2 [2000, 3000): detA=0.5 GeV, detB=0.5 GeV → passes.
    // BC 1 [1000, 2000): detA only → rejected, no physics event.
    //
    // child_idx 0 → BC 0 → event number 0
    // child_idx 1 → BC 2 → event number 1
    TimeframeTestFixture fixture;

    fixture.inputs[0] = {
        .detA_hits = {make_hit(0, 0.5, 100),    // BC 0
                      make_hit(1, 0.5, 1500),   // BC 1 — detA only, rejected
                      make_hit(2, 0.5, 2100)},  // BC 2
        .detB_hits = {make_hit(0, 0.5, 100),    // BC 0
                      make_hit(2, 0.5, 2100)},  // BC 2
    };

    fixture.expected[0] = {
        .detA_hit_count = 1, .detB_hit_count = 1,
        .detA_hit_times_ns = {100}, .detB_hit_times_ns = {100}
    };  // BC 0: offset is zero
    fixture.expected[1] = {
        .detA_hit_count = 1, .detB_hit_count = 1,
        .detA_hit_times_ns = {100}, .detB_hit_times_ns = {100}
    };  // BC 2: subtract the 2000 ns window start from each hit

    REQUIRE(run_pipeline(fixture));
}


TEST_CASE("Integration: empty timeframe produces no physics events and does not hang") {
    // Timeframe 0: no hits → no boundaries → no physics events.
    // Timeframe 1: one coincident BC → one physics event.
    //
    // The splitter must return KeepChildNextParent for timeframe 0 so that:
    //   - no spurious child event is emitted
    //   - the parent event is released back to the pool (otherwise the
    //     timeframe pool depletes and the pipeline hangs before timeframe 1
    //     is ever processed)
    //   - m_child_number is reset to 0 so timeframe 1 starts at child_idx 0
    TimeframeTestFixture fixture;

    fixture.inputs[0] = {};  // empty — no detA or detB hits
    fixture.inputs[1] = {
        .detA_hits = {make_hit(0, 0.5, 100)},
        .detB_hits = {make_hit(0, 0.5, 100)},
    };

    constexpr uint64_t M = JANA2_TUTORIAL_MAX_EVENTS_PER_TIMEFRAME;
    fixture.expected[1*M + 0] = {.detA_hit_count = 1, .detB_hit_count = 1};

    REQUIRE(run_pipeline(fixture));
}


TEST_CASE("Integration: multiple timeframes are split independently") {
    // Timeframe 0: 1 coincident BC → physics event 0
    // Timeframe 1: 2 coincident BCs → physics events 10000 and 10001
    TimeframeTestFixture fixture;

    fixture.inputs[0] = {
        .detA_hits = {make_hit(0, 0.5, 100)},
        .detB_hits = {make_hit(0, 0.5, 100)},
    };
    fixture.inputs[1] = {
        .detA_hits = {make_hit(0, 0.5, 100), make_hit(1, 0.5, 1100)},
        .detB_hits = {make_hit(0, 0.5, 100), make_hit(1, 0.5, 1100)},
    };

    constexpr uint64_t M = JANA2_TUTORIAL_MAX_EVENTS_PER_TIMEFRAME;
    fixture.expected[0*M + 0] = {.detA_hit_count = 1, .detB_hit_count = 1};
    fixture.expected[1*M + 0] = {.detA_hit_count = 1, .detB_hit_count = 1};
    fixture.expected[1*M + 1] = {.detA_hit_count = 1, .detB_hit_count = 1};

    REQUIRE(run_pipeline(fixture));
}
