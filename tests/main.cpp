#include "dsm/dsm.hpp"

#include <gtest/gtest.h>
#include <gmock/gmock.h>
using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::InvokeWithoutArgs;

#include <sstream>
#include <string>
#include <stdexcept>
#include <functional>
#include <memory>
#include <utility>

using namespace dsm;

struct Store
{
    std::string data;
};

struct unknown_error{};

struct e0 : Event<e0>{};
struct e1 : Event<e1> {};
struct e2 : Event<e2> {};
struct e3 : Event<e3> {};

struct PayloadEvent : Event<PayloadEvent>
{
    explicit PayloadEvent(std::string payload) : payload(std::move(payload)) {}

    PayloadEvent(const PayloadEvent& other)
        : Event<PayloadEvent>(other), payload(other.payload), copies(other.copies + 1), moves(other.moves)
    {}

    PayloadEvent(PayloadEvent&& other)
        : Event<PayloadEvent>(std::move(other)), payload(std::move(other.payload)),
          copies(other.copies), moves(other.moves + 1)
    {}

    std::string payload;
    int copies = 0;
    int moves = 0;
};

struct sm : StateMachine<sm, Store>
{
    MOCK_METHOD(void, onEntry, ());
    MOCK_METHOD(void, onExit, ());
    MOCK_METHOD(void, onError, (std::exception_ptr));
    MOCK_METHOD(TStates, getStates, ());
    MOCK_METHOD(TTransitions, getTransitions, ());
    MOCK_METHOD(void, onEvent1, (const e1&));
};

struct s0 : State<s0, sm>
{
    MOCK_METHOD(void, onEntry, ());
    MOCK_METHOD(void, onExit, ());
    MOCK_METHOD(void, onError, (std::exception_ptr));
    MOCK_METHOD(TStates, getStates, ());
    MOCK_METHOD(TTransitions, getTransitions, ());
    MOCK_METHOD(bool, guard, (const e0&));
    MOCK_METHOD(void, onEvent0, (const e0&));
};

struct s1 : State<s1, sm>
{
    MOCK_METHOD(void, onEntry, ());
    MOCK_METHOD(void, onExit, ());
    MOCK_METHOD(void, onError, (std::exception_ptr));
    MOCK_METHOD(TStates, getStates, ());
    MOCK_METHOD(TTransitions, getTransitions, ());
    MOCK_METHOD(void, onEvent1, (const e1&));
};

struct s2 : State<s2, sm>
{
    MOCK_METHOD(void, onEntry, ());
    MOCK_METHOD(void, onExit, ());
    MOCK_METHOD(void, onError, (std::exception_ptr));
    MOCK_METHOD(TTransitions, getTransitions, ());
};

struct s3 : State<s3, sm>
{
    MOCK_METHOD(void, onError, (std::exception_ptr));
    MOCK_METHOD(TTransitions, getTransitions, ());
};

struct s4 : State<s4, sm>
{
    MOCK_METHOD(void, onError, (std::exception_ptr));
    MOCK_METHOD(TTransitions, getTransitions, ());
};

struct s5 : State<s5, sm>
{
};

struct s6 : State<s6, sm>
{
    MOCK_METHOD(void, onEntry, ());
    MOCK_METHOD(void, onExit, ());
    MOCK_METHOD(void, onEvent0, (const e0&));
    MOCK_METHOD(void, onEvent1, (const e1&));
    MOCK_METHOD(void, onEvent2, (const e2&));
    MOCK_METHOD(void, onPayload, (const PayloadEvent&));
    MOCK_METHOD(bool, guard, (const e1&));
};

struct s7 : State<s7, sm>
{
};

struct s8 : State<s8, sm>
{
};

struct Done : FinalState<Done, sm> {};
struct OtherDone : FinalState<OtherDone, sm> {};

struct Visitor : IStateVisitor
{
    std::string searchedState;
    std::vector<std::string> states;
    bool found = false;

    Visitor() {}
    explicit Visitor(const std::string& state) : searchedState{ state } {}

    void visit(const StateBase* state) override
    {
        states.push_back(state->name());
        if (!searchedState.empty() && state->name() == searchedState) found = true;
    }
};

class DsmFixture : public ::testing::Test
{
    virtual void SetUp() override
    {
    }

    virtual void TearDown() override
    {
        _sm.stop();
        _sm.clear();
    }

protected:
    NiceMock<sm> _sm;
};

TEST_F(DsmFixture, test_check_states)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<s0, NiceMock<s1>, Entry>();
    _sm.addState<s1, NiceMock<s2>, Entry>();

    ASSERT_FALSE((_sm.checkStates<>()));
    ASSERT_FALSE((_sm.checkStates<sm>()));
    ASSERT_FALSE((_sm.checkStates<s0>()));
    ASSERT_FALSE((_sm.checkStates<s1>()));
    ASSERT_FALSE((_sm.checkStates<s2>()));
    ASSERT_FALSE((_sm.checkStates<s3>()));

    _sm.start();

    ASSERT_FALSE((_sm.checkStates<>()));
    ASSERT_FALSE((_sm.checkStates<s3>()));

    ASSERT_TRUE((_sm.checkStates<sm>()));
    ASSERT_TRUE((_sm.checkStates<s0>()));
    ASSERT_TRUE((_sm.checkStates<s1>()));
    ASSERT_TRUE((_sm.checkStates<s2>()));

    ASSERT_FALSE((_sm.checkStates<sm, sm>()));
    ASSERT_FALSE((_sm.checkStates<sm, s1>()));
    ASSERT_FALSE((_sm.checkStates<sm, s2>()));

    ASSERT_FALSE((_sm.checkStates<s0, sm>()));
    ASSERT_FALSE((_sm.checkStates<s0, s0>()));
    ASSERT_FALSE((_sm.checkStates<s0, s2>()));

    ASSERT_FALSE((_sm.checkStates<s1, sm>()));
    ASSERT_FALSE((_sm.checkStates<s1, s0>()));
    ASSERT_FALSE((_sm.checkStates<s1, s1>()));

    ASSERT_FALSE((_sm.checkStates<s2, sm>()));
    ASSERT_FALSE((_sm.checkStates<s2, s0>()));
    ASSERT_FALSE((_sm.checkStates<s2, s1>()));
    ASSERT_FALSE((_sm.checkStates<s2, s2>()));

    ASSERT_TRUE((_sm.checkStates<sm, s0>()));
    ASSERT_TRUE((_sm.checkStates<s0, s1>()));
    ASSERT_TRUE((_sm.checkStates<s1, s2>()));

    ASSERT_FALSE((_sm.checkStates<sm, s0, s2>()));
    ASSERT_FALSE((_sm.checkStates<sm, s1, s2>()));

    ASSERT_TRUE((_sm.checkStates<sm, s0, s1>()));

    ASSERT_TRUE((_sm.checkStates<sm, s0, s1, s2>()));
}

