#include "TestSupport.h"

#include <Leadwort/components/behaviours/public/Light.h>
#include <Leadwort/components/public/Transform.h>
#include <Leadwort/core/public/Entity.h>
#include <Leadwort/systems/public/LightingSystem.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace Leadwort;
using namespace Leadwort::Tests;

using testing::Contains;
using testing::Not;

class SceneTest : public testing::Test {
protected:
	TestScene m_Scene{};
};

// ─────────────────────────────────────────────
//  Creation
// ─────────────────────────────────────────────

TEST_F(SceneTest, StartsEmptyButForItsRoot) {
	EXPECT_EQ(m_Scene.GetEntityCount(), 0u);
	ASSERT_NE(m_Scene.GetRootEntity(), nullptr);
	EXPECT_EQ(m_Scene.GetRootEntity()->GetID(), Core::Entity::ROOT_ENTITY_ID);
}

TEST_F(SceneTest, CreateEntityParentsItToTheRoot) {
	const Core::Entity* entity { m_Scene.CreateEntity("Entity") };

	EXPECT_EQ(m_Scene.GetEntityCount(), 1u);
	EXPECT_EQ(entity->GetTransform().GetParent(), &m_Scene.GetRootEntity()->GetTransform());
	EXPECT_EQ(entity->scene, &m_Scene);
}

TEST_F(SceneTest, CreateEntityHandsOutDistinctIds) {
	const Core::Entity* first  { m_Scene.CreateEntity("First") };
	const Core::Entity* second { m_Scene.CreateEntity("Second") };

	EXPECT_NE(first->GetID(), second->GetID());
	EXPECT_NE(first->GetID(), Core::Entity::ROOT_ENTITY_ID);
	EXPECT_NE(second->GetID(), Core::Entity::ROOT_ENTITY_ID);
}

TEST_F(SceneTest, GetEntityFindsWhatWasCreated) {
	const Core::Entity* entity { m_Scene.CreateEntity("Entity") };

	EXPECT_EQ(m_Scene.GetEntity(entity->GetID()), entity);
}

// The editor holds ids across frames and can outlive the entity behind one, so a miss is
// a normal state to report, not an exception to throw.
TEST_F(SceneTest, GetEntityIsNullForAnUnknownId) {
	EXPECT_EQ(m_Scene.GetEntity(4242u), nullptr);
}

TEST_F(SceneTest, ANamedEntityIsReachableThroughTheNamedRefs) {
	const Core::Entity* entity { m_Scene.CreateEntity("Player") };

	ASSERT_TRUE(m_Scene.GetNamedRefs().contains("Player"));
	EXPECT_EQ(m_Scene.GetNamedRefs().at("Player"), entity);
}

TEST_F(SceneTest, TheDefaultNameIsNotWorthANamedRef) {
	m_Scene.CreateEntity();

	EXPECT_TRUE(m_Scene.GetNamedRefs().empty());
}

TEST_F(SceneTest, FindEntityByTagLocatesATaggedEntity) {
	Core::Entity* entity { m_Scene.CreateEntity("Camera") };
	entity->tag = Core::Tags::MAIN_CAMERA;

	EXPECT_EQ(entity->FindEntityByTag(Core::Tags::MAIN_CAMERA), entity);
	EXPECT_EQ(entity->FindEntityByTag("NoSuchTag"), nullptr);
}

// ─────────────────────────────────────────────
//  Destruction
// ─────────────────────────────────────────────

TEST_F(SceneTest, DestroyEntityRemovesItFromTheScene) {
	const Leadwort::EntityID id { m_Scene.CreateEntity("Entity")->GetID() };

	m_Scene.DestroyEntity(id);

	EXPECT_EQ(m_Scene.GetEntity(id), nullptr);
	EXPECT_EQ(m_Scene.GetEntityCount(), 0u);
}

