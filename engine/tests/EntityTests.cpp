#include "TestSupport.h"

#include <Leadwort/components/behaviours/public/Light.h>
#include <Leadwort/components/public/Camera.h>
#include <Leadwort/components/public/Transform.h>
#include <Leadwort/core/public/Entity.h>
#include <Leadwort/systems/public/BehaviourSystem.h>
#include <Leadwort/systems/public/LightingSystem.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace Leadwort;
using namespace Leadwort::Tests;

using testing::Contains;
using testing::Not;

// ─────────────────────────────────────────────
//  Components on an entity
// ─────────────────────────────────────────────

TEST(Entity, IsBornWithATransformAndNothingElse) {
	const Core::Entity entity { 1, "Entity" };

	EXPECT_TRUE(entity.HasComponent<Components::Transform>());
	EXPECT_EQ(entity.GetAllComponents().size(), 1u);
	EXPECT_EQ(entity.GetComponent<Components::Transform>(), &entity.GetTransform());
}

TEST(Entity, AddComponentReturnsTheInstanceGetComponentFinds) {
	Core::Entity entity { 1, "Entity" };

	auto* camera { entity.AddComponent<Components::Camera>() };

	ASSERT_NE(camera, nullptr);
	EXPECT_EQ(entity.GetComponent<Components::Camera>(), camera);
	EXPECT_TRUE(entity.HasComponent<Components::Camera>());
	EXPECT_EQ(entity.GetAllComponents().size(), 2u);
}

TEST(Entity, GetComponentIsNullForAComponentThatWasNeverAdded) {
	const Core::Entity entity { 1, "Entity" };

	EXPECT_EQ(entity.GetComponent<Components::Camera>(), nullptr);
	EXPECT_FALSE(entity.HasComponent<Components::Camera>());
}

TEST(Entity, RemoveComponentDropsItFromBothLookupAndOwnership) {
	Core::Entity entity { 1, "Entity" };
	entity.AddComponent<Components::Camera>();

	entity.RemoveComponent<Components::Camera>();

	EXPECT_FALSE(entity.HasComponent<Components::Camera>());
	EXPECT_EQ(entity.GetComponent<Components::Camera>(), nullptr);
	EXPECT_EQ(entity.GetAllComponents().size(), 1u) << "the component was left in the owned list";
}

// The inspector's Add Component menu is driven entirely by this predicate: whatever it
// reports as addable must not trip the assert inside AddComponent.
TEST(Entity, CanAddComponentRefusesWhatTheEntityAlreadyCarries) {
	Core::Entity entity { 1, "Entity" };

	EXPECT_FALSE(entity.CanAddComponent<Components::Transform>()) << "every entity is born with a Transform";
	EXPECT_TRUE(entity.CanAddComponent<Components::Camera>());

	entity.AddComponent<Components::Camera>();

	EXPECT_FALSE(entity.CanAddComponent<Components::Camera>());
}

TEST(Entity, CanAddComponentAllowsAgainAfterTheComponentIsRemoved) {
	Core::Entity entity { 1, "Entity" };
	entity.AddComponent<Components::Camera>();

	entity.RemoveComponent<Components::Camera>();

	EXPECT_TRUE(entity.CanAddComponent<Components::Camera>());
}

TEST(Entity, CarriesTheDefaultTagAndLayerMask) {
	const Core::Entity entity { 1, "Entity" };

	EXPECT_TRUE(entity.CompareTag(Core::Tags::DEFAULT));
	EXPECT_EQ(entity.layerMask, Utils::Layers::EVERYTHING);
}

// ─────────────────────────────────────────────
//  Destruction and system registrations
// ─────────────────────────────────────────────

// A Behaviour hands itself to the BehaviourSystem in OnAdded, and a Light travels on to
// the LightingSystem through OnEnable. Destroying the entity has to undo both, or those
// systems keep iterating freed memory on the next frame.
TEST(EntityLifecycle, DestructionUnregistersItsLightFromTheLightingSystem) {
	Components::Behaviours::Light* light { nullptr };

	{
		Core::Entity entity { 1, "Light" };
		light = entity.AddComponent<Components::Behaviours::Light>();

		ASSERT_THAT(Systems::LightingSystem::Get().GetLights(), Contains(light));
	}

	EXPECT_THAT(Systems::LightingSystem::Get().GetLights(), Not(Contains(light)));
}