TEST_F(DsmFixture, test_add_existing_state)
{
    EXPECT_CALL(_sm, onError(_)).Times(2);
    _sm.addState<NiceMock<s0>>();

    _sm.addState<NiceMock<s0>>();

    ON_CALL(_sm, getStates).WillByDefault([&](){ return TStates{ _sm.createState<NiceMock<s0>>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_existing_state_in_ancestor)
{
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<s0, NiceMock<s1>>();

    _sm.addState<s1, NiceMock<s0>>();

    s1* _s1 = _sm.getState<s1>();
    EXPECT_CALL(*_s1, onError(_)).Times(1);
    ON_CALL(*_s1, getStates()).WillByDefault([&](){ return TStates{ _s1->createState<NiceMock<s0>>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_existing_state_in_descendant)
{
    EXPECT_CALL(_sm, onError(_)).Times(2);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<s0, NiceMock<s1>>();

    _sm.addState<NiceMock<s1>>();

    ON_CALL(_sm, getStates()).WillByDefault([&](){ return TStates{ _sm.createState<NiceMock<s1>>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_second_entry_state)
{
    EXPECT_CALL(_sm, onError(_)).Times(2);
    _sm.addState<NiceMock<s0>, Entry>();

    _sm.addState<s1, Entry>();
    ASSERT_EQ(nullptr, (_sm.getState<s1>()));

    ON_CALL(_sm, getStates()).WillByDefault([&](){ return TStates{ _sm.createState<s1, Entry>() }; });
    _sm.setup();
    ASSERT_EQ(nullptr, (_sm.getState<s1>()));
}

TEST_F(DsmFixture, test_add_existing_transition)
{
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<NiceMock<s1>>();

    _sm.addTransition<s0, e0, s1>();
    _sm.addTransition<s0, e0, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onError(_)).Times(1);
    ON_CALL(*_s0, getTransitions()).WillByDefault([&](){ return TTransitions{ _s0->createTransition<e0, s1>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_existing_transition_in_sibling)
{
    EXPECT_CALL(_sm, onError(_)).Times(0);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<NiceMock<s1>>();
    _sm.addState<NiceMock<s2>>();
    _sm.addState<NiceMock<s3>>();

    _sm.addTransition<s0, e3, s3>();
    _sm.addTransition<s1, e3, s3>();

    s2* _s2 = _sm.getState<s2>();
    EXPECT_CALL(*_s2, onError(_)).Times(0);
    ON_CALL(*_s2, getTransitions()).WillByDefault([&](){ return TTransitions{ _s2->createTransition<e2, s3>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_existing_transition_in_ancestor)
{
    EXPECT_CALL(_sm, onError(_)).Times(0);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<NiceMock<s1>>();
    _sm.addState<s0, NiceMock<s2>>();
    _sm.addState<s0, NiceMock<s3>>();

    _sm.addTransition<s0, e0, s1>();
    _sm.addTransition<s2, e0, s3>();

    s3* _s3 = _sm.getState<s3>();
    EXPECT_CALL(*_s3, onError(_)).Times(0);
    ON_CALL(*_s3, getTransitions()).WillByDefault([&](){ return TTransitions{ _s3->createTransition<e0, s2>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_existing_transition_in_descendant)
{
    EXPECT_CALL(_sm, onError(_)).Times(0);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<NiceMock<s1>>();
    _sm.addState<s0, NiceMock<s2>>();
    _sm.addState<s0, NiceMock<s3>>();

    _sm.addTransition<s2, e0, s3>();
    _sm.addTransition<s0, e0, s1>();

    s1* _s1 = _sm.getState<s1>();
    EXPECT_CALL(*_s1, onError(_)).Times(0);
    ON_CALL(*_s1, getTransitions()).WillByDefault([&](){ return TTransitions{ _s1->createTransition<e0, s0>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_existing_transition_in_orthogonal_region)
{
    EXPECT_CALL(_sm, onError(_)).Times(0);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<NiceMock<s1>>();
    _sm.addState<NiceMock<s2>, 1>();
    _sm.addState<NiceMock<s3>, 1>();
    _sm.addState<NiceMock<s4>, 2>();
    _sm.addState<NiceMock<s5>, 2>();

    _sm.addTransition<s0, e0, s1>();
    _sm.addTransition<s2, e0, s3>();

    s4* _s4 = _sm.getState<s4>();
    EXPECT_CALL(*_s4, onError(_)).Times(0);
    ON_CALL(*_s4, getTransitions()).WillByDefault([&](){ return TTransitions{ _s4->createTransition<e0, s5>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_transition_crossing_region)
{
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addState<NiceMock<s0>, 0>();
    _sm.addState<NiceMock<s1>, 1>();

    _sm.addTransition<s0, e0, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onError(_)).Times(1);
    ON_CALL(*_s0, getTransitions()).WillByDefault([&](){ return TTransitions{ _s0->createTransition<e0, s1>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_transition_to_parent)
{
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<s0, NiceMock<s1>>();

    _sm.addTransition<s1, e0, s0>();

    s1* _s1 = _sm.getState<s1>();
    EXPECT_CALL(*_s1, onError(_)).Times(1);
    ON_CALL(*_s1, getTransitions()).WillByDefault([&](){ return TTransitions{ _s1->createTransition<e0, s0>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_add_transition_to_child)
{
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<s0, NiceMock<s1>>();

    _sm.addTransition<s0, e0, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onError(_)).Times(1);
    ON_CALL(*_s0, getTransitions()).WillByDefault([&](){ return TTransitions{ _s0->createTransition<e0, s1>() }; });
    _sm.setup();
}

TEST_F(DsmFixture, test_entry_exit)
{
    _sm.addState<s0, Entry>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEntry()).Times(1);
    EXPECT_CALL(*_s0, onExit()).Times(1);

    ASSERT_FALSE(_sm.checkStates<s0>());

    _sm.start();

    ASSERT_TRUE((_sm.checkStates<s0>()));

    _sm.stop();

    ASSERT_FALSE(_sm.checkStates<s0>());
}

TEST_F(DsmFixture, test_start_sm_without_initial_state)
{
    _sm.addState<NiceMock<s0>>();
    _sm.addState<NiceMock<s1>>();

    _sm.start();

    ASSERT_TRUE((_sm.checkStates<sm>()));
    ASSERT_FALSE(_sm.checkStates<s0>());
    ASSERT_FALSE(_sm.checkStates<s1>());
}

TEST_F(DsmFixture, test_start_sm_with_initial_state)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();

    _sm.start();

    ASSERT_TRUE((_sm.checkStates<s0>()));
    ASSERT_FALSE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_running_machine_preserves_configuration)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    auto* initial = _sm.getState<s0>();
    ASSERT_NE(nullptr, initial);
    EXPECT_CALL(*initial, onEntry()).Times(1);
    EXPECT_CALL(*initial, onExit()).Times(1);
    EXPECT_CALL(_sm, getStates()).Times(0);

    _sm.start();
    _sm.start();
    _sm.setup();
    _sm.clear();
    _sm.addState<s2>();
    _sm.addTransition<s0, e0, s1>();
    _sm.processEvent(e0{});

    EXPECT_TRUE(_sm.checkStates<s0>());
    EXPECT_EQ(nullptr, _sm.getState<s2>());

    _sm.stop();
    _sm.stop();
    _sm.clear();
    EXPECT_EQ(nullptr, _sm.getState<s0>());
    EXPECT_EQ(nullptr, _sm.getState<s1>());
}

TEST_F(DsmFixture, test_external_transition_not_started)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(0);
    EXPECT_CALL(*_s0, guard(_)).Times(0);

    _sm.processEvent(e0{});

    ASSERT_FALSE(_sm.checkStates<sm>());
    ASSERT_FALSE(_sm.checkStates<s0>());
    ASSERT_FALSE(_sm.checkStates<s1>());
}

TEST_F(DsmFixture, test_external_transition)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(0);
    EXPECT_CALL(*_s0, guard(_)).Times(0);

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_external_complex_transition)
{
    _sm.addState<sm, NiceMock<s0>, Entry>();
    _sm.addState<s0, NiceMock<s1>, Entry>();
    _sm.addState<s0, NiceMock<s2>>();
    _sm.addState<s2, NiceMock<s3>, Entry>();
    _sm.addState<sm, NiceMock<s4>>();
    _sm.addState<s4, NiceMock<s5>>();
    _sm.addState<s4, NiceMock<s6>>();
    _sm.addState<s5, NiceMock<s7>>();
    _sm.addState<s5, NiceMock<s8>>();
    _sm.addTransition<s3, e0, s8>();

    _sm.start();
    ASSERT_TRUE((_sm.checkStates<s0, s1>()));
    _sm.transit<s2>();
    ASSERT_TRUE((_sm.checkStates<s0, s2, s3>()));
    _sm.processEvent(e0{});
    ASSERT_TRUE((_sm.checkStates<s4, s5, s8>()));
}

TEST_F(DsmFixture, test_external_transition_action)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(1);
    EXPECT_CALL(*_s0, guard(_)).Times(0);

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_external_transition_guard_true)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::guard, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(0);
    EXPECT_CALL(*_s0, guard(_)).Times(1);
    ON_CALL(*_s0, guard(_)).WillByDefault(Return(true));

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_external_transition_guard_false)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::guard, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(0);
    EXPECT_CALL(*_s0, guard(_)).Times(1);
    ON_CALL(*_s0, guard(_)).WillByDefault(Return(false));

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s0>()));
}

TEST_F(DsmFixture, test_external_transition_action_guard_true)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0, &s0::guard, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(1);
    EXPECT_CALL(*_s0, guard(_)).Times(1);
    ON_CALL(*_s0, guard(_)).WillByDefault(Return(true));

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_external_transition_action_guard_false)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0, &s0::guard, s1>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(0);
    EXPECT_CALL(*_s0, guard(_)).Times(1);
    ON_CALL(*_s0, guard(_)).WillByDefault(Return(false));

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s0>()));
}

TEST_F(DsmFixture, test_flat_transition_accepts_capturing_callables)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();

    bool enabled = false;
    int calls = 0;
    {
        const auto action = [&calls, count = 0](const e0&) mutable { calls = ++count; };
        auto guard = [&enabled](const e0&) { return enabled; };
        _sm.addTransition<s0, e0, s1>(action, guard);
    }

    _sm.start();
    _sm.processEvent(e0{});
    EXPECT_TRUE(_sm.checkStates<s0>());
    EXPECT_EQ(0, calls);

    enabled = true;
    _sm.processEvent(e0{});
    EXPECT_TRUE(_sm.checkStates<s1>());
    EXPECT_EQ(1, calls);
}

static bool acceptsPayload(const PayloadEvent& event)
{
    return event.payload == "go";
}

TEST_F(DsmFixture, test_enclosed_transition_accepts_function_object_and_free_function)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    auto* source = _sm.getState<s0>();
    ASSERT_NE(nullptr, source);

    std::string received;
    EXPECT_CALL(*source, getTransitions()).WillOnce([&]() {
        std::function<void(const PayloadEvent&)> action = [&](const PayloadEvent& event) {
            received = event.payload;
        };
        return TTransitions{source->createTransition<PayloadEvent, s1>(std::move(action),
                                                                     acceptsPayload)};
    });
    _sm.setup();
    _sm.start();

    _sm.processEvent(PayloadEvent{"wait"});
    EXPECT_TRUE(_sm.checkStates<s0>());
    EXPECT_TRUE(received.empty());

    _sm.processEvent(PayloadEvent{"go"});
    EXPECT_TRUE(_sm.checkStates<s1>());
    EXPECT_EQ("go", received);
}

TEST_F(DsmFixture, test_enclosed_callable_transition_reports_invalid_destination)
{
    _sm.addState<NiceMock<s0>, Entry>();
    auto* source = _sm.getState<s0>();
    ASSERT_NE(nullptr, source);

    EXPECT_CALL(*source, onError(_)).WillOnce([](std::exception_ptr error) {
        EXPECT_THAT(dsm::what(error), ::testing::HasSubstr("Destination state"));
    });
    EXPECT_CALL(*source, getTransitions()).WillOnce([&]() {
        auto* transition = source->createTransition<e0, s1>([](const e0&) {});
        EXPECT_EQ(nullptr, transition);
        return TTransitions{transition};
    });

    _sm.setup();
    _sm.start();
    _sm.processEvent(e0{});
    EXPECT_TRUE(_sm.checkStates<s0>());
}

TEST_F(DsmFixture, test_callable_transition_can_omit_action_or_guard)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();

    int calls = 0;
    bool enabled = false;
    _sm.addTransition<s0, e0>([&calls](const e0&) { ++calls; });
    _sm.addTransition<s0, e1, s1>(nullptr, [&enabled](const e1&) { return enabled; });

    _sm.start();
    _sm.processEvent(e0{});
    EXPECT_EQ(1, calls);
    EXPECT_TRUE(_sm.checkStates<s0>());

    _sm.processEvent(e1{});
    EXPECT_TRUE(_sm.checkStates<s0>());
    enabled = true;
    _sm.processEvent(e1{});
    EXPECT_TRUE(_sm.checkStates<s1>());
}

TEST_F(DsmFixture, test_callable_action_exception_is_reported_by_source_state)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    auto* source = _sm.getState<s0>();
    ASSERT_NE(nullptr, source);

    EXPECT_CALL(*source, onError(_)).WillOnce([](std::exception_ptr error) {
        EXPECT_EQ("callable action failed", dsm::what(error));
    });
    _sm.addTransition<s0, e0, s1>([](const e0&) {
        throw std::runtime_error("callable action failed");
    });

    _sm.start();
    _sm.processEvent(e0{});
    EXPECT_TRUE(_sm.checkStates<s0>());
}

TEST_F(DsmFixture, test_rejected_duplicate_transition_releases_callable_capture)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s1>();

    auto capture = std::make_shared<int>(0);
    std::weak_ptr<int> lifetime = capture;
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addTransition<s0, e0, s1>([capture](const e0&) { ++*capture; });
    capture.reset();
    EXPECT_TRUE(lifetime.expired());

    _sm.start();
    _sm.processEvent(e0{});
    EXPECT_TRUE(_sm.checkStates<s1>());
}

TEST_F(DsmFixture, test_internal_transition_action)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(1);
    EXPECT_CALL(*_s0, guard(_)).Times(0);

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s0>()));
}

TEST_F(DsmFixture, test_internal_transition_action_guard_true)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0, &s0::guard>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(1);
    EXPECT_CALL(*_s0, guard(_)).Times(1);
    ON_CALL(*_s0, guard(_)).WillByDefault(Return(true));

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s0>()));
}

TEST_F(DsmFixture, test_internal_transition_action_guard_false)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0, &s0::guard>();

    s0* _s0 = _sm.getState<s0>();
    EXPECT_CALL(*_s0, onEvent0(_)).Times(0);
    EXPECT_CALL(*_s0, guard(_)).Times(1);
    ON_CALL(*_s0, guard(_)).WillByDefault(Return(false));

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s0>()));
}

