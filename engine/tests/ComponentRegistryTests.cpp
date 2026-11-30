#include "TestSupport.h"

// Registration happens through a static object declared by LW_REGISTER_COMPONENT inside
// each component header, so a type is only in the registry if its header reached some
// translation unit. Including them all here is what makes the list below meaningful.
#include <Leadwort/components/ComponentRegistry.h>
#include <Leadwort/components/behaviours/public/FirstPersonController.h>
#include <Leadwort/components/behaviours/public/Light.h>
#include <Leadwort/components/public/Camera.h>
#include <Leadwort/components/public/MeshRenderer.h>
#include <Leadwort/components/public/Transform.h>
#include <Leadwort/core/public/Entity.h>

#include <algorithm>
#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace Leadwort;

using testing::IsSupersetOf;

TEST(ComponentRegistry, ListsEveryReflectedComponentType) {
	const auto names { Components::ComponentRegistry::Get().GetRegisteredTypeNames() };

	EXPECT_THAT(names, IsSupersetOf({
		std::string("Camera"),
		std::string("FirstPersonController"),
		std::string("Light"),
		std::string("MeshRenderer"),
		std::string("Transform")
	}));
}

// The Add Component menu rebuilds itself every frame from this list; an unordered_map's
// iteration order would make the entries jump around under the cursor.
TEST(ComponentRegistry, ReturnsTheTypeNamesInAStableOrder) {
	const auto names { Components::ComponentRegistry::Get().GetRegisteredTypeNames() };

	EXPECT_TRUE(std::ranges::is_sorted(names));
	EXPECT_EQ(names, Components::ComponentRegistry::Get().GetRegisteredTypeNames());
}

TEST(ComponentRegistry, CreateComponentAddsTheComponentNamedByTheString) {
	Core::Entity entity { 1, "Entity" };

	const Components::Component* created { Components::ComponentRegistry::Get().CreateComponent("Camera", entity) };

	ASSERT_NE(created, nullptr);
	EXPECT_EQ(created->GetTypeName(), "Camera");
	EXPECT_EQ(entity.GetComponent<Components::Camera>(), created);
}

TEST(ComponentRegistry, CreateComponentIsNullForATypeItDoesNotKnow) {
	Core::Entity entity { 1, "Entity" };

	EXPECT_EQ(Components::ComponentRegistry::Get().CreateComponent("NotAComponent", entity), nullptr);
	EXPECT_EQ(entity.GetAllComponents().size(), 1u) << "a failed lookup must not touch the entity";
}

TEST(ComponentRegistry, CanAddComponentMirrorsWhatCreateComponentWillAccept) {
	Core::Entity entity { 1, "Entity" };
	auto& registry { Components::ComponentRegistry::Get() };

	EXPECT_FALSE(registry.CanAddComponent("Transform", entity)) << "the entity is born with one";
	EXPECT_FALSE(registry.CanAddComponent("NotAComponent", entity));
	ASSERT_TRUE(registry.CanAddComponent("Camera", entity));

	registry.CreateComponent("Camera", entity);

	EXPECT_FALSE(registry.CanAddComponent("Camera", entity));
}

// Whatever the menu offers has to be addable: nothing it lists may reach the assert
// inside AddComponent, and the type name that comes back has to match the entry that was
// clicked. MeshRenderer is left out because its default mesh is a GL-backed primitive,
// which there is no context for in a headless test.
TEST(ComponentRegistry, EveryTypeItOffersCanActuallyBeAdded) {
	auto& registry { Components::ComponentRegistry::Get() };
	Core::Entity entity { 1, "Entity" };

	for (const auto& typeName : registry.GetRegisteredTypeNames()) {
		if (typeName == "MeshRenderer" || !registry.CanAddComponent(typeName, entity)) {
			continue;
		}

		const Components::Component* created { registry.CreateComponent(typeName, entity) };

		ASSERT_NE(created, nullptr) << "offered but not creatable: " << typeName;
		EXPECT_EQ(created->GetTypeName(), typeName);
		EXPECT_FALSE(registry.CanAddComponent(typeName, entity)) << "still offered after being added: " << typeName;
	}
}
