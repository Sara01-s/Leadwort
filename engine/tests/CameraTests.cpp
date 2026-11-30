#include "TestSupport.h"

#include <Leadwort/components/public/Camera.h>
#include <Leadwort/components/public/Transform.h>
#include <Leadwort/core/public/Entity.h>
#include <Leadwort/rendering/public/CoordinateSystem.h>

#include <gtest/gtest.h>

using namespace Leadwort;
using namespace Leadwort::Tests;

class CameraTest : public testing::Test {
protected:
	void SetUp() override {
		m_CameraEntity = m_Scene.CreateEntity("Camera");
		m_Camera = m_CameraEntity->AddComponent<Components::Camera>();
		m_Camera->Aspect = 1.0f;
	}

	TestScene m_Scene{};
	Core::Entity* m_CameraEntity { nullptr };
	Components::Camera* m_Camera { nullptr };
};

// ─────────────────────────────────────────────
//  Culling mask
// ─────────────────────────────────────────────

TEST_F(CameraTest, ShouldRenderFollowsTheLayerMask) {
	Core::Entity* subject { m_Scene.CreateEntity("Subject") };
	subject->layerMask = Utils::Layers::SCENE;

	m_Camera->CullingMask = Utils::Layers::EVERYTHING;
	EXPECT_TRUE(m_Camera->ShouldRender(*subject));

	m_Camera->CullingMask = Utils::Layers::EVERYTHING & ~Utils::Layers::SCENE;
	EXPECT_FALSE(m_Camera->ShouldRender(*subject)) << "the scene-only gizmo layer must stay out of the game view";

	m_Camera->CullingMask = Utils::Layers::SCENE | Utils::Layers::UI;
	EXPECT_TRUE(m_Camera->ShouldRender(*subject));

	m_Camera->CullingMask = Utils::Layers::NONE;
	EXPECT_FALSE(m_Camera->ShouldRender(*subject));
}

TEST_F(CameraTest, AnEntityOnEveryLayerIsAlwaysRendered) {
	const Core::Entity* subject { m_Scene.CreateEntity("Subject") };

	m_Camera->CullingMask = Utils::Layers::UI;

	EXPECT_TRUE(m_Camera->ShouldRender(*subject)) << "the default layer mask is EVERYTHING";
}

// ─────────────────────────────────────────────
//  View and projection
// ─────────────────────────────────────────────

TEST_F(CameraTest, WorldToCameraSpacePutsWhatIsAheadAtNegativeZ) {
	const Vec3 ahead { m_Camera->WorldToCameraSpace(Vec3(0.0f, 0.0f, 10.0f)) };
	const Vec3 behind { m_Camera->WorldToCameraSpace(Vec3(0.0f, 0.0f, -10.0f)) };

	EXPECT_NEAR(ahead.z, -10.0f, 1e-4f) << "linear depth is read as -z, so what is in front has to be negative";
	EXPECT_NEAR(behind.z, 10.0f, 1e-4f);
	EXPECT_NEAR(ahead.x, 0.0f, 1e-4f);
	EXPECT_NEAR(ahead.y, 0.0f, 1e-4f);
}

TEST_F(CameraTest, MovingTheCameraMovesWhatItSees) {
	const float before { m_Camera->WorldToCameraSpace(Vec3(0.0f, 0.0f, 10.0f)).z };

	m_CameraEntity->GetTransform().SetLocalPosition(Vec3(0.0f, 0.0f, 5.0f));

	const float after { m_Camera->WorldToCameraSpace(Vec3(0.0f, 0.0f, 10.0f)).z };

	EXPECT_GT(after, before) << "stepping towards a point should shorten its depth";
	EXPECT_NEAR(after, -5.0f, 1e-4f);
}