TEST_F(DsmFixture, test_action_with_transit)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();

    s0* _s0 = _sm.getState<s0>();
    ON_CALL(*_s0, onEvent0(_)).WillByDefault([&] () { _s0->transit<s1>(); });

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_transit_outside_process)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();

    s0* _s0 = _sm.getState<s0>();
    ON_CALL(*_s0, onEvent0(_)).WillByDefault([&] () { _s0->transit<s1>(); });

    _sm.start();
    _s0->transit<s1>();

    ASSERT_TRUE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_post_event_on_entry)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();
    _sm.addTransition<s1, e1, s1, &s1::onEvent1>();

    s0* _s0 = _sm.getState<s0>();
    s1* _s1 = _sm.getState<s1>();

    bool event1Reached = false;

    ON_CALL(*_s0, onEvent0(_)).WillByDefault([&] () { _s0->transit<s1>(); });
    ON_CALL(*_s1, onEntry()).WillByDefault([&] () { _s1->postEvent(e1{}); });
    ON_CALL(*_s1, onEvent1(_)).WillByDefault([&] () { event1Reached = true; });

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s1>()));
    ASSERT_TRUE(event1Reached);
}

TEST_F(DsmFixture, test_error_on_entry)
{
    _sm.addState<NiceMock<s0>, Entry>();

    s0* _s0 = _sm.getState<s0>();
    ON_CALL(*_s0, onEntry()).WillByDefault([&]() { throw "exception on entry"; });
    EXPECT_CALL(*_s0, onError(_)).Times(1);

    _sm.start();

    ASSERT_TRUE((_sm.checkStates<s0>()));
}

