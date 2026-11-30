// Copyright 2025, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once
#include <JANA/JObject.h>
#include <cstdint>
#include <map>
#include <string>
#include <utility>


struct EventBoundary : public JObject {

    JOBJECT_PUBLIC(EventBoundary)

    // Maps each detector name to the half-open time interval [begin_ns, end_ns)
    // that defines the boundaries of one PhysicsEvent within a Timeframe.
    std::map<std::string, std::pair<uint64_t, uint64_t>> intervals;

    void Summarize(JObjectSummary& summary) const override {
        for (const auto& [det, interval] : intervals) {
            summary.add(interval.first,  (det + ":begin_ns").c_str(), "%lu", "Begin timestamp [ns]");
            summary.add(interval.second, (det + ":end_ns").c_str(),   "%lu", "End timestamp [ns]");
        }
    }
};