TEST_F(CameraTest, ProjectionKeepsAPointAheadInsideTheNdcCube) {
	const Vec4 clip { m_Camera->GetProjectionMatrix() * m_Camera->GetViewMatrix() * Vec4(0.0f, 0.0f, 10.0f, 1.0f) };
	const Vec3 ndc { clip.XYZ() / clip.w };

	EXPECT_NEAR(ndc.x, 0.0f, 1e-4f);
	EXPECT_NEAR(ndc.y, 0.0f, 1e-4f);
	EXPECT_GT(ndc.z, -1.0f);
	EXPECT_LT(ndc.z, 1.0f);
}

TEST_F(CameraTest, AWiderViewportSquashesTheHorizontalSpread) {
	m_Camera->Aspect = 1.0f;
	const Mat4 square { m_Camera->GetProjectionMatrix() };

	m_Camera->Aspect = 2.0f;
	const Mat4 wide { m_Camera->GetProjectionMatrix() };

	constexpr Vec4 offCentre(1.0f, 0.0f, -5.0f, 1.0f);
	const Vec4 squareClip { square * offCentre };
	const Vec4 wideClip { wide * offCentre };

	EXPECT_NEAR(squareClip.x / squareClip.w, (wideClip.x / wideClip.w) * 2.0f, 1e-4f);
}

TEST_F(CameraTest, TheNearAndFarPlanesMapToTheEdgesOfClipSpace) {
	m_Camera->NearPlane = 1.0f;
	m_Camera->FarPlane = 100.0f;

	const Mat4 viewProjection { m_Camera->GetProjectionMatrix() * m_Camera->GetViewMatrix() };

	const Vec4 atNear { viewProjection * Vec4(0.0f, 0.0f, 1.0f, 1.0f) };
	const Vec4 atFar { viewProjection * Vec4(0.0f, 0.0f, 100.0f, 1.0f) };

	EXPECT_NEAR(atNear.z / atNear.w, -1.0f, 1e-3f);
	EXPECT_NEAR(atFar.z / atFar.w, 1.0f, 1e-3f);
}

// ─────────────────────────────────────────────
//  Picking
// ─────────────────────────────────────────────

TEST_F(CameraTest, ARayThroughTheCentreOfTheScreenRunsStraightAhead) {
	const Ray ray { m_Camera->ScreenPointToRay(Vec2(0.5f, 0.5f)) };

	EXPECT_TRUE(IsNear(ray.direction, m_CameraEntity->GetTransform().GetForward(), 1e-3f));
	EXPECT_NEAR(ray.direction.Length(), 1.0f, 1e-4f);
}

TEST_F(CameraTest, TheRayStartsOnTheNearPlane) {
	m_Camera->NearPlane = 0.5f;

	const Ray ray { m_Camera->ScreenPointToRay(Vec2(0.5f, 0.5f)) };

	EXPECT_TRUE(IsNear(ray.origin, Vec3(0.0f, 0.0f, 0.5f), 1e-3f));
}

TEST_F(CameraTest, ScreenCoordinatesLeanTheRayTheRightWay) {
	const Ray right { m_Camera->ScreenPointToRay(Vec2(0.9f, 0.5f)) };
	const Ray left { m_Camera->ScreenPointToRay(Vec2(0.1f, 0.5f)) };
	const Ray top { m_Camera->ScreenPointToRay(Vec2(0.5f, 0.1f)) };
	const Ray bottom { m_Camera->ScreenPointToRay(Vec2(0.5f, 0.9f)) };

	EXPECT_GT(right.direction.x, 0.0f);
	EXPECT_LT(left.direction.x, 0.0f);
	EXPECT_GT(top.direction.y, 0.0f) << "screen y grows downwards, so the top of the screen looks up";
	EXPECT_LT(bottom.direction.y, 0.0f);
}