TEST_F(DsmFixture, test_error_on_exit)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s1>();

    s0* _s0 = _sm.getState<s0>();
    ON_CALL(*_s0, onExit()).WillByDefault([&]() { throw "exception on exit"; });
    EXPECT_CALL(*_s0, onError(_)).Times(1);

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_error_on_action)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0, s1>();

    s0* _s0 = _sm.getState<s0>();
    ON_CALL(*_s0, onEvent0(_)).WillByDefault([&]() { throw "exception on action"; });
    EXPECT_CALL(*_s0, onError(_)).Times(1);

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s0>()));
}

TEST_F(DsmFixture, test_default_error_handling)
{
    _sm.addState<NiceMock<s6>, Entry>();
    _sm.addTransition<s6, e0, s6, &s6::onEvent0>();
    _sm.addTransition<s6, e1, s6, &s6::onEvent1, &s6::guard>();
    _sm.addTransition<s6, e2, s6, &s6::onEvent2>();

    s6* _s6 = _sm.getState<s6>();
    ON_CALL(*_s6, onEntry()).WillByDefault([&]() { throw "exception on entry"; });
    ON_CALL(*_s6, onExit()).WillByDefault([&]() { throw std::string("exception on exit"); });
    ON_CALL(*_s6, onEvent0(_)).WillByDefault([&]() { throw std::logic_error("exception on action"); });
    ON_CALL(*_s6, guard(_)).WillByDefault([&]() -> bool { throw details::SmError() << "exception on guard"; });
    ON_CALL(*_s6, onEvent2(_)).WillByDefault([&]() { throw unknown_error(); });

    _sm.start();
    _sm.processEvent(e0{});
    _sm.processEvent(e1{});
    _sm.processEvent(e2{});
}

TEST_F(DsmFixture, test_store)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();

    s0* _s0 = _sm.getState<s0>();
    ON_CALL(*_s0, onEvent0(_)).WillByDefault([&]() {
        ASSERT_EQ("initial", _s0->store()->data);
        _s0->store()->data = "changed";
    });

    _sm.store()->data = "initial";
    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_EQ("changed", _sm.store()->data);
}

TEST_F(DsmFixture, test_composite_states)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<s0, NiceMock<s1>, Entry>();

    _sm.start();

    ASSERT_TRUE((_sm.checkStates<s0, s1>()));
}

TEST_F(DsmFixture, test_ortho_states)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<s0, NiceMock<s1>, Entry>();
    _sm.addState<s0, NiceMock<s2>>();
    _sm.addState<s0, NiceMock<s3>, 1, Entry>();
    _sm.addState<s0, NiceMock<s4>, 1>();

    _sm.start();

    ASSERT_TRUE((_sm.checkStates<s0, s1>()));
    ASSERT_TRUE((_sm.checkStates<s0, s3>()));
}

TEST_F(DsmFixture, test_event_transitions_in_both_orthogonal_regions)
{
    _sm.addState<s0, Entry>("parent");
    _sm.addState<s0, s1, Entry>("first");
    _sm.addState<s0, s2>("second");
    _sm.addState<s0, s3, 1, Entry>("third");
    _sm.addState<s0, s4, 1>("fourth");
    _sm.addTransition<s1, e0, s2>();
    _sm.addTransition<s3, e0, s4>();

    _sm.start();
    _sm.processEvent(e0{});

    EXPECT_FALSE(_sm.checkStates<s1>());
    EXPECT_FALSE(_sm.checkStates<s3>());
    EXPECT_TRUE((_sm.checkStates<s0, s2>()));
    EXPECT_TRUE((_sm.checkStates<s0, s4>()));

    std::ostringstream output;
    output << *_sm.getState<s0>();
    EXPECT_EQ("parent[->second|->fourth]", output.str());
}

TEST_F(DsmFixture, test_parent_guard_allows_child_transition_when_rejected)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<s0, NiceMock<s1>, Entry>();
    _sm.addState<s0, s2>();
    _sm.addState<s3>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0, &s0::guard, s3>();
    _sm.addTransition<s1, e0, s2>();
    auto* parent = _sm.getState<s0>();
    ASSERT_NE(nullptr, parent);
    EXPECT_CALL(*parent, guard(_)).WillOnce(Return(false)).WillOnce(Return(true));
    EXPECT_CALL(*parent, onEvent0(_)).Times(1);

    _sm.start();
    _sm.processEvent(e0{});
    EXPECT_TRUE((_sm.checkStates<s0, s2>()));

    _sm.processEvent(e0{});
    EXPECT_TRUE(_sm.checkStates<s3>());
    EXPECT_FALSE(_sm.checkStates<s0>());
    EXPECT_FALSE(_sm.checkStates<s2>());
}

