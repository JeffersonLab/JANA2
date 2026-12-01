// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

// =============================================================================
// Factory-only tests for EventIdentification_Coincidence_factory
//
// These use the single-event approach: create a JEvent at Timeframe level,
// insert hits, call event.Get<EventBoundary>(), inspect the result. No source
// or processor is needed.
// =============================================================================

#define CATCH_CONFIG_MAIN
#include <catch.hpp>

#include <JANA/JApplication.h>
#include <JANA/JFactoryGenerator.h>
#include <JANA/JEvent.h>

#include "EventIdentification_Coincidence_factory.h"


static CalorimeterHit* make_hit_ptr(uint32_t cell_id, double energy, uint64_t time_ns) {
    return new CalorimeterHit(cell_id, 0, 0, 0.0, 0.0, 0.0, energy, time_ns);
}


TEST_CASE("EventID factory: single coincident bunch crossing produces one boundary") {
    JApplication app;
    app.Add(new JFactoryGeneratorT<EventIdentification_Coincidence_factory>());

    auto event = std::make_shared<JEvent>(&app);
    event->SetLevel(JEventLevel::Timeframe);

    // Both detectors have a hit in BC 0  ([0, 1000) ns with default window=1000).
    // Both energies exceed the default threshold of 0.1 GeV.
    event->Insert(make_hit_ptr(0, 0.5, 100), "detA");
    event->Insert(make_hit_ptr(0, 0.5, 200), "detB");

    auto boundaries = event->Get<EventBoundary>();

    REQUIRE(boundaries.size() == 1);
    REQUIRE(boundaries[0]->intervals.count("detA") == 1);
    REQUIRE(boundaries[0]->intervals.count("detB") == 1);
    REQUIRE(boundaries[0]->intervals.at("detA").first  == 0);
    REQUIRE(boundaries[0]->intervals.at("detA").second == 1000);
}


TEST_CASE("EventID factory: only the coincident bunch crossing survives") {
    // BC 0: both detectors fire above threshold → 1 boundary.
    // BC 1: only detA fires above threshold     → rejected.
    JApplication app;
    app.Add(new JFactoryGeneratorT<EventIdentification_Coincidence_factory>());

    auto event = std::make_shared<JEvent>(&app);
    event->SetLevel(JEventLevel::Timeframe);

    event->Insert<CalorimeterHit>(
        {make_hit_ptr(0, 0.5, 100),   // BC 0
                make_hit_ptr(1, 0.5, 1100)},  // BC 1 — detA alone
        "detA");
    event->Insert(
        make_hit_ptr(0, 0.5, 200),   // BC 0 only
        "detB");

    auto boundaries = event->Get<EventBoundary>();

    REQUIRE(boundaries.size() == 1);
    REQUIRE(boundaries[0]->intervals.at("detA").first == 0);
}


TEST_CASE("EventID factory: hits below threshold do not create a boundary") {
    JApplication app;
    app.Add(new JFactoryGeneratorT<EventIdentification_Coincidence_factory>());

    auto event = std::make_shared<JEvent>(&app);
    event->SetLevel(JEventLevel::Timeframe);

    // 0.05 GeV < default threshold of 0.1 GeV.
    event->Insert(make_hit_ptr(0, 0.05, 100), "detA");
    event->Insert(make_hit_ptr(0, 0.05, 100), "detB");

    auto boundaries = event->Get<EventBoundary>();

    REQUIRE(boundaries.size() == 0);
}
