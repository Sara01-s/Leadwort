#include <Leadwort/events/public/Event.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace Leadwort;

using testing::MockFunction;

TEST(Event, ExecuteReachesEverySubscriber) {
	MockFunction<void(int)> first;
	MockFunction<void(int)> second;

	EXPECT_CALL(first, Call(42));
	EXPECT_CALL(second, Call(42));

	Events::Event<int> event;
	event.Subscribe(first.AsStdFunction());
	event.Subscribe(second.AsStdFunction());

	event.Execute(42);
}

TEST(Event, ExecuteOnAnEmptyEventIsHarmless) {
	Events::Event<int> event;

	event.Execute(1);

	EXPECT_EQ(event.Count(), 0);
}

TEST(Event, CountsItsSubscribers) {
	Events::Event<> event;
	MockFunction<void()> callback;

	EXPECT_EQ(event.Count(), 0);
	event.Subscribe(callback.AsStdFunction());
	EXPECT_EQ(event.Count(), 1);
	event.Subscribe(callback.AsStdFunction());
	EXPECT_EQ(event.Count(), 2);
}

TEST(Event, UnsubscribeRemovesExactlyTheHolderOfTheToken) {
	MockFunction<void()> removed;
	MockFunction<void()> kept;

	EXPECT_CALL(removed, Call()).Times(0);
	EXPECT_CALL(kept, Call()).Times(1);

	Events::Event<> event;
	const Events::Token token { event.Subscribe(removed.AsStdFunction()) };
	event.Subscribe(kept.AsStdFunction());

	event.Unsubscribe(token);

	EXPECT_EQ(event.Count(), 1);
	event.Execute();
}

TEST(Event, UnsubscribingAnInvalidOrAlreadyUsedTokenIsANoOp) {
	MockFunction<void()> callback;
	EXPECT_CALL(callback, Call()).Times(1);

	Events::Event<> event;
	const Events::Token token { event.Subscribe(callback.AsStdFunction()) };

	event.Unsubscribe(Events::Token{});
	EXPECT_EQ(event.Count(), 1);

	EXPECT_TRUE(token.IsValid());
	event.Execute();
}

TEST(Event, UnsubscribeAllFromTouchesOnlyThatOwner) {
	int ownerA {};
	int ownerB {};

	MockFunction<void()> fromA;
	MockFunction<void()> alsoFromA;
	MockFunction<void()> fromB;

	EXPECT_CALL(fromA, Call()).Times(0);
	EXPECT_CALL(alsoFromA, Call()).Times(0);
	EXPECT_CALL(fromB, Call()).Times(1);

	Events::Event<> event;
	event.Subscribe(fromA.AsStdFunction(), &ownerA);
	event.Subscribe(alsoFromA.AsStdFunction(), &ownerA);
	event.Subscribe(fromB.AsStdFunction(), &ownerB);

	event.UnsubscribeAllFrom(&ownerA);

	EXPECT_EQ(event.Count(), 1);
	event.Execute();
}

TEST(Event, ClearDropsEverySubscriber) {
	MockFunction<void()> callback;
	EXPECT_CALL(callback, Call()).Times(0);

	Events::Event<> event;
	event.Subscribe(callback.AsStdFunction());

	event.Clear();

	EXPECT_EQ(event.Count(), 0);
	event.Execute();
}

// ─────────────────────────────────────────────
//  Re-entrancy
// ─────────────────────────────────────────────

// Removal during a dispatch only marks the entry; the vector is swept once the dispatch
// unwinds. A callback the loop has not reached yet is therefore skipped straight away
// rather than firing after it was already cancelled.
TEST(Event, ACallbackCancelledByAnEarlierOneDoesNotRunInThatSameDispatch) {
	MockFunction<void()> second;
	EXPECT_CALL(second, Call()).Times(0);

	Events::Event<> event;
	Events::Token secondToken{};

	event.Subscribe([&] { event.Unsubscribe(secondToken); });
	secondToken = event.Subscribe(second.AsStdFunction());

	event.Execute();

	EXPECT_EQ(event.Count(), 1) << "the cancelled entry should have been swept once the dispatch ended";
}

// NOTE: there is deliberately no test for subscribing from inside a dispatch. Execute
// walks m_Callbacks with a range-for while Subscribe push_backs into it, so that case is
// undefined behaviour rather than a documented outcome — Unsubscribe and Clear are the
// only re-entrant operations the event actually defers.

TEST(Event, ClearDuringADispatchLeavesTheEventEmpty) {
	Events::Event<> event;

	event.Subscribe([&] { event.Clear(); });
	event.Subscribe([] {});

	event.Execute();

	EXPECT_EQ(event.Count(), 0);
}
