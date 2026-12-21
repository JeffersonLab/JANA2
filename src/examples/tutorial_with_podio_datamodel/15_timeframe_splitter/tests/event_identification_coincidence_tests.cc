// Copyright 2026, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

// =============================================================================
// Factory-only tests for EventIdentification_Coincidence_factory (PODIO)
//
// These use the single-event approach: create a JEvent at Timeframe level,
// insert PODIO CalorimeterHit collections, call
// event->GetCollection<EventBoundary>(), and inspect the result.
// No source or processor is needed.
// =============================================================================

#define CATCH_CONFIG_MAIN
#include <catch.hpp>

#include <JANA/JApplication.h>
#include <JANA/JFactoryGenerator.h>
#include <JANA/JEvent.h>

#include <jana2_tutorial_podio_datamodel/CalorimeterHitCollection.h>
#include <jana2_tutorial_podio_datamodel/MutableCalorimeterHit.h>
#include <jana2_tutorial_podio_datamodel/EventBoundaryCollection.h>

#include "EventIdentification_Coincidence_factory.h"


// Build a single-hit CalorimeterHitCollection and insert it into the event.
static void insert_hit(JEvent& event, const std::string& det,
                       uint64_t cell_id, double energy, uint64_t time_ns) {
    CalorimeterHitCollection coll;
    coll.push_back(MutableCalorimeterHit(cell_id, 0, 0, 0.0, 0.0, 0.0, energy, time_ns));
    event.InsertCollection<CalorimeterHit>(std::move(coll), "CalorimeterHit:" + det);
}

// Build a multi-hit CalorimeterHitCollection and insert it into the event.
static void insert_hits(JEvent& event, const std::string& det,
                        std::vector<MutableCalorimeterHit> hits) {
    CalorimeterHitCollection coll;
    for (auto& h : hits) coll.push_back(h);
    event.InsertCollection<CalorimeterHit>(std::move(coll), "CalorimeterHit:" + det);
}


TEST_CASE("EventID factory: single coincident bunch crossing produces one boundary") {
    JApplication app;
    app.SetParameterValue("jana:loglevel", "trace");
    app.Add(new JFactoryGeneratorT<EventIdentification_Coincidence_factory>());

    auto event = std::make_shared<JEvent>(&app, JEventLevel::Timeframe);

    // Both detectors have a hit in BC 0  ([0, 1000) ns with default window=1000).
    // Both energies exceed the default threshold of 0.1 GeV.
    insert_hit(*event, "detA", 0, 0.5, 100);
    insert_hit(*event, "detB", 0, 0.5, 200);

    auto boundaries = event->GetCollection<EventBoundary>("EventBoundary");

    REQUIRE(boundaries->size() == 1);
    const auto windows = boundaries->at(0).getWindows();
    REQUIRE(windows.size() == 2);  // one window per coincidence detector
    REQUIRE(windows[0].begin_ns == 0);
    REQUIRE(windows[0].end_ns   == 1000);
}


TEST_CASE("EventID factory: only the coincident bunch crossing survives") {
    // BC 0: both detectors fire above threshold → 1 boundary.
    // BC 1: only detA fires above threshold     → rejected.
    JApplication app;
    app.Add(new JFactoryGeneratorT<EventIdentification_Coincidence_factory>());

    auto event = std::make_shared<JEvent>(&app, JEventLevel::Timeframe);

    insert_hits(*event, "detA", {
        MutableCalorimeterHit(0, 0, 0, 0.0, 0.0, 0.0, 0.5, 100),   // BC 0
        MutableCalorimeterHit(1, 0, 0, 0.0, 0.0, 0.0, 0.5, 1100),  // BC 1 — detA alone
    });
    insert_hit(*event, "detB", 0, 0.5, 200);  // BC 0 only

    auto boundaries = event->GetCollection<EventBoundary>("EventBoundary");

    REQUIRE(boundaries->size() == 1);
    const auto windows = boundaries->at(0).getWindows();
    REQUIRE(windows.size() == 2);
    REQUIRE(windows[0].begin_ns == 0);
}


TEST_CASE("EventID factory: hits below threshold do not create a boundary") {
    JApplication app;
    app.Add(new JFactoryGeneratorT<EventIdentification_Coincidence_factory>());

    auto event = std::make_shared<JEvent>(&app, JEventLevel::Timeframe);

    // 0.05 GeV < default threshold of 0.1 GeV.
    insert_hit(*event, "detA", 0, 0.05, 100);
    insert_hit(*event, "detB", 0, 0.05, 100);

    auto boundaries = event->GetCollection<EventBoundary>("EventBoundary");

    REQUIRE(boundaries->size() == 0);
}
