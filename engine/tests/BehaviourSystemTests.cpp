#include <Leadwort/components/behaviours/public/Behaviour.h>
#include <Leadwort/core/public/Entity.h>
#include <Leadwort/systems/public/BehaviourSystem.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace Leadwort;

using testing::InSequence;
using testing::NiceMock;

namespace {

	// OnAdded and OnRemoved are final on Behaviour — they are the hooks that talk to the
	// system — so the mock stands in for everything the system is allowed to call back.
	class MockBehaviour : public Components::Behaviours::Behaviour {
	public:
		MOCK_METHOD(void, Start, (), (override));
		MOCK_METHOD(void, Update, (), (override));
		MOCK_METHOD(void, FixedUpdate, (), (override));
		MOCK_METHOD(void, OnEnable, (), (override));
		MOCK_METHOD(void, OnDisable, (), (override));
	};

	class BehaviourSystemTest : public testing::Test {
	protected:
		void SetUp() override { m_System.Clear(); }

		Systems::BehaviourSystem& m_System { Systems::BehaviourSystem::Get() };
	};

} // namespace

TEST_F(BehaviourSystemTest, RegisterStartsThenEnablesTheBehaviour) {
	MockBehaviour behaviour;
	{
		InSequence sequence;
		EXPECT_CALL(behaviour, Start());
		EXPECT_CALL(behaviour, OnEnable());
		EXPECT_CALL(behaviour, OnDisable());
	}

	m_System.Register(&behaviour);
	m_System.Clear();
}

TEST_F(BehaviourSystemTest, UpdateTicksEveryRegisteredBehaviour) {
	NiceMock<MockBehaviour> first;
	NiceMock<MockBehaviour> second;

	EXPECT_CALL(first, Update()).Times(2);
	EXPECT_CALL(second, Update()).Times(2);

	m_System.Register(&first);
	m_System.Register(&second);
	m_System.Update();
	m_System.Update();
	m_System.Clear();
}

TEST_F(BehaviourSystemTest, FixedUpdateIsSeparateFromUpdate) {
	NiceMock<MockBehaviour> behaviour;

	EXPECT_CALL(behaviour, Update()).Times(1);
	EXPECT_CALL(behaviour, FixedUpdate()).Times(1);

	m_System.Register(&behaviour);
	m_System.Update();
	m_System.FixedUpdate();
	m_System.Clear();
}

TEST_F(BehaviourSystemTest, UnregisteredBehavioursStopBeingTicked) {
	NiceMock<MockBehaviour> behaviour;

	EXPECT_CALL(behaviour, Update()).Times(1);

	m_System.Register(&behaviour);
	m_System.Update();
	m_System.Unregister(&behaviour);
	m_System.Update();
}

TEST_F(BehaviourSystemTest, DisableStopsTheTicksAndEnableResumesThem) {
	NiceMock<MockBehaviour> behaviour;

	EXPECT_CALL(behaviour, Update()).Times(2);

	m_System.Register(&behaviour);
	m_System.Update();

	m_System.Disable(&behaviour);
	m_System.Update();
	m_System.Update();

	m_System.Enable(&behaviour);
	m_System.Update();
	m_System.Clear();
}

TEST_F(BehaviourSystemTest, DisableAndEnableFireTheLifecycleHooks) {
	NiceMock<MockBehaviour> behaviour;
	m_System.Register(&behaviour);

	{
		InSequence sequence;
		EXPECT_CALL(behaviour, OnDisable());
		EXPECT_CALL(behaviour, OnEnable());
		EXPECT_CALL(behaviour, OnDisable());  // unregistering disables on the way out
	}

	m_System.Disable(&behaviour);
	m_System.Enable(&behaviour);
	m_System.Unregister(&behaviour);
}

// ─────────────────────────────────────────────
//  Mutation from inside a tick
// ─────────────────────────────────────────────

// The tick loop walks m_ActiveBehaviours by reference. A behaviour that spawns another one
// mid-frame must not push into that vector while it is being iterated, so the newcomer is
// held back until the loop is over — and only starts running on the next frame.
TEST_F(BehaviourSystemTest, RegisteringFromInsideATickIsDeferredToTheNextOne) {
	NiceMock<MockBehaviour> ticking;
	NiceMock<MockBehaviour> latecomer;

	int latecomerTicks { 0 };
	int latecomerStarts { 0 };

	ON_CALL(latecomer, Update()).WillByDefault([&] { ++latecomerTicks; });
	ON_CALL(latecomer, Start()).WillByDefault([&] { ++latecomerStarts; });

	bool registered { false };
	ON_CALL(ticking, Update()).WillByDefault([&] {
		if (!registered) {
			registered = true;
			m_System.Register(&latecomer);
		}
	});

	m_System.Register(&ticking);

	m_System.Update();
	EXPECT_EQ(latecomerTicks, 0) << "a behaviour added mid-tick must not run in that same tick";
	EXPECT_EQ(latecomerStarts, 1) << "but it should have been started once the tick finished";

	m_System.Update();
	EXPECT_EQ(latecomerTicks, 1);

	m_System.Clear();
}

// The mirror case: a behaviour that removes itself (or a neighbour) while the loop is
// running must not invalidate the iterator underneath it.
TEST_F(BehaviourSystemTest, UnregisteringFromInsideATickIsDeferredUntilTheTickEnds) {
	NiceMock<MockBehaviour> suicidal;
	NiceMock<MockBehaviour> bystander;

	int suicidalTicks { 0 };
	int bystanderTicks { 0 };

	ON_CALL(bystander, Update()).WillByDefault([&] { ++bystanderTicks; });
	ON_CALL(suicidal, Update()).WillByDefault([&] {
		++suicidalTicks;
		m_System.Unregister(&suicidal);
	});

	m_System.Register(&suicidal);
	m_System.Register(&bystander);

	m_System.Update();
	m_System.Update();

	EXPECT_EQ(suicidalTicks, 1) << "the behaviour removed itself, so it should have ticked only once";
	EXPECT_EQ(bystanderTicks, 2) << "removing one behaviour must not disturb the rest of the loop";

	m_System.Clear();
}

TEST_F(BehaviourSystemTest, ClearDisablesEverythingItWasHolding) {
	NiceMock<MockBehaviour> first;
	NiceMock<MockBehaviour> second;

	EXPECT_CALL(first, OnDisable()).Times(1);
	EXPECT_CALL(second, OnDisable()).Times(1);

	m_System.Register(&first);
	m_System.Register(&second);
	m_System.Clear();

	m_System.Update();
}

// ─────────────────────────────────────────────
//  Enabled flag on the Behaviour itself
// ─────────────────────────────────────────────

TEST(Behaviour, StartsEnabled) {
	NiceMock<MockBehaviour> behaviour;

	EXPECT_TRUE(behaviour.IsEnabled());
}

TEST(Behaviour, SetEnabledOnlyFiresTheHookOnAnActualChange) {
	NiceMock<MockBehaviour> behaviour;

	EXPECT_CALL(behaviour, OnDisable()).Times(1);
	EXPECT_CALL(behaviour, OnEnable()).Times(1);

	behaviour.SetEnabled(true);   // already enabled, no hook
	behaviour.SetEnabled(false);  // OnDisable
	behaviour.SetEnabled(false);  // no change, no hook
	behaviour.SetEnabled(true);   // OnEnable

	EXPECT_TRUE(behaviour.IsEnabled());
}
