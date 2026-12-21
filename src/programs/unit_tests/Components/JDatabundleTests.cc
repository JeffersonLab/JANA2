
#include <catch.hpp>
#include <JANA/Components/JDatabundle.h>
#include <JANA/JApplicationFwd.h>
#include <JANA/JFactoryT.h>
#include <JANA/JFactoryGenerator.h>
#include <JANA/JEvent.h>
#include <JANA/JEventSource.h>
#include <typeindex>

#if JANA2_HAVE_PODIO
#include <PodioDatamodel/ExampleHitCollection.h>
#include <JANA/Components/JPodioOutput.h>
#endif

namespace jana::databundletests::jfactoryt {

struct Hit { double E; };

class MyFacT : public JFactoryT<Hit> {
    void Process(const std::shared_ptr<const JEvent>& event) {
        mData.push_back(new Hit{21.2 + event->GetEventNumber()});
    }
};

TEST_CASE("JDatabundle_JFactoryT") {

    JApplication app;
    app.Add(new JFactoryGeneratorT<MyFacT>);
    auto event = std::make_shared<JEvent>(&app);
    event->SetEventNumber(1);

    SECTION("OldMechanism") {
        auto data = event->Get<Hit>();
        REQUIRE(data.size() == 1);
        REQUIRE(data.at(0)->E == 22.2);
    }
    SECTION("NewMechanism") {

        auto databundle = event->GetFactorySet()->GetDatabundle("jana::databundletests::jfactoryt::Hit");

        REQUIRE(databundle != nullptr); // Databundle should ALWAYS exist whether factory runs or not
        REQUIRE(databundle->GetStatus() == JDatabundle::Status::Empty);
        REQUIRE(databundle->GetFactory() != nullptr);

        databundle->GetFactory()->Create(*event);

        REQUIRE(databundle->GetStatus() == JDatabundle::Status::Created);
        REQUIRE(databundle->GetSize() == 1);

        auto typed_databundle = dynamic_cast<JLightweightDatabundleT<Hit>*>(databundle);

        REQUIRE(typed_databundle != nullptr);
        REQUIRE(typed_databundle->GetData().size() == 1);
        REQUIRE(typed_databundle->GetData().at(0)->E == 22.2);
    }
}

#if JANA2_HAVE_PODIO

class MyFac : public JFactory {

    components::PodioOutput<ExampleHit> m_hits_out {this};

    void Process(const JEvent& event) {
        auto hit = MutableExampleHit();
        hit.time(event.GetEventNumber() + 11);
        m_hits_out->push_back(std::move(hit));
    }
};

void CheckPodioCollection(JEvent& event, std::string unique_name, size_t expected_value, JDatabundle::Status status = JDatabundle::Status::Created) {

    // Trigger creation via event->GetCollection
    auto coll = event.GetCollection<ExampleHit>(unique_name);
    REQUIRE(coll->size() == 1);
    REQUIRE(coll->at(0).time() == expected_value);

    // Check databundle contents directly as well
    auto databundle = event.GetFactorySet()->GetDatabundle(unique_name);
    REQUIRE(databundle->GetStatus() == status);
    REQUIRE(databundle->GetSize() == 1);

    auto typed_databundle = dynamic_cast<JPodioDatabundle*>(databundle);

    REQUIRE(typed_databundle != nullptr);
    REQUIRE(typed_databundle->GetCollection()->size() == 1);
    auto typed_collection = dynamic_cast<const ExampleHitCollection*>(typed_databundle->GetCollection());
    REQUIRE(typed_collection->at(0).time() == expected_value);
}


TEST_CASE("JDatabundle_JFactory") {
    JApplication app;
    app.Add(new JFactoryGeneratorT<MyFac>);
    auto event = std::make_shared<JEvent>(&app);

    auto databundle = event->GetFactorySet()->GetDatabundle("ExampleHit");
    REQUIRE(databundle != nullptr); // Databundle should ALWAYS exist whether factory runs or not
    REQUIRE(databundle->GetStatus() == JDatabundle::Status::Empty);
    REQUIRE(databundle->GetFactory() != nullptr);

    event->SetEventNumber(1);
    CheckPodioCollection(*event, "ExampleHit", 12);

    event->Clear();
    event->SetEventNumber(7);
    CheckPodioCollection(*event, "ExampleHit", 18);

    event->Clear();
    event->SetEventNumber(11);
    CheckPodioCollection(*event, "ExampleHit", 22);
}


void InsertOneHit(JEvent& event, std::string unique_name, size_t value) {
    ExampleHitCollection collection;
    auto hit = collection.create();
    hit.time(value);
    event.InsertCollection<ExampleHit>(std::move(collection), unique_name);
}

TEST_CASE("JDatabundle_InsertCollection") {

    JApplication app;
    auto event = std::make_shared<JEvent>(&app);

    auto databundle = event->GetFactorySet()->GetDatabundle("myhits");
    REQUIRE(databundle == nullptr); 
    // This databundle won't exist because there's no factory and nothing has been Inserted

    event->Clear();
    InsertOneHit(*event, "myhits", 8);
    CheckPodioCollection(*event, "myhits", 8, JDatabundle::Status::Inserted);

    event->Clear();
    InsertOneHit(*event, "myhits", 22);
    CheckPodioCollection(*event, "myhits", 22, JDatabundle::Status::Inserted);
}


#endif

} // namespace jana::databundletests::jfactoryt

