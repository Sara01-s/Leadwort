#include "TestSupport.h"

#include <Leadwort/components/public/Transform.h>
#include <Leadwort/core/math/public/AABB.h>
#include <Leadwort/core/math/public/Frustum.h>
#include <Leadwort/core/math/public/Plane.h>
#include <Leadwort/core/math/public/Ray.h>
#include <Leadwort/rendering/public/CoordinateSystem.h>

#include <gtest/gtest.h>

using namespace Leadwort;
using namespace Leadwort::Tests;

namespace {

	AABB BoxAround(const Vec3& center, const float halfSize = 1.0f) {
		AABB box{};
		box.Expand(center - Vec3(halfSize));
		box.Expand(center + Vec3(halfSize));

		return box;
	}

} // namespace

// ─────────────────────────────────────────────
//  AABB
// ─────────────────────────────────────────────

TEST(AABBGeometry, StartsInvertedSoTheFirstPointDefinesIt) {
	AABB box{};
	EXPECT_FALSE(box.IsValid()) << "an empty box has to start inverted or the origin would always be inside it";

	box.Expand(Vec3(1.0f, 2.0f, 3.0f));

	EXPECT_TRUE(box.IsValid());
	EXPECT_TRUE(IsNear(box.min, Vec3(1.0f, 2.0f, 3.0f)));
	EXPECT_TRUE(IsNear(box.max, Vec3(1.0f, 2.0f, 3.0f)));
}

TEST(AABBGeometry, ExpandGrowsToCoverEveryPoint) {
	AABB box{};
	box.Expand(Vec3(-1.0f, -2.0f, -3.0f));
	box.Expand(Vec3(4.0f, 5.0f, 6.0f));
	box.Expand(Vec3(0.0f, 0.0f, 0.0f));

	EXPECT_TRUE(IsNear(box.min, Vec3(-1.0f, -2.0f, -3.0f)));
	EXPECT_TRUE(IsNear(box.max, Vec3(4.0f, 5.0f, 6.0f)));
	EXPECT_TRUE(IsNear(box.Center(), Vec3(1.5f, 1.5f, 1.5f)));
	EXPECT_TRUE(IsNear(box.Extents(), Vec3(2.5f, 3.5f, 4.5f)));
}

TEST(AABBGeometry, TranslationMovesTheBoxWithoutResizingIt) {
	const AABB box { BoxAround(Vec3::Zero()) };

	const AABB moved { box.Transformed(Mat4::Translate(Vec3(10.0f, 0.0f, 0.0f))) };

	EXPECT_TRUE(IsNear(moved.Center(), Vec3(10.0f, 0.0f, 0.0f)));
	EXPECT_TRUE(IsNear(moved.Extents(), box.Extents()));
}

// The box is re-fitted around the eight rotated corners, so an off-axis rotation has to
// make it grow — a rotated box is not axis-aligned any more.
TEST(AABBGeometry, RotatingAnAxisAlignedBoxGrowsIt) {
	const AABB box { BoxAround(Vec3::Zero()) };

	const AABB rotated { box.Transformed(Mat4::Rotate(Quat::FromAngleAxis(45.0f, Vec3::Up()))) };

	EXPECT_GT(rotated.Extents().x, box.Extents().x);
	EXPECT_GT(rotated.Extents().z, box.Extents().z);
	EXPECT_NEAR(rotated.Extents().y, box.Extents().y, 1e-4f) << "the rotation axis itself must not grow";
	EXPECT_TRUE(IsNear(rotated.Center(), Vec3::Zero(), 1e-4f));
}

TEST(AABBGeometry, ScalingScalesTheExtents) {
	const AABB box { BoxAround(Vec3::Zero()) };

	const AABB scaled { box.Transformed(Mat4::Scale(Vec3(2.0f, 3.0f, 4.0f))) };

	EXPECT_TRUE(IsNear(scaled.Extents(), Vec3(2.0f, 3.0f, 4.0f)));
}

TEST(AABBGeometry, OverlapTestAgreesWithItself) {
	const AABB a { BoxAround(Vec3::Zero()) };
	const AABB touching { BoxAround(Vec3(2.0f, 0.0f, 0.0f)) };
	const AABB apart { BoxAround(Vec3(5.0f, 0.0f, 0.0f)) };

	EXPECT_TRUE(AABBOverlap(a.min, a.max, a.min, a.max));
	EXPECT_TRUE(AABBOverlap(a.min, a.max, touching.min, touching.max));
	EXPECT_FALSE(AABBOverlap(a.min, a.max, apart.min, apart.max));
}

