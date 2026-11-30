// Copyright 2024, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#pragma once

#include <JANA/JEventUnfolder.h>
#include <JANA/Components/JLightweightOutput.h>
#include <CalorimeterHit.h>
#include <EventHeader.h>


struct TimeframeSplitter : public JEventUnfolder {

    VariadicInput<CalorimeterHit> m_hits_in {this};

    VariadicOutput<CalorimeterHit> m_hits_out {this};
    Output<EventHeader> m_header_out {this};

    TimeframeSplitter() {
        SetTypeName(NAME_OF_THIS);
        SetParentLevel(JEventLevel::Timeframe);
        SetChildLevel(JEventLevel::PhysicsEvent);

        m_hits_in.SetRequestedDatabundleNames({"detA", "detB"});
        m_hits_in.SetLevel(JEventLevel::Timeframe);
        m_hits_out.SetShortNames({"detA", "detB"});
        m_header_out.SetShortName("header");
    }

    Result Unfold(const JEvent& parent, JEvent& child, int child_idx) override {

        // TODO: Implement timeframe splitting logic
        //
        // m_hits_in() gives a vector<vector<const CalorimeterHit*>>, one inner
        // vector per detector (in the same order as the configured collection names).
        // m_hits_out() gives a vector<vector<CalorimeterHit*>> to populate for
        // the child physics event, again one inner vector per detector.
        // Return Result::NextChildKeepParent to emit another child from the same
        // parent, or Result::NextChildNextParent when the parent is exhausted.

        return Result::NextChildNextParent;
    }
};
