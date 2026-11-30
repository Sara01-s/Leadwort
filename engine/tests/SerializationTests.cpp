#include "TestSupport.h"

#include <Leadwort/components/public/Camera.h>
#include <Leadwort/components/public/Transform.h>
#include <Leadwort/core/public/Entity.h>
#include <Leadwort/serialization/SceneSerializer.h>

#include <filesystem>
#include <gtest/gtest.h>

using namespace Leadwort;
using namespace Leadwort::Tests;

// ─────────────────────────────────────────────
//  Transform
// ─────────────────────────────────────────────

TEST(TransformSerialization, RoundTripsThroughJson) {
	Components::Transform original;
	original.SetLocalPosition(Vec3(1.5f, -2.25f, 3.0f));
	original.SetLocalRotation(Quat::FromEuler(20.0f, -35.0f, 10.0f));
	original.SetLocalScale(Vec3(2.0f, 0.5f, 4.0f));

	Json json{};
	original.Serialize(json);

	Components::Transform restored;
	restored.Deserialize(json);

	EXPECT_TRUE(IsNear(restored.GetLocalPosition(), original.GetLocalPosition()));
	EXPECT_TRUE(IsNear(restored.GetLocalRotation(), original.GetLocalRotation()));
	EXPECT_TRUE(IsNear(restored.GetLocalScale(), original.GetLocalScale()));
}

TEST(TransformSerialization, DeserializeIgnoresMalformedInput) {
	Components::Transform transform;
	transform.SetLocalPosition(Vec3(7.0f, 8.0f, 9.0f));

	transform.Deserialize(Json{});
	transform.Deserialize(Json::array());
	transform.Deserialize(Json{ { "position", "not an array" } });

	EXPECT_TRUE(IsNear(transform.GetLocalPosition(), Vec3(7.0f, 8.0f, 9.0f)))
		<< "a malformed field must leave the existing value alone";
}

TEST(TransformSerialization, DeserializeAcceptsAPartialPayload) {
	Components::Transform transform;
	transform.SetLocalScale(Vec3(3.0f, 3.0f, 3.0f));

	Json onlyPosition{};
	onlyPosition["position"] = { 1.0f, 2.0f, 3.0f };
	transform.Deserialize(onlyPosition);

	EXPECT_TRUE(IsNear(transform.GetLocalPosition(), Vec3(1.0f, 2.0f, 3.0f)));
	EXPECT_TRUE(IsNear(transform.GetLocalScale(), Vec3(3.0f, 3.0f, 3.0f))) << "the untouched fields must survive";
}

// ─────────────────────────────────────────────
//  Entity
// ─────────────────────────────────────────────

TEST(EntitySerialization, CarriesNameTagAndLayerMask) {
	Core::Entity original { 7, "Original" };
	original.tag = Core::Tags::MAIN_CAMERA;
	original.layerMask = Utils::Layers::SCENE;

	Json json{};
	original.Serialize(json);

	Core::Entity restored { 99, "Placeholder" };
	restored.Deserialize(json);

	EXPECT_EQ(restored.name, "Original");
	EXPECT_TRUE(restored.CompareTag(Core::Tags::MAIN_CAMERA));
	EXPECT_EQ(restored.layerMask, Utils::Layers::SCENE);
}

TEST(EntitySerialization, AlwaysWritesTheTransformExactlyOnce) {
	Core::Entity entity { 1, "Entity" };
	entity.AddComponent<Components::Camera>();

	Json json{};
	entity.Serialize(json);

	ASSERT_TRUE(json.contains("components"));
	ASSERT_TRUE(json["components"].is_array());

	int transformCount { 0 };
	int cameraCount { 0 };

	for (const auto& component : json["components"]) {
		transformCount += component.value("type", std::string{}) == "Transform" ? 1 : 0;
		cameraCount += component.value("type", std::string{}) == "Camera" ? 1 : 0;
	}

	EXPECT_EQ(transformCount, 1);
	EXPECT_EQ(cameraCount, 1);
}

TEST(EntitySerialization, RebuildsItsComponentsFromTheirTypeNames) {
	Core::Entity original { 1, "Original" };
	original.GetTransform().SetLocalPosition(Vec3(4.0f, 5.0f, 6.0f));
	auto* camera { original.AddComponent<Components::Camera>() };
	camera->Fov = 42.0f;
	camera->FarPlane = 555.0f;
	camera->CullingMask = Utils::Layers::UI;

	Json json{};
	original.Serialize(json);

	Core::Entity restored { 2, "Placeholder" };
	restored.Deserialize(json);

	ASSERT_TRUE(restored.HasComponent<Components::Camera>());
	const auto* restoredCamera { restored.GetComponent<Components::Camera>() };

	EXPECT_FLOAT_EQ(restoredCamera->Fov, 42.0f);
	EXPECT_FLOAT_EQ(restoredCamera->FarPlane, 555.0f);
	EXPECT_EQ(restoredCamera->CullingMask, Utils::Layers::UI);
	EXPECT_TRUE(IsNear(restored.GetTransform().GetLocalPosition(), Vec3(4.0f, 5.0f, 6.0f)));
}