TEST(EntityLifecycle, RemovingABehaviourUnregistersItWhileTheEntityLivesOn) {
	Core::Entity entity { 1, "Light" };
	auto* light { entity.AddComponent<Components::Behaviours::Light>() };

	ASSERT_THAT(Systems::LightingSystem::Get().GetLights(), Contains(light));

	entity.RemoveComponent<Components::Behaviours::Light>();

	EXPECT_THAT(Systems::LightingSystem::Get().GetLights(), Not(Contains(light)));
}

// ─────────────────────────────────────────────
//  CreateChild
// ─────────────────────────────────────────────

class EntityHierarchyTest : public testing::Test {
protected:
	TestScene m_Scene{};
};

// Regression: CreateChild used to parent through AddChild, which preserves the child's
// world transform. A fresh entity's world transform is the identity, so the "preserved"
// result was inverse(parentWorld) baked into the child's local transform — every child
// landed on the world origin instead of on its parent.
TEST_F(EntityHierarchyTest, CreateChildStartsAtItsParentsOrigin) {
	Core::Entity* parent { m_Scene.CreateEntity("Parent") };
	parent->GetTransform().SetLocalPosition(Vec3(10.0f, 5.0f, -2.0f));
	parent->GetTransform().SetLocalRotation(Quat::FromAngleAxis(90.0f, Vec3::Up()));
	parent->GetTransform().SetLocalScale(Vec3(2.0f, 2.0f, 2.0f));

	const Core::Entity* child { parent->CreateChild("Child") };

	EXPECT_TRUE(IsNear(child->GetTransform().GetLocalPosition(), Vec3::Zero()));
	EXPECT_TRUE(IsNear(child->GetTransform().GetLocalScale(), Vec3::One()));
	EXPECT_TRUE(IsNear(child->GetTransform().GetLocalRotation(), Quat::Identity()));

	EXPECT_TRUE(IsNear(child->GetTransform().GetWorldPosition(), Vec3(10.0f, 5.0f, -2.0f)));
	EXPECT_TRUE(IsNear(child->GetTransform().GetWorldScale(), Vec3(2.0f, 2.0f, 2.0f)));
}

TEST_F(EntityHierarchyTest, CreateChildLinksBothSidesOfTheHierarchy) {
	Core::Entity* parent { m_Scene.CreateEntity("Parent") };

	const Core::Entity* child { parent->CreateChild("Child") };

	EXPECT_EQ(child->GetTransform().GetParent(), &parent->GetTransform());
	ASSERT_EQ(parent->GetTransform().GetChildren().size(), 1u);
	EXPECT_EQ(parent->GetTransform().GetChildren()[0], &child->GetTransform());
}

TEST_F(EntityHierarchyTest, CreateChildRunsTheInitialiserOnTheNewEntity) {
	Core::Entity* parent { m_Scene.CreateEntity("Parent") };

	const Core::Entity* child { parent->CreateChild("Child", [](Core::Entity& created) {
		created.tag = "Custom";
		created.GetTransform().SetLocalPosition(Vec3(0.0f, 1.0f, 0.0f));
	}) };

	EXPECT_TRUE(child->CompareTag("Custom"));
	EXPECT_TRUE(IsNear(child->GetTransform().GetLocalPosition(), Vec3(0.0f, 1.0f, 0.0f)));
}

TEST_F(EntityHierarchyTest, ChildrenNestArbitrarilyDeepAndCompose) {
	Core::Entity* root { m_Scene.CreateEntity("Root") };
	root->GetTransform().SetLocalPosition(Vec3(1.0f, 0.0f, 0.0f));

	Core::Entity* middle { root->CreateChild("Middle") };
	middle->GetTransform().SetLocalPosition(Vec3(0.0f, 2.0f, 0.0f));

	Core::Entity* leaf { middle->CreateChild("Leaf") };
	leaf->GetTransform().SetLocalPosition(Vec3(0.0f, 0.0f, 3.0f));

	EXPECT_TRUE(IsNear(leaf->GetTransform().GetWorldPosition(), Vec3(1.0f, 2.0f, 3.0f)));
}