TEST_F(DsmFixture, test_triggering_event)
{
    e0 _e0;
    e1 _e1;
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addState<NiceMock<s2>>();
    _sm.addTransition<s0, e0, s1>();
    _sm.addTransition<s1, e1, s2>();

    s0* _s0 = _sm.getState<s0>();
    s1* _s1 = _sm.getState<s1>();
    s2* _s2 = _sm.getState<s2>();

    ON_CALL(*_s0, onEntry()).WillByDefault([&]() {
        ASSERT_TRUE(nullptr == _s0->trigEvent<e0>());
        ASSERT_TRUE(nullptr == _s0->trigEvent<e1>());
    });

    ON_CALL(*_s1, onEntry()).WillByDefault([&]() {
        ASSERT_TRUE(&_e0 == _s1->trigEvent<e0>());
        ASSERT_TRUE(nullptr == _s1->trigEvent<e1>());
    });

    ON_CALL(*_s2, onEntry()).WillByDefault([&]() {
        ASSERT_TRUE(nullptr == _s2->trigEvent<e0>());
        ASSERT_TRUE(&_e1 == _s2->trigEvent<e1>());
    });

    ON_CALL(*_s0, onExit()).WillByDefault([&]() {
        ASSERT_TRUE(&_e0 == _s0->trigEvent<e0>());
        ASSERT_TRUE(nullptr == _s0->trigEvent<e1>());
    });

    ON_CALL(*_s1, onExit()).WillByDefault([&]() {
        ASSERT_TRUE(nullptr == _s1->trigEvent<e0>());
        ASSERT_TRUE(&_e1 == _s1->trigEvent<e1>());
    });

    ON_CALL(*_s2, onExit()).WillByDefault([&]() {
        ASSERT_TRUE(nullptr == _s2->trigEvent<e0>());
        ASSERT_TRUE(nullptr == _s2->trigEvent<e1>());
    });

    _sm.start();
    _sm.processEvent(_e0);
    _sm.processEvent(_e1);
    _sm.stop();
}

TEST_F(DsmFixture, test_shallow_history)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addState<s1, NiceMock<s2>, Entry>();
    _sm.addState<s1, NiceMock<s3>>();

    _sm.addTransition<s0, e0, s1>();
    _sm.addTransition<s1, e1, s0>();
    _sm.addTransition<s2, e2, s3>();
    _sm.addTransition<s3, e3, s2>();

    _sm.setHistory<sm>(History::Shallow);

    _sm.start();
    ASSERT_TRUE((_sm.checkStates<s0>()));
    _sm.processEvent(e0{});
    ASSERT_TRUE((_sm.checkStates<s1, s2>()));
    _sm.processEvent(e2{});
    ASSERT_TRUE((_sm.checkStates<s1, s3>()));
    _sm.processEvent(e1{});
    ASSERT_TRUE((_sm.checkStates<s0>()));
    _sm.processEvent(e0{});
    ASSERT_TRUE((_sm.checkStates<s1, s2>()));
}

TEST_F(DsmFixture, test_deep_history)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addState<s1, NiceMock<s2>, Entry>();
    _sm.addState<s1, NiceMock<s3>>();

    _sm.addTransition<s0, e0, s1>();
    _sm.addTransition<s1, e1, s0>();
    _sm.addTransition<s2, e2, s3>();
    _sm.addTransition<s3, e3, s2>();

    _sm.setHistory<sm>(History::Deep);

    _sm.start();
    ASSERT_TRUE((_sm.checkStates<s0>()));
    _sm.processEvent(e0{});
    ASSERT_TRUE((_sm.checkStates<s1, s2>()));
    _sm.processEvent(e2{});
    ASSERT_TRUE((_sm.checkStates<s1, s3>()));
    _sm.processEvent(e1{});
    ASSERT_TRUE((_sm.checkStates<s0>()));
    _sm.processEvent(e0{});
    ASSERT_TRUE((_sm.checkStates<s1, s3>()));
}

TEST_F(DsmFixture, test_clear_history_recursively_keeps_history_enabled)
{
    _sm.addState<s0, Entry>();
    _sm.addState<s0, s1, Entry>();
    _sm.addState<s0, s2>();
    _sm.addTransition<s1, e0, s2>();
    _sm.setHistory<sm>(History::Deep);

    _sm.start();
    _sm.processEvent(e0{});
    ASSERT_TRUE((_sm.checkStates<s0, s2>()));
    _sm.stop();
    _sm.clearHistory<sm>(true);

    _sm.start();
    EXPECT_TRUE((_sm.checkStates<s0, s1>()));
    EXPECT_EQ(History::Deep, (_sm.getHistory<sm, 0>()));
    _sm.processEvent(e0{});
    _sm.stop();

    _sm.start();
    EXPECT_TRUE((_sm.checkStates<s0, s2>()));
}

TEST_F(DsmFixture, test_reset_history_only_resets_selected_region_and_descendants)
{
    _sm.addState<s0, Entry>();
    _sm.addState<s0, s1, Entry>();
    _sm.addState<s2, 1, Entry>();
    _sm.addState<s2, s3, Entry>();
    _sm.setHistory<sm, 0>(History::Shallow);
    _sm.setHistory<sm, 1>(History::Shallow);
    _sm.setHistory<s0, 0>(History::Shallow);
    _sm.setHistory<s2, 0>(History::Shallow);
    ASSERT_EQ(History::Shallow, (_sm.getHistory<sm, 0>()));
    ASSERT_EQ(History::Shallow, (_sm.getHistory<s0, 0>()));

    _sm.resetHistory<sm, 0>(true);
    EXPECT_EQ(std::nullopt, (_sm.getHistory<sm, 0>()));
    EXPECT_EQ(std::nullopt, (_sm.getHistory<s0, 0>()));
    EXPECT_EQ(History::Shallow, (_sm.getHistory<sm, 1>()));
    EXPECT_EQ(History::Shallow, (_sm.getHistory<s2, 0>()));

    _sm.resetHistory<sm>();
    EXPECT_EQ(std::nullopt, (_sm.getHistory<sm, 1>()));
    EXPECT_EQ(History::Shallow, (_sm.getHistory<s2, 0>()));
}

TEST_F(DsmFixture, test_history_error)
{
    _sm.addState<sm, s0>();
    _sm.addState<s0, s1>();
    _sm.addState<s1, s2>();
    _sm.addState<s2, s3>();

    _sm.setHistory<s1, 0>(History::Deep);
    ASSERT_EQ(History::Deep, (_sm.getHistory<s1, 0>()));
    _sm.setHistory<s0, 0>(History::Deep);
    ASSERT_EQ(std::nullopt, (_sm.getHistory<s0, 0>()));
    _sm.setHistory<s2, 0>(History::Deep);
    ASSERT_EQ(std::nullopt, (_sm.getHistory<s2, 0>()));
    _sm.setHistory<s2, 0>(History::Shallow);
    ASSERT_EQ(std::nullopt, (_sm.getHistory<s2, 0>()));
    _sm.setHistory<s0, 0>(History::Shallow);
    ASSERT_EQ(History::Shallow, (_sm.getHistory<s0, 0>()));
    _sm.setHistory<s3, 0>(History::Shallow);
    ASSERT_EQ(std::nullopt, (_sm.getHistory<s3, 0>()));
    _sm.setHistory<s4, 0>(History::Shallow);
    ASSERT_EQ(std::nullopt, (_sm.getHistory<s4, 0>()));
}

