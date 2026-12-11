// Copyright 2024, Jefferson Science Associates, LLC.
// Subject to the terms in the LICENSE file found in the top-level directory.

#include <JANA/JApplication.h>
#include <JANA/JFactoryGenerator.h>
#include "EventIdentification_Coincidence_factory.h"
#include "TimeframeSplitter.h"

extern "C" {
void InitPlugin(JApplication* app) {
    InitJANAPlugin(app);
    app->Add(new JFactoryGeneratorT<EventIdentification_Coincidence_factory>());
    app->Add(new TimeframeSplitter);
}
}