TEST_F(CameraTest, TheRayFollowsTheCameraWhenItTurns) {
	m_CameraEntity->GetTransform().SetLocalRotation(Quat::FromAngleAxis(90.0f, Vec3::Up()));

	const Ray ray { m_Camera->ScreenPointToRay(Vec2(0.5f, 0.5f)) };

	EXPECT_TRUE(IsNear(ray.direction, m_CameraEntity->GetTransform().GetForward(), 1e-3f));
}

// A center-screen ray has to hit a box sitting straight in front of the camera; this is
// exactly what viewport picking leans on.
TEST_F(CameraTest, ACentreRayHitsABoxDirectlyAhead) {
	AABB box{};
	box.Expand(Vec3(-1.0f, -1.0f, 9.0f));
	box.Expand(Vec3(1.0f, 1.0f, 11.0f));

	const Ray ray { m_Camera->ScreenPointToRay(Vec2(0.5f, 0.5f)) };
	const auto hit { ray.IntersectsAABB(box) };

	ASSERT_TRUE(hit.has_value());
	EXPECT_NEAR(*hit, 9.0f - m_Camera->NearPlane, 1e-2f);
}

TEST_F(CameraTest, ARayAimedAwayMissesTheBoxBehindTheCamera) {
	AABB box{};
	box.Expand(Vec3(-1.0f, -1.0f, -11.0f));
	box.Expand(Vec3(1.0f, 1.0f, -9.0f));

	const Ray ray { m_Camera->ScreenPointToRay(Vec2(0.5f, 0.5f)) };

	EXPECT_FALSE(ray.IntersectsAABB(box).has_value());
}

// ─────────────────────────────────────────────
//  Lifecycle
// ─────────────────────────────────────────────

// CameraSystem only ever resolves a camera through SceneSystem::GetCurrentScene(), and
// loading a scene into that singleton runs Input::Clear(), which asserts on an
// uninitialised GLFW window. So the cache invalidation in Camera::OnRemoved cannot be
// observed headless; what is testable here is that tearing the entity down stays clean.
TEST_F(CameraTest, DestroyingTheCameraEntityTakesTheComponentWithIt) {
	const Leadwort::EntityID id { m_CameraEntity->GetID() };

	m_Scene.DestroyEntity(id);
	m_CameraEntity = nullptr;
	m_Camera = nullptr;

	EXPECT_EQ(m_Scene.GetEntity(id), nullptr);
	EXPECT_EQ(m_Scene.GetEntityCount(), 0u);
}

// ─────────────────────────────────────────────
//  Gizmo camera basis
// ─────────────────────────────────────────────

// CalculateViewMatrix carries the left-to-right-handed flip, which leaves its basis
// mirrored. ImGuizmo reads that basis to work out which half of a rotation ring faces the
// viewer and needs an unmirrored one.
TEST_F(CameraTest, TheGizmoViewMatrixIsNotMirroredWhereasTheRenderOneIs) {
	const Mat4 view { m_Camera->GetViewMatrix() };

	EXPECT_LT(view.Determinant(), 0.0f);
	EXPECT_GT(Rendering::CoordinateSystem::GizmoViewMatrix(view).Determinant(), 0.0f);
}