struct InterestingHit {};
struct SimpleHit {};

TEST_CASE("JDatabundle_SetUniqueName"){

    JLightweightDatabundleT<InterestingHit> sut;

    // Default setup
    REQUIRE(sut.GetTypeName() == "InterestingHit");
    REQUIRE(sut.GetUniqueName() == "InterestingHit");
    REQUIRE(sut.HasShortName() == true);
    REQUIRE(sut.GetShortName() == "");

    // Set a unique name with NO short name
    sut.SetUniqueName("Scintillation");

    REQUIRE(sut.GetTypeName() == "InterestingHit");
    REQUIRE(sut.GetUniqueName() == "Scintillation");
    REQUIRE(sut.HasShortName() == false);
    REQUIRE(sut.GetShortName() == "");

    // Set a unique name with an implied nonempty short name
    sut.SetUniqueName("InterestingHit:Fascination");

    REQUIRE(sut.GetTypeName() == "InterestingHit");
    REQUIRE(sut.GetUniqueName() == "InterestingHit:Fascination");
    REQUIRE(sut.HasShortName() == true);
    REQUIRE(sut.GetShortName() == "Fascination");

    // Set a unique name with NO short name
    sut.SetUniqueName("InterestingHit");

    REQUIRE(sut.GetTypeName() == "InterestingHit");
    REQUIRE(sut.GetUniqueName() == "InterestingHit");
    REQUIRE(sut.HasShortName() == true);
    REQUIRE(sut.GetShortName() == "");
}


// =============================================================================
// Short-name registration invariants for lightweight (non-PODIO) databundles
//
// Same three naming cases as the PODIO suite, exercised over three paths:
//   JEvent::Insert(), EulerianStore (JEventSource Output<T>),
//   and LagrangianStore (JFactory Output<T>).
// =============================================================================

