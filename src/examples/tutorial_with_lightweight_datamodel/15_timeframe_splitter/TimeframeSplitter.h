// Copyright 2024, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

#include <JANA/JEventUnfolder.h>
#include <JANA/Components/JLightweightOutput.h>
#include <CalorimeterHit.h>
#include <EventBoundary.h>
#include <EventHeader.h>


struct TimeframeSplitter : public JEventUnfolder {

    Input<EventBoundary> m_boundaries_in {this};

    VariadicInput<CalorimeterHit> m_hits_in {this};

    VariadicOutput<CalorimeterHit> m_hits_out {this};
    Output<EventHeader> m_header_out {this};

    TimeframeSplitter() {
        SetTypeName(NAME_OF_THIS);
        SetParentLevel(JEventLevel::Timeframe);
        SetChildLevel(JEventLevel::PhysicsEvent);

        m_boundaries_in.SetLevel(JEventLevel::Timeframe);
        m_hits_in.SetRequestedDatabundleNames({"detA", "detB"});
        m_hits_in.SetLevel(JEventLevel::Timeframe);
        m_hits_out.SetShortNames({"detA", "detB"});
        m_hits_out.SetNotOwnerFlag(true);
        m_header_out.SetShortName("header");
    }

    Result Unfold(const JEvent& parent, JEvent& child, int child_idx) override {

        const auto& boundaries = m_boundaries_in();
        const EventBoundary* boundary = boundaries[child_idx];
        const auto& det_names = m_hits_in.GetRealizedDatabundleNames();

        for (size_t i = 0; i < det_names.size(); ++i) {
            const auto& [begin_ns, end_ns] = boundary->intervals.at(det_names[i]);
            for (const CalorimeterHit* hit : m_hits_in()[i]) {
                if (hit->time >= begin_ns && hit->time < end_ns) {
                    m_hits_out()[i].push_back(const_cast<CalorimeterHit*>(hit));
                }
            }
        }

        if (child_idx + 1 < (int) boundaries.size()) {
            return Result::NextChildKeepParent;
        }
        return Result::NextChildNextParent;
    }
};