TEST_F(DsmFixture, test_post_event)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();

    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();
    _sm.addTransition<s0, e1, s1>();

    s0* _s0 = _sm.getState<s0>();
    ON_CALL(*_s0, onEvent0(_)).WillByDefault([&]() { return _s0->postEvent(e1{}); });

    _sm.start();
    _sm.processEvent(e0{});

    ASSERT_TRUE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_posted_events_are_processed_in_order)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<s1>();
    _sm.addState<s2>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();
    _sm.addTransition<s0, e1, s1>();
    _sm.addTransition<s1, e2, s2>();
    auto* initial = _sm.getState<s0>();
    ASSERT_NE(nullptr, initial);
    EXPECT_CALL(*initial, onEvent0(_)).WillOnce([&]() {
        initial->postEvent(e1{});
        initial->postEvent(e2{});
    });

    _sm.start();
    _sm.postEvent(e0{});

    EXPECT_TRUE(_sm.checkStates<s2>());
}

TEST_F(DsmFixture, test_idle_post_event_processes_event_immediately)
{
    _sm.addState<s0, Entry>();
    _sm.addState<s1>();
    _sm.addTransition<s0, e0, s1>();

    _sm.start();
    _sm.postEvent(e0{});

    EXPECT_TRUE(_sm.checkStates<s1>());
}

TEST_F(DsmFixture, test_reentrant_process_event_waits_for_the_current_transition)
{
    _sm.addState<s0, Entry>();
    _sm.addState<s1>();
    _sm.addState<s2>();
    _sm.addTransition<s0, e0, s1>([&](const e0&) {
        _sm.processEvent(e1{});
        EXPECT_TRUE(_sm.checkStates<s0>());
    });
    _sm.addTransition<s1, e1, s2>();

    _sm.start();
    _sm.processEvent(e0{});

    EXPECT_TRUE(_sm.checkStates<s2>());
}

TEST_F(DsmFixture, test_events_posted_on_start_wait_for_all_regions)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<s1, 1, Entry>();
    _sm.addState<s2, 1>();
    _sm.addTransition<s1, e0, s2>();
    auto* initial = _sm.getState<s0>();
    ASSERT_NE(nullptr, initial);
    EXPECT_CALL(*initial, onEntry()).WillOnce([&]() { _sm.postEvent(e0{}); });

    _sm.start();

    EXPECT_TRUE(_sm.checkStates<s0>());
    EXPECT_TRUE(_sm.checkStates<s2>());
}

TEST_F(DsmFixture, test_direct_transition_drains_posted_events)
{
    _sm.addState<s0, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addState<s2>();
    _sm.addTransition<s1, e1, s2>();
    auto* intermediate = _sm.getState<s1>();
    ASSERT_NE(nullptr, intermediate);
    EXPECT_CALL(*intermediate, onEntry()).WillOnce([&]() { _sm.postEvent(e1{}); });

    _sm.start();
    _sm.transit<s1>();

    EXPECT_TRUE(_sm.checkStates<s2>());
}

TEST_F(DsmFixture, test_handled_deferred_event_drains_posted_events)
{
    _sm.addState<s0, Entry>();
    _sm.addState<s1>();
    _sm.addState<s2>();
    _sm.addTransition<s0, e0, s1>([&](const e0&) { _sm.postEvent(e1{}); });
    _sm.addTransition<s1, e1, s2>();

    _sm.start();
    _sm.deferEvent(e0{});

    EXPECT_TRUE(_sm.checkStates<s2>());
}

TEST_F(DsmFixture, test_clear_discards_deferred_events)
{
    _sm.addState<s0, Entry>();
    _sm.start();
    _sm.deferEvent(e1{});
    _sm.stop();
    _sm.clear();

    _sm.addState<s0, Entry>();
    _sm.addState<s1>();
    _sm.addTransition<s0, e1, s1>();
    _sm.start();
    _sm.processEvent(e0{});

    EXPECT_TRUE(_sm.checkStates<s0>());
}

TEST_F(DsmFixture, test_dispatch_recovers_when_error_handler_throws)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<s1>();
    _sm.addTransition<s0, e0>([](const e0&) { throw std::runtime_error("action"); });
    _sm.addTransition<s0, e1, s1>();
    auto* initial = _sm.getState<s0>();
    ASSERT_NE(nullptr, initial);
    EXPECT_CALL(*initial, onError(_)).WillOnce([](std::exception_ptr) {
        throw std::runtime_error("reported error");
    });

    _sm.start();
    EXPECT_THROW(_sm.postEvent(e0{}), std::runtime_error);
    _sm.postEvent(e1{});

    EXPECT_TRUE(_sm.checkStates<s1>());
}

TEST_F(DsmFixture, test_post_event_forwards_only_queued_payloads)
{
    _sm.addState<NiceMock<s6>, Entry>();
    _sm.addTransition<s6, e0, s6, &s6::onEvent0>();
    _sm.addTransition<s6, PayloadEvent, s6, &s6::onPayload>();
    auto* state = _sm.getState<s6>();
    ASSERT_NE(nullptr, state);

    PayloadEvent immediate{"immediate"};
    PayloadEvent lvalue{"lvalue"};
    EXPECT_CALL(*state, onEvent0(_)).WillOnce([&]() {
        PayloadEvent temporary{"queued"};
        Event<PayloadEvent>& base = temporary;
        _sm.postEvent(std::move(base));
        _sm.postEvent<PayloadEvent>(lvalue);
    });
    {
        ::testing::InSequence order;
        EXPECT_CALL(*state, onPayload(_)).WillOnce([&](const PayloadEvent& event) {
            EXPECT_EQ(&immediate, &event);
        });
        EXPECT_CALL(*state, onPayload(_)).WillOnce([](const PayloadEvent& event) {
            EXPECT_EQ("queued", event.payload);
            EXPECT_EQ(0, event.copies);
            EXPECT_EQ(1, event.moves);
        });
        EXPECT_CALL(*state, onPayload(_)).WillOnce([](const PayloadEvent& event) {
            EXPECT_EQ("lvalue", event.payload);
            EXPECT_EQ(1, event.copies);
            EXPECT_EQ(0, event.moves);
        });
    }

    _sm.start();
    _sm.postEvent(std::move(immediate));
    _sm.processEvent(e0{});
    EXPECT_EQ("lvalue", lvalue.payload);
}

TEST_F(DsmFixture, test_defer_event_forwards_unhandled_payloads)
{
    _sm.addState<s0, Entry>();
    _sm.addState<NiceMock<s6>>();
    _sm.addTransition<s0, e3, s6>();
    _sm.addTransition<s6, e0, s6, &s6::onEvent0>();
    _sm.addTransition<s6, PayloadEvent, s6, &s6::onPayload>();
    auto* state = _sm.getState<s6>();
    ASSERT_NE(nullptr, state);

    {
        ::testing::InSequence order;
        EXPECT_CALL(*state, onPayload(_)).WillOnce([](const PayloadEvent& event) {
            EXPECT_EQ("movable", event.payload);
            EXPECT_EQ(0, event.copies);
            EXPECT_EQ(1, event.moves);
        });
        EXPECT_CALL(*state, onPayload(_)).Times(2).WillRepeatedly([](const PayloadEvent& event) {
            EXPECT_EQ("const", event.payload);
            EXPECT_EQ(1, event.copies);
            EXPECT_EQ(0, event.moves);
        });
    }

    EXPECT_CALL(*state, onEvent0(_)).Times(1);

    _sm.start();
    const PayloadEvent constant{"const"};
    _sm.deferEvent(e0{});
    _sm.deferEvent(PayloadEvent{"movable"});
    _sm.deferEvent(std::move(constant));
    _sm.deferEvent<PayloadEvent>(constant);
    _sm.processEvent(e3{});
}