namespace jana::databundletests::shortname_registration_lightweight {

static JDatabundle* lookup_databundle(JEvent& event, const std::string& name) {
    return event.GetFactorySet()->GetDatabundle(std::type_index(typeid(SimpleHit)), name);
}

// ── JEvent::Insert ────────────────────────────────────────────────────────────
//
// Insert uses SetTag internally, which always calls SetShortName and therefore
// always produces HasShortName=true.  The three scenarios are:
//   tag="detA"   → unique_name="SimpleHit:detA", short_name="detA"
//   tag=""       → unique_name="SimpleHit",       short_name=""
//   tag="myhits" → unique_name="SimpleHit:myhits",short_name="myhits"
// In all cases the "" key must not be polluted unless the tag is empty.

TEST_CASE("JDatabundle_ShortNameRegistration_LightweightInsert") {

    SECTION("TypeName:shortname => reachable by short name, does not pollute empty key") {
        JApplication app;
        auto event = std::make_shared<JEvent>(&app);
        event->Insert(new SimpleHit{}, "detA");
        REQUIRE(lookup_databundle(*event, "detA")           != nullptr);
        REQUIRE(lookup_databundle(*event, "SimpleHit:detA") != nullptr);
        REQUIRE(lookup_databundle(*event, "detA") == lookup_databundle(*event, "SimpleHit:detA"));
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }

    SECTION("TypeName only => reachable by empty short-name key") {
        JApplication app;
        auto event = std::make_shared<JEvent>(&app);
        event->Insert(new SimpleHit{}, "");
        REQUIRE(lookup_databundle(*event, "SimpleHit") != nullptr);
        REQUIRE(lookup_databundle(*event, "")           != nullptr);
        REQUIRE(lookup_databundle(*event, "SimpleHit") == lookup_databundle(*event, ""));
    }

    SECTION("Non-TypeName tag => reachable by tag, does not pollute empty key") {
        JApplication app;
        auto event = std::make_shared<JEvent>(&app);
        event->Insert(new SimpleHit{}, "myhits");
        REQUIRE(lookup_databundle(*event, "myhits")           != nullptr);
        REQUIRE(lookup_databundle(*event, "SimpleHit:myhits") != nullptr);
        REQUIRE(lookup_databundle(*event, "myhits") == lookup_databundle(*event, "SimpleHit:myhits"));
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }
}

// ── EulerianStore (JEventSource Output<T>) ───────────────────────────────────

struct TaggedSimpleHitSource : public JEventSource {
    Output<SimpleHit> m_hits_out {this};
    TaggedSimpleHitSource() {
        SetTypeName("TaggedSimpleHitSource");
        SetCallbackStyle(CallbackStyle::ExpertMode);
        m_hits_out.GetDatabundle().SetShortName("detA");
    }
    Result Emit(JEvent&) override { return Result::FailureFinished; }
};

struct UntaggedSimpleHitSource : public JEventSource {
    Output<SimpleHit> m_hits_out {this};
    UntaggedSimpleHitSource() {
        SetTypeName("UntaggedSimpleHitSource");
        SetCallbackStyle(CallbackStyle::ExpertMode);
        // default: unique_name == type_name == "SimpleHit", short_name == ""
    }
    Result Emit(JEvent&) override { return Result::FailureFinished; }
};

struct ArbitraryNameSimpleHitSource : public JEventSource {
    Output<SimpleHit> m_hits_out {this};
    ArbitraryNameSimpleHitSource() {
        SetTypeName("ArbitraryNameSimpleHitSource");
        SetCallbackStyle(CallbackStyle::ExpertMode);
        m_hits_out.GetDatabundle().SetUniqueName("myhits");
    }
    Result Emit(JEvent&) override { return Result::FailureFinished; }
};

TEST_CASE("JDatabundle_ShortNameRegistration_LightweightEulerianStore") {

    SECTION("TypeName:shortname => reachable by short name, does not pollute empty key") {
        TaggedSimpleHitSource source;
        source.m_hits_out().push_back(new SimpleHit{});
        auto event = std::make_shared<JEvent>();
        source.GetOutputs()[0]->EulerianStore(*event->GetFactorySet());
        REQUIRE(lookup_databundle(*event, "detA")           != nullptr);
        REQUIRE(lookup_databundle(*event, "SimpleHit:detA") != nullptr);
        REQUIRE(lookup_databundle(*event, "detA") == lookup_databundle(*event, "SimpleHit:detA"));
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }

    SECTION("TypeName only => reachable by empty short-name key") {
        UntaggedSimpleHitSource source;
        source.m_hits_out().push_back(new SimpleHit{});
        auto event = std::make_shared<JEvent>();
        source.GetOutputs()[0]->EulerianStore(*event->GetFactorySet());
        REQUIRE(lookup_databundle(*event, "SimpleHit") != nullptr);
        REQUIRE(lookup_databundle(*event, "")           != nullptr);
        REQUIRE(lookup_databundle(*event, "SimpleHit") == lookup_databundle(*event, ""));
    }

    SECTION("Arbitrary name => reachable by unique name only, does not pollute empty key") {
        ArbitraryNameSimpleHitSource source;
        source.m_hits_out().push_back(new SimpleHit{});
        auto event = std::make_shared<JEvent>();
        source.GetOutputs()[0]->EulerianStore(*event->GetFactorySet());
        REQUIRE(lookup_databundle(*event, "myhits") != nullptr);
        REQUIRE(lookup_databundle(*event, "")       == nullptr);
    }
}

// ── LagrangianStore (JFactory Output<T>) ─────────────────────────────────────

class TaggedSimpleHitFactory : public JFactory {
    Output<SimpleHit> m_hits_out {this};
public:
    TaggedSimpleHitFactory() {
        SetTypeName(NAME_OF_THIS);
        m_hits_out.GetDatabundle().SetShortName("detA");
    }
    void Process(const JEvent&) override { m_hits_out().push_back(new SimpleHit{}); }
};

class UntaggedSimpleHitFactory : public JFactory {
    Output<SimpleHit> m_hits_out {this};
public:
    UntaggedSimpleHitFactory() {
        SetTypeName(NAME_OF_THIS);
        // default: unique_name == type_name == "SimpleHit", short_name == ""
    }
    void Process(const JEvent&) override { m_hits_out().push_back(new SimpleHit{}); }
};

class ArbitraryNameSimpleHitFactory : public JFactory {
    Output<SimpleHit> m_hits_out {this};
public:
    ArbitraryNameSimpleHitFactory() {
        SetTypeName(NAME_OF_THIS);
        m_hits_out.GetDatabundle().SetUniqueName("myhits");
    }
    void Process(const JEvent&) override { m_hits_out().push_back(new SimpleHit{}); }
};

TEST_CASE("JDatabundle_ShortNameRegistration_LightweightLagrangianStore") {

    SECTION("TypeName:shortname => reachable by short name, does not pollute empty key") {
        JApplication app;
        app.Add(new JFactoryGeneratorT<TaggedSimpleHitFactory>);
        auto event = std::make_shared<JEvent>(&app);

        // Databundle is pre-registered as Empty before Process() runs
        REQUIRE(lookup_databundle(*event, "detA")           != nullptr);
        REQUIRE(lookup_databundle(*event, "SimpleHit:detA") != nullptr);
        REQUIRE(lookup_databundle(*event, "detA") == lookup_databundle(*event, "SimpleHit:detA"));
        REQUIRE(lookup_databundle(*event, "detA")->GetStatus() == JDatabundle::Status::Empty);
        REQUIRE(lookup_databundle(*event, "") == nullptr);

        // Trigger the factory via short name → LagrangianStore runs after Process()
        event->Get<SimpleHit>("detA");

        // Same databundle, now Created
        REQUIRE(lookup_databundle(*event, "detA")           != nullptr);
        REQUIRE(lookup_databundle(*event, "SimpleHit:detA") != nullptr);
        REQUIRE(lookup_databundle(*event, "detA") == lookup_databundle(*event, "SimpleHit:detA"));
        REQUIRE(lookup_databundle(*event, "detA")->GetStatus() == JDatabundle::Status::Created);
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }

    SECTION("TypeName only => reachable by empty short-name key") {
        JApplication app;
        app.Add(new JFactoryGeneratorT<UntaggedSimpleHitFactory>);
        auto event = std::make_shared<JEvent>(&app);

        // Databundle is pre-registered as Empty before Process() runs
        REQUIRE(lookup_databundle(*event, "SimpleHit") != nullptr);
        REQUIRE(lookup_databundle(*event, "")           != nullptr);
        REQUIRE(lookup_databundle(*event, "SimpleHit") == lookup_databundle(*event, ""));
        REQUIRE(lookup_databundle(*event, "")->GetStatus() == JDatabundle::Status::Empty);

        // Trigger the factory via empty tag → LagrangianStore runs after Process()
        event->Get<SimpleHit>("");

        // Same databundle, now Created
        REQUIRE(lookup_databundle(*event, "SimpleHit") != nullptr);
        REQUIRE(lookup_databundle(*event, "")           != nullptr);
        REQUIRE(lookup_databundle(*event, "SimpleHit") == lookup_databundle(*event, ""));
        REQUIRE(lookup_databundle(*event, "")->GetStatus() == JDatabundle::Status::Created);
    }

    SECTION("Arbitrary name => reachable by unique name only, does not pollute empty key") {
        JApplication app;
        app.Add(new JFactoryGeneratorT<ArbitraryNameSimpleHitFactory>);
        auto event = std::make_shared<JEvent>(&app);

        // Databundle is pre-registered as Empty before Process() runs
        REQUIRE(lookup_databundle(*event, "myhits") != nullptr);
        REQUIRE(lookup_databundle(*event, "myhits")->GetStatus() == JDatabundle::Status::Empty);
        REQUIRE(lookup_databundle(*event, "") == nullptr);

        // Trigger the factory via unique name → LagrangianStore runs after Process()
        event->Get<SimpleHit>("myhits");

        // Same databundle, now Created
        REQUIRE(lookup_databundle(*event, "myhits") != nullptr);
        REQUIRE(lookup_databundle(*event, "myhits")->GetStatus() == JDatabundle::Status::Created);
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }
}

} // namespace jana::databundletests::shortname_registration_lightweight