// ─────────────────────────────────────────────
//  Ray
// ─────────────────────────────────────────────

TEST(RayGeometry, AtWalksAlongTheDirection) {
	const Ray ray { Vec3(0.0f, 1.0f, 0.0f), Vec3::Forward() };

	EXPECT_TRUE(IsNear(ray.At(0.0f), Vec3(0.0f, 1.0f, 0.0f)));
	EXPECT_TRUE(IsNear(ray.At(3.0f), Vec3(0.0f, 1.0f, 3.0f)));
}

TEST(RayGeometry, HitsABoxInFrontAndReportsTheEntryDistance) {
	const Ray ray { Vec3(0.0f, 0.0f, -10.0f), Vec3::Forward() };

	const auto hit { ray.IntersectsAABB(BoxAround(Vec3::Zero())) };

	ASSERT_TRUE(hit.has_value());
	EXPECT_NEAR(*hit, 9.0f, 1e-4f) << "the near face of a unit box at the origin sits at z = -1";
}

TEST(RayGeometry, MissesABoxItIsPointedAwayFrom) {
	const Ray ray { Vec3(0.0f, 0.0f, -10.0f), Vec3::Back() };

	EXPECT_FALSE(ray.IntersectsAABB(BoxAround(Vec3::Zero())).has_value());
}

TEST(RayGeometry, MissesABoxOffToTheSide) {
	const Ray ray { Vec3(50.0f, 0.0f, -10.0f), Vec3::Forward() };

	EXPECT_FALSE(ray.IntersectsAABB(BoxAround(Vec3::Zero())).has_value());
}

// A ray running exactly parallel to two of the slabs takes the degenerate branch, which is
// where an unguarded division by zero would slip through.
TEST(RayGeometry, HandlesADirectionParallelToTheSlabs) {
	const Ray inside { Vec3(0.0f, 0.0f, -10.0f), Vec3::Forward() };
	const Ray outside { Vec3(0.0f, 99.0f, -10.0f), Vec3::Forward() };

	EXPECT_TRUE(inside.IntersectsAABB(BoxAround(Vec3::Zero())).has_value());
	EXPECT_FALSE(outside.IntersectsAABB(BoxAround(Vec3::Zero())).has_value());
}

TEST(RayGeometry, StartingInsideTheBoxHitsAtZero) {
	const Ray ray { Vec3::Zero(), Vec3::Forward() };

	const auto hit { ray.IntersectsAABB(BoxAround(Vec3::Zero())) };

	ASSERT_TRUE(hit.has_value());
	EXPECT_NEAR(*hit, 0.0f, 1e-4f);
}

TEST(RayGeometry, FreeFunctionIntersectorsAgreeOnTheSameGeometry) {
	EXPECT_NEAR(RayPlane(Vec3(0.0f, 5.0f, 0.0f), Vec3::Down(), Vec3::Zero(), Vec3::Up()), 5.0f, 1e-4f);
	EXPECT_LT(RayPlane(Vec3(0.0f, 5.0f, 0.0f), Vec3::Right(), Vec3::Zero(), Vec3::Up()), 0.0f)
		<< "a ray parallel to the plane must report a miss";

	EXPECT_NEAR(RaySphere(Vec3(0.0f, 0.0f, -5.0f), Vec3::Forward(), Vec3::Zero(), 1.0f), 4.0f, 1e-4f);
	EXPECT_LT(RaySphere(Vec3(0.0f, 50.0f, -5.0f), Vec3::Forward(), Vec3::Zero(), 1.0f), 0.0f);

	EXPECT_NEAR(RayAABB(Vec3(-5.0f, 0.0f, 0.0f), Vec3::Right(), Vec3(-1.0f), Vec3(1.0f)), 4.0f, 1e-4f);
	EXPECT_LT(RayAABB(Vec3(-5.0f, 0.0f, 0.0f), Vec3::Left(), Vec3(-1.0f), Vec3(1.0f)), 0.0f);
}