TEST_F(DsmFixture, test_defer_event_accepts_copy_only_rvalues)
{
    struct CopyOnly : Event<CopyOnly>
    {
        CopyOnly() = default;
        CopyOnly(const CopyOnly&) = default;
        CopyOnly(CopyOnly&&) = delete;
    };

    _sm.addState<s0, Entry>();
    _sm.addState<s1>();
    _sm.addState<s2>();
    _sm.addTransition<s0, e0, s1>();
    _sm.addTransition<s1, CopyOnly, s2>();

    _sm.start();
    _sm.deferEvent(CopyOnly{});
    EXPECT_TRUE(_sm.checkStates<s0>());
    _sm.processEvent(e0{});
    EXPECT_TRUE(_sm.checkStates<s2>());
}

TEST_F(DsmFixture, test_defer_event)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();

    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();
    _sm.addTransition<s1, e1, s1, &s1::onEvent1>();
    _sm.addTransition<s0, e2, s1>();

    bool onEvent1Called = false;
    s1* _s1 = _sm.getState<s1>();
    ON_CALL(*_s1, onEvent1(_)).WillByDefault([&]() { onEvent1Called = true; });

    _sm.start();
    _sm.deferEvent(e1{});
    ASSERT_FALSE(onEvent1Called);
    _sm.processEvent(e0{});
    ASSERT_FALSE(onEvent1Called);
    _sm.processEvent(e2{});
    ASSERT_TRUE(onEvent1Called);

    ASSERT_TRUE((_sm.checkStates<s1>()));
}

TEST_F(DsmFixture, test_deferred_event_from_action_retries_until_guard_passes)
{
    _sm.addState<NiceMock<s6>, Entry>();
    _sm.addTransition<s6, e2, s6, &s6::onEvent2>();
    _sm.addTransition<s6, e1, s6, &s6::onEvent1, &s6::guard>();
    auto* initial = _sm.getState<s6>();
    ASSERT_NE(nullptr, initial);

    bool allowEvent = false;
    int handled = 0;
    EXPECT_CALL(*initial, onEvent2(_)).WillOnce([&]() {
        initial->deferEvent(e1{});
    });
    EXPECT_CALL(*initial, guard(_)).Times(2).WillRepeatedly([&]() {
        return allowEvent;
    });
    EXPECT_CALL(*initial, onEvent1(_)).WillOnce([&]() { ++handled; });

    _sm.start();
    _sm.processEvent(e2{});
    EXPECT_EQ(0, handled);

    allowEvent = true;
    _sm.processEvent(e3{});
    EXPECT_EQ(1, handled);
    _sm.processEvent(e3{});
    EXPECT_EQ(1, handled);
}

TEST_F(DsmFixture, test_enclosed_setup_registers_nested_states_and_transitions)
{
    struct Target : State<Target, sm> {};

    struct Source : State<Source, sm>
    {
        TTransitions getTransitions() override
        {
            return {createTransition<e0, Target>()};
        }
    };

    struct Composite : State<Composite, sm>
    {
        TStates getStates() override
        {
            return {createState<Source, Entry>(), createState<Target>()};
        }
    };

    EXPECT_CALL(_sm, getStates()).WillOnce([&]() {
        return TStates{_sm.createState<Composite, 1, Entry>()};
    });

    _sm.setup();
    _sm.start();
    ASSERT_TRUE((_sm.checkStates<Composite, Source>()));

    _sm.processEvent(e0{});
    EXPECT_FALSE(_sm.checkStates<Source>());
    EXPECT_TRUE((_sm.checkStates<Composite, Target>()));
}

TEST_F(DsmFixture, test_final_state_completes_machine)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<Done>("done");
    _sm.addTransition<s0, e0, Done>();
    _sm.addTransition<sm, e1, sm, &sm::onEvent1>();
    EXPECT_CALL(_sm, onEvent1(_)).Times(0);

    EXPECT_FALSE(_sm.completed());
    _sm.start();
    EXPECT_FALSE(_sm.completed());
    _sm.processEvent(e0{});

    EXPECT_TRUE(_sm.completed());
    EXPECT_TRUE(_sm.checkStates<Done>());
    EXPECT_FALSE(_sm.checkStates<s0>());
    Visitor visitor;
    _sm.visit(visitor);
    ASSERT_EQ(2u, visitor.states.size());
    EXPECT_EQ("done", visitor.states.back());

    _sm.processEvent(e1{});
    _sm.postEvent(e1{});
    _sm.deferEvent(e1{});
    _sm.transit<s0>();
    EXPECT_TRUE(_sm.checkStates<Done>());

    _sm.stop();
    EXPECT_FALSE(_sm.completed());
    EXPECT_FALSE(_sm.checkStates<Done>());
}

TEST_F(DsmFixture, test_completion_discards_events_left_in_queue)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<Done>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();
    _sm.addTransition<s0, e2, Done>();
    _sm.addTransition<sm, e1, sm, &sm::onEvent1>();
    _sm.setHistory<sm>(History::Shallow);

    auto* initial = _sm.getState<s0>();
    ASSERT_NE(nullptr, initial);
    EXPECT_CALL(*initial, onEvent0(_)).WillOnce([&]() {
        initial->postEvent(e2{});
        initial->postEvent(e1{});
    });
    EXPECT_CALL(_sm, onEvent1(_)).Times(0);

    _sm.start();
    _sm.processEvent(e0{});
    ASSERT_TRUE(_sm.completed());

    _sm.stop();
    _sm.start();
    EXPECT_TRUE(_sm.checkStates<s0>());
    _sm.processEvent(e3{});
    EXPECT_FALSE(_sm.completed());
}

TEST_F(DsmFixture, test_queued_transition_to_final_exits_current_state)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<NiceMock<s1>>();
    _sm.addState<Done>();
    _sm.addTransition<s0, e0, s0, &s0::onEvent0>();

    auto* initial = _sm.getState<s0>();
    auto* intermediate = _sm.getState<s1>();
    ASSERT_NE(nullptr, initial);
    ASSERT_NE(nullptr, intermediate);
    EXPECT_CALL(*initial, onEvent0(_)).WillOnce([&]() {
        _sm.transit<s1>();
        _sm.transit<Done>();
    });
    EXPECT_CALL(*intermediate, onEntry()).Times(1);
    EXPECT_CALL(*intermediate, onExit()).Times(1);

    _sm.start();
    _sm.processEvent(e0{});

    EXPECT_TRUE(_sm.completed());
    EXPECT_TRUE(_sm.checkStates<Done>());
    EXPECT_FALSE(_sm.checkStates<s1>());
}