#if JANA2_HAVE_PODIO

// =============================================================================
// Short-name registration invariants
//
// Three cases for each insertion path:
//
//   "ExampleHit:detA"  — TypeName:shortname form
//                        HasShortName=true, short_name="detA"
//                        → registered under {type_idx, "ExampleHit:detA"}
//                          AND {type_idx, "detA"}
//
//   "ExampleHit"       — unique_name exactly equals type_name
//                        HasShortName=true, short_name=""
//                        → registered under {type_idx, "ExampleHit"}
//                          AND {type_idx, ""}  (the legitimate empty-tag lookup)
//
//   "myhits"           — arbitrary name, no type prefix
//                        HasShortName=false, short_name=""
//                        → registered under {type_idx, "myhits"} ONLY
//                          must NOT pollute {type_idx, ""}
// =============================================================================

namespace jana::databundletests::shortname_registration {

// ── helpers ──────────────────────────────────────────────────────────────────

static ExampleHitCollection make_hit_coll(size_t time_val) {
    ExampleHitCollection coll;
    coll.create().time(time_val);
    return coll;
}

static JDatabundle* lookup_databundle(JEvent& event, const std::string& name) {
    return event.GetFactorySet()->GetDatabundle(std::type_index(typeid(ExampleHit)), name);
}

// ── InsertCollection (not-already-in-frame) ───────────────────────────────────

TEST_CASE("JDatabundle_ShortNameRegistration_InsertCollection") {

    SECTION("TypeName:shortname => reachable by short name, does not pollute empty key") {
        JApplication app;
        auto event = std::make_shared<JEvent>(&app);
        event->InsertCollection<ExampleHit>(make_hit_coll(1), "ExampleHit:detA");
        REQUIRE(lookup_databundle(*event, "detA")            != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit:detA") != nullptr);
        REQUIRE(lookup_databundle(*event, "detA") == lookup_databundle(*event, "ExampleHit:detA"));
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }

    SECTION("TypeName only => reachable by empty short-name key") {
        JApplication app;
        auto event = std::make_shared<JEvent>(&app);
        event->InsertCollection<ExampleHit>(make_hit_coll(2), "ExampleHit");
        REQUIRE(lookup_databundle(*event, "ExampleHit") != nullptr);
        REQUIRE(lookup_databundle(*event, "")           != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit") == lookup_databundle(*event, ""));
    }

    SECTION("Arbitrary name => reachable by unique name only, does not pollute empty key") {
        JApplication app;
        auto event = std::make_shared<JEvent>(&app);
        event->InsertCollection<ExampleHit>(make_hit_coll(3), "myhits");
        REQUIRE(lookup_databundle(*event, "myhits") != nullptr);
        REQUIRE(lookup_databundle(*event, "")       == nullptr);  // must not be polluted
    }
}

// ── InsertCollectionAlreadyInFrame ────────────────────────────────────────────

TEST_CASE("JDatabundle_ShortNameRegistration_InsertCollectionAlreadyInFrame") {

    SECTION("TypeName => reachable by empty short name") {
        JApplication app;
        auto event = std::make_shared<JEvent>(&app);
        auto* frame = new podio::Frame;
        frame->put(make_hit_coll(10), "ExampleHit");
        event->Insert(frame, "");
        event->InsertCollectionAlreadyInFrame<ExampleHit>(frame->get("ExampleHit"), "ExampleHit");
        REQUIRE(lookup_databundle(*event, "")           != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit") != nullptr);
        REQUIRE(lookup_databundle(*event, "") == lookup_databundle(*event, "ExampleHit"));
    }

    SECTION("TypeName:shortname => reachable by short name, does not pollute empty key") {
        JApplication app;
        auto event = std::make_shared<JEvent>(&app);
        auto* frame = new podio::Frame;
        frame->put(make_hit_coll(10), "ExampleHit:detA");
        event->Insert(frame, "");
        event->InsertCollectionAlreadyInFrame<ExampleHit>(frame->get("ExampleHit:detA"), "ExampleHit:detA");
        REQUIRE(lookup_databundle(*event, "detA")            != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit:detA") != nullptr);
        REQUIRE(lookup_databundle(*event, "detA") == lookup_databundle(*event, "ExampleHit:detA"));
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }

    SECTION("Arbitrary name => reachable by unique name only, does not pollute empty key") {
        JApplication app;
        auto event = std::make_shared<JEvent>(&app);
        auto* frame = new podio::Frame;
        frame->put(make_hit_coll(11), "myhits");
        event->Insert(frame, "");
        event->InsertCollectionAlreadyInFrame<ExampleHit>(frame->get("myhits"), "myhits");
        REQUIRE(lookup_databundle(*event, "myhits") != nullptr);
        REQUIRE(lookup_databundle(*event, "")       == nullptr);
    }
}

// ── EulerianStore (JEventSource output) ──────────────────────────────────────
//
// We construct a source whose PodioOutput is configured for each naming case,
// fill its transient collection, then call EulerianStore through the public
// OutputBase* pointer — exactly what JEventSource::GetEvent() does.

struct TaggedHitSource : public JEventSource {
    PodioOutput<ExampleHit> m_hits_out {this};
    TaggedHitSource() {
        SetTypeName("TaggedHitSource");
        SetCallbackStyle(CallbackStyle::ExpertMode);
        m_hits_out.SetShortName("detA");
    }
    Result Emit(JEvent&) override { return Result::FailureFinished; }
};

struct UntaggedHitSource : public JEventSource {
    PodioOutput<ExampleHit> m_hits_out {this};
    UntaggedHitSource() {
        SetTypeName("UntaggedHitSource");
        SetCallbackStyle(CallbackStyle::ExpertMode);
        // default: unique_name == type_name == "ExampleHit", short_name == ""
    }
    Result Emit(JEvent&) override { return Result::FailureFinished; }
};

struct ArbitraryNameHitSource : public JEventSource {
    PodioOutput<ExampleHit> m_hits_out {this};
    ArbitraryNameHitSource() {
        SetTypeName("ArbitraryNameHitSource");
        SetCallbackStyle(CallbackStyle::ExpertMode);
        m_hits_out.SetUniqueName("myhits");
    }
    Result Emit(JEvent&) override { return Result::FailureFinished; }
};

TEST_CASE("JDatabundle_ShortNameRegistration_EulerianStore") {

    SECTION("TypeName:shortname => reachable by short name, does not pollute empty key") {
        TaggedHitSource source;
        source.m_hits_out()->create().time(42);
        auto event = std::make_shared<JEvent>();
        source.GetOutputs()[0]->EulerianStore(*event->GetFactorySet());
        REQUIRE(lookup_databundle(*event, "detA")            != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit:detA") != nullptr);
        REQUIRE(lookup_databundle(*event, "detA") == lookup_databundle(*event, "ExampleHit:detA"));
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }

    SECTION("TypeName only => reachable by empty short-name key") {
        UntaggedHitSource source;
        source.m_hits_out()->create().time(43);
        auto event = std::make_shared<JEvent>();
        source.GetOutputs()[0]->EulerianStore(*event->GetFactorySet());
        REQUIRE(lookup_databundle(*event, "ExampleHit") != nullptr);
        REQUIRE(lookup_databundle(*event, "")           != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit") == lookup_databundle(*event, ""));
    }

    SECTION("Arbitrary name => reachable by unique name only, does not pollute empty key") {
        ArbitraryNameHitSource source;
        source.m_hits_out()->create().time(44);
        auto event = std::make_shared<JEvent>();
        source.GetOutputs()[0]->EulerianStore(*event->GetFactorySet());
        REQUIRE(lookup_databundle(*event, "myhits") != nullptr);
        REQUIRE(lookup_databundle(*event, "")       == nullptr);
    }
}

// ── LagrangianStore (JFactory output) ────────────────────────────────────────
//
// The factory's databundle is pre-registered (by JFactorySet::Add) before
// Process() ever runs.  LagrangianStore updates the existing databundle's
// collection pointer and status; it does not re-register.

class TaggedHitFactory : public JFactory {
    PodioOutput<ExampleHit> m_hits_out {this};
public:
    TaggedHitFactory() {
        SetTypeName(NAME_OF_THIS);
        m_hits_out.SetShortName("detA");
    }
    void Process(const JEvent&) override { m_hits_out()->create().time(77); }
};

class UntaggedHitFactory : public JFactory {
    PodioOutput<ExampleHit> m_hits_out {this};
public:
    UntaggedHitFactory() {
        SetTypeName(NAME_OF_THIS);
        // default: unique_name == type_name == "ExampleHit", short_name == ""
    }
    void Process(const JEvent&) override { m_hits_out()->create().time(78); }
};

class ArbitraryNameHitFactory : public JFactory {
    PodioOutput<ExampleHit> m_hits_out {this};
public:
    ArbitraryNameHitFactory() {
        SetTypeName(NAME_OF_THIS);
        m_hits_out.SetUniqueName("myhits");
    }
    void Process(const JEvent&) override { m_hits_out()->create().time(79); }
};

TEST_CASE("JDatabundle_ShortNameRegistration_LagrangianStore") {

    SECTION("TypeName:shortname => reachable by short name, does not pollute empty key") {
        JApplication app;
        app.Add(new JFactoryGeneratorT<TaggedHitFactory>);
        auto event = std::make_shared<JEvent>(&app);

        // Databundle is pre-registered as Empty before Process() runs
        REQUIRE(lookup_databundle(*event, "detA")            != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit:detA") != nullptr);
        REQUIRE(lookup_databundle(*event, "detA") == lookup_databundle(*event, "ExampleHit:detA"));
        REQUIRE(lookup_databundle(*event, "detA")->GetStatus() == JDatabundle::Status::Empty);
        REQUIRE(lookup_databundle(*event, "") == nullptr);

        // Trigger the factory → LagrangianStore runs after Process()
        event->GetCollection<ExampleHit>("ExampleHit:detA");

        // Same databundle, now Created
        REQUIRE(lookup_databundle(*event, "detA")            != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit:detA") != nullptr);
        REQUIRE(lookup_databundle(*event, "detA") == lookup_databundle(*event, "ExampleHit:detA"));
        REQUIRE(lookup_databundle(*event, "detA")->GetStatus() == JDatabundle::Status::Created);
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }

    SECTION("TypeName only => reachable by empty short-name key") {
        JApplication app;
        app.Add(new JFactoryGeneratorT<UntaggedHitFactory>);
        auto event = std::make_shared<JEvent>(&app);

        // Databundle is pre-registered as Empty before Process() runs
        REQUIRE(lookup_databundle(*event, "ExampleHit") != nullptr);
        REQUIRE(lookup_databundle(*event, "")           != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit") == lookup_databundle(*event, ""));
        REQUIRE(lookup_databundle(*event, "")->GetStatus() == JDatabundle::Status::Empty);

        // Trigger the factory → LagrangianStore runs after Process()
        event->GetCollection<ExampleHit>("ExampleHit");

        // Same databundle, now Created
        REQUIRE(lookup_databundle(*event, "ExampleHit") != nullptr);
        REQUIRE(lookup_databundle(*event, "")           != nullptr);
        REQUIRE(lookup_databundle(*event, "ExampleHit") == lookup_databundle(*event, ""));
        REQUIRE(lookup_databundle(*event, "")->GetStatus() == JDatabundle::Status::Created);
    }

    SECTION("Arbitrary name => reachable by unique name only, does not pollute empty key") {
        JApplication app;
        app.Add(new JFactoryGeneratorT<ArbitraryNameHitFactory>);
        auto event = std::make_shared<JEvent>(&app);

        // Databundle is pre-registered as Empty before Process() runs
        REQUIRE(lookup_databundle(*event, "myhits") != nullptr);
        REQUIRE(lookup_databundle(*event, "myhits")->GetStatus() == JDatabundle::Status::Empty);
        REQUIRE(lookup_databundle(*event, "") == nullptr);

        // Trigger the factory → LagrangianStore runs after Process()
        event->GetCollection<ExampleHit>("myhits");

        // Same databundle, now Created
        REQUIRE(lookup_databundle(*event, "myhits") != nullptr);
        REQUIRE(lookup_databundle(*event, "myhits")->GetStatus() == JDatabundle::Status::Created);
        REQUIRE(lookup_databundle(*event, "") == nullptr);
    }
}

} // namespace jana::databundletests::shortname_registration

#endif // JANA2_HAVE_PODIO