// ─────────────────────────────────────────────
//  Plane
// ─────────────────────────────────────────────

TEST(PlaneGeometry, SignedDistanceIsPositiveInFrontOfThePlane) {
	const Plane ground { Vec3::Up(), 0.0f };

	EXPECT_NEAR(ground.SignedDistance(Vec3(0.0f, 5.0f, 0.0f)), 5.0f, 1e-5f);
	EXPECT_NEAR(ground.SignedDistance(Vec3(0.0f, -5.0f, 0.0f)), -5.0f, 1e-5f);
	EXPECT_NEAR(ground.SignedDistance(Vec3(100.0f, 0.0f, -100.0f)), 0.0f, 1e-5f);
}

TEST(PlaneGeometry, TheOffsetShiftsThePlaneAlongItsNormal) {
	const Plane raised { Vec3::Up(), -3.0f };

	EXPECT_NEAR(raised.SignedDistance(Vec3(0.0f, 3.0f, 0.0f)), 0.0f, 1e-5f);
	EXPECT_LT(raised.SignedDistance(Vec3::Zero()), 0.0f);
}

// ─────────────────────────────────────────────
//  Frustum culling
// ─────────────────────────────────────────────

class FrustumTest : public testing::Test {
protected:
	// An identity camera sits at the origin looking down +Z, which is the convention the
	// view matrix converts out of.
	Frustum BuildFrustum(const float nearPlane = 0.1f, const float farPlane = 100.0f) const {
		const Mat4 view { Rendering::CoordinateSystem::CalculateViewMatrix(m_Camera) };
		const Mat4 projection { Rendering::CoordinateSystem::CalculateProjectionMatrix({ 60.0f, nearPlane, farPlane, 1.0f }) };

		return Frustum::FromViewProjection(projection * view);
	}

	Components::Transform m_Camera{};
};

TEST_F(FrustumTest, KeepsWhatIsStraightAhead) {
	EXPECT_TRUE(BuildFrustum().Intersects(BoxAround(Vec3(0.0f, 0.0f, 10.0f))));
}

TEST_F(FrustumTest, CullsWhatIsBehindTheCamera) {
	EXPECT_FALSE(BuildFrustum().Intersects(BoxAround(Vec3(0.0f, 0.0f, -10.0f))));
}

TEST_F(FrustumTest, CullsWhatIsBeyondTheFarPlane) {
	EXPECT_FALSE(BuildFrustum(0.1f, 50.0f).Intersects(BoxAround(Vec3(0.0f, 0.0f, 200.0f))));
}

TEST_F(FrustumTest, CullsWhatIsOffToTheSide) {
	EXPECT_FALSE(BuildFrustum().Intersects(BoxAround(Vec3(500.0f, 0.0f, 10.0f))));
	EXPECT_FALSE(BuildFrustum().Intersects(BoxAround(Vec3(0.0f, 500.0f, 10.0f))));
}

// The positive-vertex test is conservative: it may keep something outside, but it must
// never cull something that is partly visible.
TEST_F(FrustumTest, KeepsABoxThatOnlyStraddlesTheEdge) {
	AABB straddling{};
	straddling.Expand(Vec3(0.0f, 0.0f, 9.0f));
	straddling.Expand(Vec3(500.0f, 0.0f, 11.0f));

	EXPECT_TRUE(BuildFrustum().Intersects(straddling));
}

TEST_F(FrustumTest, AlwaysReportsSixPlanesWithUnitNormals) {
	const Frustum frustum { BuildFrustum() };

	ASSERT_EQ(frustum.planes.size(), 6u);

	for (const auto& plane : frustum.planes) {
		EXPECT_NEAR(plane.normal.Length(), 1.0f, 1e-4f) << "unnormalised planes make SignedDistance meaningless";
	}
}

TEST_F(FrustumTest, FollowsTheCameraWhenItTurnsAround) {
	const AABB behindTheStart { BoxAround(Vec3(0.0f, 0.0f, -10.0f)) };
	ASSERT_FALSE(BuildFrustum().Intersects(behindTheStart));

	m_Camera.SetLocalRotation(Quat::FromAngleAxis(180.0f, Vec3::Up()));

	EXPECT_TRUE(BuildFrustum().Intersects(behindTheStart));
}