TEST_F(DsmFixture, test_machine_completes_after_all_orthogonal_regions)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<Done>();
    _sm.addState<NiceMock<s1>, 1, Entry>();
    _sm.addState<OtherDone, 1>();
    _sm.addTransition<s0, e0, Done>();
    _sm.addTransition<s1, e1, OtherDone>();

    _sm.start();
    _sm.processEvent(e0{});
    EXPECT_TRUE(_sm.checkStates<Done>());
    EXPECT_TRUE(_sm.checkStates<s1>());
    EXPECT_FALSE(_sm.completed());

    _sm.transit<s0>();
    EXPECT_TRUE(_sm.checkStates<Done>());
    EXPECT_FALSE(_sm.checkStates<s0>());

    _sm.processEvent(e1{});
    EXPECT_TRUE(_sm.completed());
    EXPECT_TRUE(_sm.checkStates<Done>());
    EXPECT_TRUE(_sm.checkStates<OtherDone>());
}

TEST_F(DsmFixture, test_nested_final_state_completes_composite_and_clears_region_history)
{
    _sm.addState<NiceMock<s0>, Entry>();
    _sm.addState<s0, NiceMock<s1>, Entry>();
    _sm.addState<s0, Done>();
    _sm.addState<s1, NiceMock<s3>, Entry>();
    _sm.addState<s1, NiceMock<s4>>();
    _sm.addState<NiceMock<s2>>();
    _sm.setHistory<s0, 0>(History::Deep);
    _sm.addTransition<s3, e0, s4>();
    _sm.addTransition<s1, e1, Done>();
    _sm.addTransition<s0, e2, s2>();
    _sm.addTransition<s2, e3, s0>();

    auto* composite = _sm.getState<s0>();
    ASSERT_NE(nullptr, composite);
    _sm.start();
    _sm.processEvent(e0{});
    ASSERT_TRUE((_sm.checkStates<s0, s1, s4>()));

    _sm.processEvent(e1{});
    EXPECT_TRUE((_sm.checkStates<s0, Done>()));
    EXPECT_TRUE(composite->completed());
    EXPECT_FALSE(_sm.completed());

    auto* done = _sm.getState<Done>();
    ASSERT_NE(nullptr, done);
    done->transit<s2>();
    EXPECT_TRUE((_sm.checkStates<s0, Done>()));

    _sm.processEvent(e2{});
    EXPECT_TRUE(_sm.checkStates<s2>());
    EXPECT_FALSE(composite->completed());
    _sm.processEvent(e3{});
    EXPECT_TRUE((_sm.checkStates<s0, s1, s3>()));
    EXPECT_FALSE(composite->completed());
}

TEST_F(DsmFixture, test_final_state_rejects_children_and_outgoing_transitions)
{
    _sm.addState<Done, Entry>();
    _sm.addState<NiceMock<s0>>();
    EXPECT_CALL(_sm, onError(_))
        .WillOnce([](std::exception_ptr error) {
            EXPECT_THAT(dsm::what(error), ::testing::HasSubstr("Cannot add a child state to final state"));
        })
        .WillOnce([](std::exception_ptr error) {
            EXPECT_THAT(dsm::what(error), ::testing::HasSubstr("Source state is final"));
        });

    _sm.addState<Done, s1, Entry>();
    _sm.addTransition<Done, e0, s0>();

    EXPECT_EQ(nullptr, _sm.getState<s1>());
    _sm.start();
    EXPECT_TRUE(_sm.completed());
    EXPECT_TRUE(_sm.checkStates<Done>());
}

TEST_F(DsmFixture, test_enclosed_machine_can_transition_to_final_state)
{
    struct Initial : State<Initial, sm>
    {
        TTransitions getTransitions() override
        {
            return {createTransition<e0, Done>()};
        }
    };

    EXPECT_CALL(_sm, getStates()).WillOnce([&]() {
        return TStates{_sm.createState<Initial, Entry>(), _sm.createState<Done>()};
    });

    _sm.setup();
    _sm.start();
    EXPECT_TRUE(_sm.checkStates<Initial>());
    _sm.processEvent(e0{});
    EXPECT_TRUE(_sm.completed());
    EXPECT_TRUE(_sm.checkStates<Done>());
}

TEST_F(DsmFixture, test_sm_visitor)
{
    _sm.addState<NiceMock<s0>, Entry>("s0");
    _sm.addState<s0, NiceMock<s1>, Entry>("s1");
    _sm.addState<s1, NiceMock<s2>, Entry>("s2");

    _sm.start();

    Visitor v{ "s2" };
    _sm.visit(v);

    ASSERT_TRUE(v.found);
    ASSERT_TRUE((v.states == std::vector<std::string>{ "sm", "s0", "s1", "s2" }));
}

TEST_F(DsmFixture, test_posted_transition)
{
    auto _e0 = new e0{};
    auto _cb = [](const e0&) -> bool { return true; };
    auto _tr = new details::Transition<e0>{ _cb };
    details::PostedTransition _ptr1{ _e0, true };
    details::PostedTransition _ptr2{ _tr, true };

    ASSERT_NE(nullptr, _ptr1.m_evt);
    ASSERT_EQ(nullptr, _ptr1.m_transition);
    ASSERT_TRUE(_ptr1.m_deferred);
    ASSERT_EQ(nullptr, _ptr2.m_evt);
    ASSERT_NE(nullptr, _ptr2.m_transition);
    ASSERT_TRUE(_ptr2.m_deferred);

    details::PostedTransition _ptr3{ std::move(_ptr1) };
    details::PostedTransition _ptr4;
    _ptr4 = std::move(_ptr2);

    ASSERT_EQ(nullptr, _ptr1.m_evt);
    ASSERT_EQ(nullptr, _ptr1.m_transition);
    ASSERT_FALSE(_ptr1.m_deferred);
    ASSERT_EQ(nullptr, _ptr2.m_evt);
    ASSERT_EQ(nullptr, _ptr2.m_transition);
    ASSERT_FALSE(_ptr2.m_deferred);

    ASSERT_NE(nullptr, _ptr3.m_evt);
    ASSERT_EQ(nullptr, _ptr3.m_transition);
    ASSERT_TRUE(_ptr3.m_deferred);
    ASSERT_EQ(nullptr, _ptr4.m_evt);
    ASSERT_NE(nullptr, _ptr4.m_transition);
    ASSERT_TRUE(_ptr4.m_deferred);
}

TEST_F(DsmFixture, test_add_transition_from_unknown_src_state)
{
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addTransition<s0, e0, s1>();
}

TEST_F(DsmFixture, test_add_transition_to_unkown_dst_state)
{
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addState<NiceMock<s0>>();
    _sm.addTransition<s0, e0, s1>();
}

TEST_F(DsmFixture, test_add_transition_action_on_unkown_state)
{
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addState<NiceMock<s0>>();
    _sm.addTransition<s0, e1, s1, &s1::onEvent1>();
}

TEST_F(DsmFixture, test_add_transition_action_on_non_ancestor_state)
{
    EXPECT_CALL(_sm, onError(_)).Times(1);
    _sm.addState<NiceMock<s0>>();
    _sm.addState<NiceMock<s1>>();
    _sm.addTransition<s0, e1, s1, &s1::onEvent1>();
}

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