TEST_F(SceneTest, DestroyEntityTakesTheWholeSubtreeWithIt) {
	Core::Entity* parent { m_Scene.CreateEntity("Parent") };
	Core::Entity* child { parent->CreateChild("Child") };
	const Core::Entity* grandChild { child->CreateChild("GrandChild") };

	const Leadwort::EntityID parentId { parent->GetID() };
	const Leadwort::EntityID childId { child->GetID() };
	const Leadwort::EntityID grandChildId { grandChild->GetID() };

	m_Scene.DestroyEntity(parentId);

	EXPECT_EQ(m_Scene.GetEntity(parentId), nullptr);
	EXPECT_EQ(m_Scene.GetEntity(childId), nullptr);
	EXPECT_EQ(m_Scene.GetEntity(grandChildId), nullptr);
	EXPECT_EQ(m_Scene.GetEntityCount(), 0u);
}

TEST_F(SceneTest, DestroyEntityLeavesItsSiblingsAlone) {
	Core::Entity* parent { m_Scene.CreateEntity("Parent") };
	Core::Entity* doomed { parent->CreateChild("Doomed") };
	const Core::Entity* survivor { parent->CreateChild("Survivor") };

	m_Scene.DestroyEntity(doomed->GetID());

	ASSERT_EQ(parent->GetTransform().GetChildren().size(), 1u);
	EXPECT_EQ(parent->GetTransform().GetChildren()[0], &survivor->GetTransform());
	EXPECT_EQ(m_Scene.GetEntityCount(), 2u);
}

TEST_F(SceneTest, DestroyEntityDropsItsNamedRef) {
	const Core::Entity* entity { m_Scene.CreateEntity("Player") };
	ASSERT_TRUE(m_Scene.GetNamedRefs().contains("Player"));

	m_Scene.DestroyEntity(entity->GetID());

	EXPECT_FALSE(m_Scene.GetNamedRefs().contains("Player"));
}

// Two entities may share a name; the second one owns the named ref from then on, and
// destroying the first must not steal it back.
TEST_F(SceneTest, DestroyEntityKeepsANamedRefAnotherEntityHasTakenOver) {
	const Core::Entity* first { m_Scene.CreateEntity("Shared") };
	const Core::Entity* second { m_Scene.CreateEntity("Shared") };
	ASSERT_EQ(m_Scene.GetNamedRefs().at("Shared"), second);

	m_Scene.DestroyEntity(first->GetID());

	ASSERT_TRUE(m_Scene.GetNamedRefs().contains("Shared"));
	EXPECT_EQ(m_Scene.GetNamedRefs().at("Shared"), second);
}

TEST_F(SceneTest, DestroyEntityIgnoresAnIdThatIsAlreadyGone) {
	const Leadwort::EntityID id { m_Scene.CreateEntity("Entity")->GetID() };
	m_Scene.DestroyEntity(id);

	m_Scene.DestroyEntity(id);
	m_Scene.DestroyEntity(9999u);

	EXPECT_EQ(m_Scene.GetEntityCount(), 0u);
}

TEST_F(SceneTest, TheRootIsNotTheUsersToDestroy) {
	m_Scene.DestroyEntity(Core::Entity::ROOT_ENTITY_ID);

	EXPECT_NE(m_Scene.GetRootEntity(), nullptr);
}

// Deleting through the editor has to unwind the same registrations a scene teardown does.
TEST_F(SceneTest, DestroyEntityUnregistersTheLightsInTheSubtree) {
	Core::Entity* parent { m_Scene.CreateEntity("Parent") };
	Core::Entity* child { parent->CreateChild("Lamp") };
	auto* light { child->AddComponent<Components::Behaviours::Light>() };

	ASSERT_THAT(Systems::LightingSystem::Get().GetLights(), Contains(light));

	m_Scene.DestroyEntity(parent->GetID());

	EXPECT_THAT(Systems::LightingSystem::Get().GetLights(), Not(Contains(light)));
}