// The correction only borrows a mirror from the view and gives it straight back to the
// projection. If the two ever stopped cancelling, the gizmo would drift off its entity.
TEST_F(CameraTest, TheGizmoViewAndProjectionCancelInClipSpace) {
	m_CameraEntity->GetTransform().SetLocalPosition(Vec3(2.0f, 1.0f, -6.0f));
	m_CameraEntity->GetTransform().SetLocalRotation(Quat::FromEuler(5.0f, -15.0f, 0.0f));

	const Mat4 model { Mat4::TRS(Vec3(1.0f, 0.5f, 2.0f), Quat::FromEuler(20.0f, 35.0f, 10.0f), Vec3(1.5f, 1.5f, 1.5f)) };
	const Mat4 view { m_Camera->GetViewMatrix() };
	const Mat4 projection { m_Camera->GetProjectionMatrix() };

	const Mat4 gizmoView { Rendering::CoordinateSystem::GizmoViewMatrix(view) };
	const Mat4 gizmoProjection { Rendering::CoordinateSystem::GizmoProjectionMatrix(projection) };

	for (const Vec3& localPoint : { Vec3(0.0f, 0.0f, 0.0f), Vec3(1.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f), Vec3(0.0f, 0.0f, 1.0f) }) {
		const Vec4 point { localPoint.x, localPoint.y, localPoint.z, 1.0f };

		Vec4 rendered { projection * (view * (model * point)) };
		Vec4 gizmo { gizmoProjection * (gizmoView * (model * point)) };

		ASSERT_GT(Abs(rendered.w), 1e-4f);
		rendered /= rendered.w;
		gizmo /= gizmo.w;

		EXPECT_TRUE(IsNear(gizmo.ToVec3(), rendered.ToVec3()));
	}
}

// The property ImGuizmo depends on: the third column of the camera basis points back at
// the viewer, and the basis is unmirrored so the gizmo trusts it as it stands.
TEST_F(CameraTest, TheGizmoCameraBasisPointsBackAtTheViewer) {
	m_CameraEntity->GetTransform().SetLocalPosition(Vec3(0.0f, 0.0f, -5.0f));

	const Mat4 cameraBasis { Inverse(Rendering::CoordinateSystem::GizmoViewMatrix(m_Camera->GetViewMatrix())) };

	// The subject sits at the world origin, straight ahead of the camera.
	const Vec3 towardCamera { cameraBasis.GetColumn(2).ToVec3() };
	const Vec3 subjectToCamera { cameraBasis.GetTranslation().Normalized() };

	EXPECT_GT(cameraBasis.Determinant(), 0.0f);
	EXPECT_NEAR(Dot(towardCamera, subjectToCamera), 1.0f, 1e-4f);
	EXPECT_TRUE(IsNear(cameraBasis.GetTranslation(), Vec3(0.0f, 0.0f, -5.0f)))
		<< "the eye has to stay where the camera actually is";
}

// ImGuizmo sniffs both the handedness of the projection and whether its depth is reversed
// out of the third column, so the correction has to leave that column alone.
TEST_F(CameraTest, TheGizmoProjectionKeepsItsDepthColumn) {
	const Mat4 projection { m_Camera->GetProjectionMatrix() };
	const Mat4 gizmoProjection { Rendering::CoordinateSystem::GizmoProjectionMatrix(projection) };

	EXPECT_TRUE(IsNear(gizmoProjection.GetColumn(2).ToVec3(), projection.GetColumn(2).ToVec3()));
	EXPECT_FLOAT_EQ(gizmoProjection.GetColumn(2).w, projection.GetColumn(2).w);
	EXPECT_LT(gizmoProjection.GetColumn(2).w, 0.0f) << "a right-handed projection is what ImGuizmo expects to find";
}

// The rotation the gizmo hands back is applied in the entity's own space. Feeding it a
// mirrored world matrix would silently reverse every one of those rotations, so the world
// side of the gizmo has to stay exactly as the engine sees it.
TEST_F(CameraTest, TheGizmoWorldStaysLeftHanded) {
	const Mat4 world { Mat4::TRS(Vec3(1.0f, 2.0f, 3.0f), Quat::FromEuler(10.0f, 20.0f, 30.0f), Vec3::One()) };

	EXPECT_GT(world.Determinant(), 0.0f);

	// A rotation about a local axis has to come out the same way round after the trip
	// through a world matrix, which only holds while that matrix is unmirrored.
	const Mat4 spun { world * Mat4::Rotate(Quat::FromAngleAxis(30.0f, Vec3::Up())) };
	const Quat delta { (Inverse(world) * spun).GetRotation() };

	EXPECT_TRUE(IsNear(delta, Quat::FromAngleAxis(30.0f, Vec3::Up())));
}