TEST(EntitySerialization, RecordsItsParent) {
	TestScene scene;
	Core::Entity* parent { scene.CreateEntity("Parent") };
	const Core::Entity* child { parent->CreateChild("Child") };

	Json json{};
	child->Serialize(json);

	ASSERT_TRUE(json.contains("parentId"));
	EXPECT_EQ(json["parentId"].get<int>(), static_cast<int>(parent->GetID()));
}

// ─────────────────────────────────────────────
//  Scene
// ─────────────────────────────────────────────

class SceneSerializationTest : public testing::Test {
protected:
	// A small scene with a two-level hierarchy and a transform on every level, so a lost
	// parent link or a dropped transform shows up as a wrong world position.
	void BuildSourceScene() {
		Core::Entity* parent { m_Source.CreateEntity("Parent") };
		parent->GetTransform().SetLocalPosition(Vec3(10.0f, 0.0f, 0.0f));
		parent->tag = Core::Tags::MAIN_CAMERA;

		Core::Entity* child { parent->CreateChild("Child") };
		child->GetTransform().SetLocalPosition(Vec3(0.0f, 5.0f, 0.0f));

		m_Source.CreateEntity("Loner");
	}

	TestScene m_Source{};
	TestScene m_Target{};
};

TEST_F(SceneSerializationTest, RoundTripsEveryEntity) {
	BuildSourceScene();

	Json json{};
	m_Source.Serialize(json);
	m_Target.Deserialize(json);

	EXPECT_EQ(m_Target.GetEntityCount(), m_Source.GetEntityCount());
	EXPECT_TRUE(m_Target.GetNamedRefs().contains("Parent"));
	EXPECT_TRUE(m_Target.GetNamedRefs().contains("Child"));
	EXPECT_TRUE(m_Target.GetNamedRefs().contains("Loner"));
}

TEST_F(SceneSerializationTest, RestoresTheHierarchyAndTheLocalTransforms) {
	BuildSourceScene();

	Json json{};
	m_Source.Serialize(json);
	m_Target.Deserialize(json);

	const Core::Entity* parent { m_Target.GetNamedRefs().at("Parent") };
	const Core::Entity* child { m_Target.GetNamedRefs().at("Child") };

	ASSERT_EQ(child->GetTransform().GetParent(), &parent->GetTransform());
	EXPECT_TRUE(IsNear(child->GetTransform().GetLocalPosition(), Vec3(0.0f, 5.0f, 0.0f)));
	EXPECT_TRUE(IsNear(child->GetTransform().GetWorldPosition(), Vec3(10.0f, 5.0f, 0.0f)))
		<< "the child kept its local transform but lost the parent it hangs from";
}

TEST_F(SceneSerializationTest, EntitiesWithoutAParentLandUnderTheRoot) {
	BuildSourceScene();

	Json json{};
	m_Source.Serialize(json);
	m_Target.Deserialize(json);

	const Core::Entity* loner { m_Target.GetNamedRefs().at("Loner") };

	EXPECT_EQ(loner->GetTransform().GetParent(), &m_Target.GetRootEntity()->GetTransform());
}

TEST_F(SceneSerializationTest, TagsSurviveTheRoundTrip) {
	BuildSourceScene();

	Json json{};
	m_Source.Serialize(json);
	m_Target.Deserialize(json);

	EXPECT_TRUE(m_Target.GetNamedRefs().at("Parent")->CompareTag(Core::Tags::MAIN_CAMERA));
}

TEST_F(SceneSerializationTest, DeserializingRubbishLeavesTheSceneUntouched) {
	m_Target.Deserialize(Json{});
	m_Target.Deserialize(Json{ { "entities", "not an array" } });

	EXPECT_EQ(m_Target.GetEntityCount(), 0u);
}

TEST_F(SceneSerializationTest, SurvivesATripThroughAFileOnDisk) {
	BuildSourceScene();

	const std::filesystem::path path {
		std::filesystem::temp_directory_path() / "leadwort_scene_serialization_test.json"
	};
	std::filesystem::remove(path);

	ASSERT_TRUE(Serialization::SceneSerializer::SaveToFile(m_Source, path));
	ASSERT_TRUE(std::filesystem::exists(path));
	ASSERT_TRUE(Serialization::SceneSerializer::LoadFromFile(m_Target, path));

	EXPECT_EQ(m_Target.GetEntityCount(), m_Source.GetEntityCount());
	EXPECT_TRUE(m_Target.GetNamedRefs().contains("Child"));

	std::filesystem::remove(path);
}

TEST_F(SceneSerializationTest, LoadingAMissingFileFailsInsteadOfThrowing) {
	const std::filesystem::path path {
		std::filesystem::temp_directory_path() / "leadwort_no_such_scene.json"
	};
	std::filesystem::remove(path);

	EXPECT_FALSE(Serialization::SceneSerializer::LoadFromFile(m_Target, path));
	EXPECT_EQ(m_Target.GetEntityCount(), 0u);
}
