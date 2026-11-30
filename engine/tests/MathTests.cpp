#include "TestSupport.h"

#include <Leadwort/core/math/public/Color.h>
#include <Leadwort/core/math/public/Math.h>

#include <gtest/gtest.h>

using namespace Leadwort;
using namespace Leadwort::Tests;

// ─────────────────────────────────────────────
//  Scalar interpolation and remapping
// ─────────────────────────────────────────────

TEST(ScalarMath, LerpAndItsInverseUndoEachOther) {
	EXPECT_FLOAT_EQ(Lerp(0.0f, 10.0f, 0.0f), 0.0f);
	EXPECT_FLOAT_EQ(Lerp(0.0f, 10.0f, 0.5f), 5.0f);
	EXPECT_FLOAT_EQ(Lerp(0.0f, 10.0f, 1.0f), 10.0f);
	EXPECT_FLOAT_EQ(InverseLerp(0.0f, 10.0f, 7.5f), 0.75f);
	EXPECT_FLOAT_EQ(InverseLerp(2.0f, 6.0f, Lerp(2.0f, 6.0f, 0.3f)), 0.3f);
}

TEST(ScalarMath, LerpExtrapolatesOutsideTheUnitRange) {
	EXPECT_FLOAT_EQ(Lerp(0.0f, 10.0f, 2.0f), 20.0f);
	EXPECT_FLOAT_EQ(Lerp(0.0f, 10.0f, -1.0f), -10.0f);
}

TEST(ScalarMath, RemapMovesAValueBetweenRanges) {
	EXPECT_FLOAT_EQ(Remap(5.0f, 0.0f, 10.0f, 0.0f, 100.0f), 50.0f);
	EXPECT_FLOAT_EQ(Remap(0.0f, -1.0f, 1.0f, 0.0f, 1.0f), 0.5f);
}

TEST(ScalarMath, ClampAndSaturateBoundTheirInput) {
	EXPECT_FLOAT_EQ(Clamp(5.0f, 0.0f, 1.0f), 1.0f);
	EXPECT_FLOAT_EQ(Clamp(-5.0f, 0.0f, 1.0f), 0.0f);
	EXPECT_FLOAT_EQ(Clamp01(0.4f), 0.4f);
	EXPECT_FLOAT_EQ(Saturate(1.7f), 1.0f);
	EXPECT_EQ(Clamp(15, 0, 10), 10);
}

TEST(ScalarMath, SmoothStepIsFlatAtBothEndsAndHalfwayInTheMiddle) {
	EXPECT_FLOAT_EQ(SmoothStep(0.0f, 1.0f, 0.0f), 0.0f);
	EXPECT_FLOAT_EQ(SmoothStep(0.0f, 1.0f, 0.5f), 0.5f);
	EXPECT_FLOAT_EQ(SmoothStep(0.0f, 1.0f, 1.0f), 1.0f);
	EXPECT_FLOAT_EQ(SmoothStep(0.0f, 1.0f, -3.0f), 0.0f) << "input outside the edges must clamp";
	EXPECT_FLOAT_EQ(SmootherStep(0.0f, 1.0f, 0.5f), 0.5f);
}

TEST(ScalarMath, SignSplitsAtZero) {
	EXPECT_FLOAT_EQ(Sign(-4.0f), -1.0f);
	EXPECT_FLOAT_EQ(Sign(0.0f), 0.0f);
	EXPECT_FLOAT_EQ(Sign(4.0f), 1.0f);
}

TEST(ScalarMath, MoveTowardsNeverOvershootsTheTarget) {
	EXPECT_FLOAT_EQ(MoveTowards(0.0f, 10.0f, 3.0f), 3.0f);
	EXPECT_FLOAT_EQ(MoveTowards(0.0f, 10.0f, 20.0f), 10.0f);
	EXPECT_FLOAT_EQ(MoveTowards(10.0f, 0.0f, 4.0f), 6.0f);
	EXPECT_FLOAT_EQ(MoveTowards(5.0f, 5.0f, 1.0f), 5.0f);
}

TEST(ScalarMath, PingPongAndRepeatStayInsideTheirLength) {
	EXPECT_FLOAT_EQ(PingPong(0.5f, 1.0f), 0.5f);
	EXPECT_FLOAT_EQ(PingPong(1.5f, 1.0f), 0.5f);
	EXPECT_FLOAT_EQ(PingPong(2.0f, 1.0f), 0.0f);
	EXPECT_FLOAT_EQ(Repeat(1.5f, 1.0f), 0.5f);
	EXPECT_FLOAT_EQ(Repeat(0.25f, 1.0f), 0.25f);
}

// Incremental yaw accumulates without bound in a look controller, so wrapping has to hold
// for arbitrary inputs, not just the handful that are easy to write down.
TEST(ScalarMath, WrapAngleAlwaysLandsInsideMinusPiToPi) {
	for (float angle = -25.0f; angle <= 25.0f; angle += 0.37f) {
		const float wrapped { WrapAngle(angle) };

		EXPECT_GE(wrapped, -PI - 1e-4f) << "input " << angle;
		EXPECT_LE(wrapped, PI + 1e-4f) << "input " << angle;
		EXPECT_NEAR(Sin(wrapped), Sin(angle), 1e-3f) << "wrapping changed the angle itself, input " << angle;
	}
}

TEST(ScalarMath, DegreesAndRadiansRoundTrip) {
	EXPECT_NEAR(ToRadians(180.0f), PI, 1e-5f);
	EXPECT_NEAR(ToDegrees(PI), 180.0f, 1e-3f);
	EXPECT_NEAR(ToDegrees(ToRadians(37.0f)), 37.0f, 1e-3f);
}

TEST(ScalarMath, PredicatesRecogniseTheirSpecialValues) {
	EXPECT_TRUE(IsNaN(std::nanf("")));
	EXPECT_FALSE(IsNaN(1.0f));
	EXPECT_TRUE(IsInfinite(Infinity));
	EXPECT_FALSE(IsFinite(Infinity));
	EXPECT_TRUE(IsApproximately(1.0f, 1.0f + 1e-9f));
	EXPECT_FALSE(IsApproximately(1.0f, 1.1f));
	EXPECT_TRUE(InRange(0.5f, 0.0f, 1.0f));
	EXPECT_FALSE(InRange(1.5f, 0.0f, 1.0f));
	EXPECT_TRUE(Any(false, false, true));
	EXPECT_FALSE(All(true, false));
}

TEST(ScalarMath, IsNaNReachesIntoVectorsAndQuaternions) {
	const float notANumber { std::nanf("") };

	EXPECT_TRUE(IsNaN(Vec3(1.0f, notANumber, 3.0f)));
	EXPECT_FALSE(IsNaN(Vec3(1.0f, 2.0f, 3.0f)));
	EXPECT_TRUE(IsNaN(Vec4(1.0f, 2.0f, 3.0f, notANumber)));
	EXPECT_TRUE(IsNaN(Quat(notANumber, 0.0f, 0.0f, 1.0f)));
	EXPECT_FALSE(IsNaN(Quat::Identity()));
}

TEST(ScalarMath, EasingCurvesPinTheirEndpoints) {
	EXPECT_NEAR(EaseInQuad(0.0f), 0.0f, 1e-5f);
	EXPECT_NEAR(EaseInQuad(1.0f), 1.0f, 1e-5f);
	EXPECT_NEAR(EaseOutQuad(1.0f), 1.0f, 1e-5f);
	EXPECT_NEAR(EaseInOutCubic(0.5f), 0.5f, 1e-5f);
	EXPECT_NEAR(EaseOutSine(1.0f), 1.0f, 1e-5f);
	EXPECT_NEAR(EaseInSine(0.0f), 0.0f, 1e-5f);
	EXPECT_NEAR(EaseOutBounce(1.0f), 1.0f, 1e-4f);
}

// ─────────────────────────────────────────────
//  Vec3
// ─────────────────────────────────────────────

TEST(Vec3Math, ArithmeticIsComponentWise) {
	constexpr Vec3 a(1.0f, 2.0f, 3.0f);
	constexpr Vec3 b(4.0f, 5.0f, 6.0f);

	EXPECT_TRUE(IsNear(a + b, Vec3(5.0f, 7.0f, 9.0f)));
	EXPECT_TRUE(IsNear(b - a, Vec3(3.0f, 3.0f, 3.0f)));
	EXPECT_TRUE(IsNear(a * 2.0f, Vec3(2.0f, 4.0f, 6.0f)));
	EXPECT_TRUE(IsNear(2.0f * a, Vec3(2.0f, 4.0f, 6.0f)));
	EXPECT_TRUE(IsNear(a * b, Vec3(4.0f, 10.0f, 18.0f)));
	EXPECT_TRUE(IsNear(-a, Vec3(-1.0f, -2.0f, -3.0f)));
}

TEST(Vec3Math, LengthAndNormalization) {
	constexpr Vec3 v(3.0f, 4.0f, 0.0f);

	EXPECT_FLOAT_EQ(v.Length(), 5.0f);
	EXPECT_FLOAT_EQ(v.LengthSquared(), 25.0f);
	EXPECT_NEAR(v.Normalized().Length(), 1.0f, 1e-5f);
	EXPECT_TRUE(IsNear(v.Normalized(), Vec3(0.6f, 0.8f, 0.0f)));
}

TEST(Vec3Math, DotAndCrossFollowTheAxisConvention) {
	EXPECT_FLOAT_EQ(Dot(Vec3::Right(), Vec3::Up()), 0.0f);
	EXPECT_FLOAT_EQ(Dot(Vec3::Up(), Vec3::Up()), 1.0f);
	EXPECT_FLOAT_EQ(Dot(Vec3::Up(), Vec3::Down()), -1.0f);

	EXPECT_TRUE(IsNear(Cross(Vec3::Right(), Vec3::Up()), Vec3::Forward()));
	EXPECT_TRUE(IsNear(Cross(Vec3::Up(), Vec3::Right()), Vec3::Back()));
}

TEST(Vec3Math, CrossProductIsPerpendicularToBothInputs) {
	const Vec3 a { Vec3(1.0f, 2.0f, 3.0f).Normalized() };
	const Vec3 b { Vec3(-4.0f, 1.0f, 0.5f).Normalized() };
	const Vec3 c { Cross(a, b) };

	EXPECT_NEAR(Dot(c, a), 0.0f, 1e-5f);
	EXPECT_NEAR(Dot(c, b), 0.0f, 1e-5f);
}

TEST(Vec3Math, DistanceIsSymmetric) {
	constexpr Vec3 a(1.0f, 0.0f, 0.0f);
	constexpr Vec3 b(4.0f, 4.0f, 0.0f);

	EXPECT_FLOAT_EQ(Distance(a, b), 5.0f);
	EXPECT_FLOAT_EQ(Distance(b, a), 5.0f);
	EXPECT_FLOAT_EQ(DistanceSq(a, b), 25.0f);
}

TEST(Vec3Math, ProjectAndRejectSplitAVector) {
	constexpr Vec3 v(3.0f, 4.0f, 0.0f);

	const Vec3 projected { Project(v, Vec3::Right()) };
	const Vec3 rejected { Reject(v, Vec3::Right()) };

	EXPECT_TRUE(IsNear(projected, Vec3(3.0f, 0.0f, 0.0f)));
	EXPECT_TRUE(IsNear(rejected, Vec3(0.0f, 4.0f, 0.0f)));
	EXPECT_TRUE(IsNear(projected + rejected, v)) << "the two halves must add back up to the original";
}

TEST(Vec3Math, ReflectBouncesOffAPlane) {
	const Vec3 incoming { Vec3(1.0f, -1.0f, 0.0f).Normalized() };

	const Vec3 reflected { Reflect(incoming, Vec3::Up()) };

	EXPECT_TRUE(IsNear(reflected, Vec3(incoming.x, -incoming.y, incoming.z)));
	EXPECT_NEAR(reflected.Length(), 1.0f, 1e-5f);
}

TEST(Vec3Math, AngleIsUnsignedAndSignedAngleFlipsWithItsArguments) {
	EXPECT_NEAR(Angle(Vec3::Right(), Vec3::Up()), HalfPI, 1e-5f);
	EXPECT_NEAR(Angle(Vec3::Up(), Vec3::Up()), 0.0f, 1e-3f);
	EXPECT_NEAR(Angle(Vec3::Up(), Vec3::Down()), PI, 1e-3f);

	const float forward { SignedAngle(Vec3::Right(), Vec3::Forward(), Vec3::Up()) };
	const float backward { SignedAngle(Vec3::Forward(), Vec3::Right(), Vec3::Up()) };

	EXPECT_NEAR(forward, -backward, 1e-5f);
	EXPECT_NEAR(Abs(forward), Angle(Vec3::Right(), Vec3::Forward()), 1e-5f);
}

TEST(Vec3Math, MoveTowardsStopsExactlyOnTheTarget) {
	constexpr Vec3 target(10.0f, 0.0f, 0.0f);

	EXPECT_TRUE(IsNear(MoveTowards(Vec3::Zero(), target, 3.0f), Vec3(3.0f, 0.0f, 0.0f)));
	EXPECT_TRUE(IsNear(MoveTowards(Vec3::Zero(), target, 999.0f), target));
}

TEST(Vec3Math, MinMaxAndClampWorkPerComponent) {
	constexpr Vec3 a(1.0f, 5.0f, -3.0f);
	constexpr Vec3 b(4.0f, 2.0f, 0.0f);

	EXPECT_TRUE(IsNear(Min(a, b), Vec3(1.0f, 2.0f, -3.0f)));
	EXPECT_TRUE(IsNear(Max(a, b), Vec3(4.0f, 5.0f, 0.0f)));
	EXPECT_TRUE(IsNear(Abs(a), Vec3(1.0f, 5.0f, 3.0f)));
	EXPECT_TRUE(IsNear(Clamp(a, Vec3::Zero(), Vec3::One()), Vec3(1.0f, 1.0f, 0.0f)));
}

TEST(Vec3Math, LerpWalksBetweenTheEndpoints) {
	constexpr Vec3 a(0.0f, 0.0f, 0.0f);
	constexpr Vec3 b(10.0f, 20.0f, -30.0f);

	EXPECT_TRUE(IsNear(Lerp(a, b, 0.0f), a));
	EXPECT_TRUE(IsNear(Lerp(a, b, 1.0f), b));
	EXPECT_TRUE(IsNear(Lerp(a, b, 0.5f), Vec3(5.0f, 10.0f, -15.0f)));
}

// ─────────────────────────────────────────────
//  Vec2 / Vec4 / IntVec3
// ─────────────────────────────────────────────

TEST(Vec2Math, RotatingByAQuarterTurnMapsRightToUp) {
	const Vec2 rotated { Rotate(Vec2::Right(), HalfPI) };

	EXPECT_NEAR(rotated.x, 0.0f, 1e-5f);
	EXPECT_NEAR(rotated.y, 1.0f, 1e-5f);
}

TEST(Vec2Math, LengthAndDot) {
	constexpr Vec2 v(3.0f, 4.0f);

	EXPECT_FLOAT_EQ(v.Length(), 5.0f);
	EXPECT_FLOAT_EQ(Dot(Vec2::Right(), Vec2::Up()), 0.0f);
	EXPECT_NEAR(Angle(Vec2::Right(), Vec2::Up()), HalfPI, 1e-5f);
}

TEST(Vec4Math, ArithmeticAndDot) {
	constexpr Vec4 a(1.0f, 2.0f, 3.0f, 4.0f);
	constexpr Vec4 b(5.0f, 6.0f, 7.0f, 8.0f);

	EXPECT_TRUE(a + b == Vec4(6.0f, 8.0f, 10.0f, 12.0f));
	EXPECT_FLOAT_EQ(Dot(a, b), 70.0f);
	EXPECT_NEAR(Normalize(a).Length(), 1.0f, 1e-5f);
	EXPECT_TRUE(Vec4::Identity() == Vec4(0.0f, 0.0f, 0.0f, 1.0f));
}

TEST(IntVec3Math, StaysExactWhereFloatsWouldDrift) {
	constexpr IntVec3 a(1, 2, 3);
	constexpr IntVec3 b(4, 5, 6);

	EXPECT_TRUE(a + b == IntVec3(5, 7, 9));
	EXPECT_TRUE(a * 3 == IntVec3(3, 6, 9));
	EXPECT_EQ(Dot(a, b), 32);
	EXPECT_TRUE(Cross(IntVec3::Right(), IntVec3::Up()) == IntVec3::Forward());
	EXPECT_EQ(LengthSquared(a), 14);
	EXPECT_TRUE(Abs(IntVec3(-1, 2, -3)) == IntVec3(1, 2, 3));
	EXPECT_TRUE(Clamp(IntVec3(-5, 5, 0), IntVec3::Zero(), IntVec3::One()) == IntVec3(0, 1, 0));
}

// ─────────────────────────────────────────────
//  Color
// ─────────────────────────────────────────────

TEST(ColorMath, BuildsFromBytesAndHexAlike) {
	EXPECT_TRUE(Color::FromRGB8(255, 0, 0) == Color::Red());
	EXPECT_TRUE(Color::FromHex(0xFF0000FF) == Color::Red());
	EXPECT_TRUE(Color::FromHex(0x000000FF) == Color::Black());
	EXPECT_TRUE(Color::FromHex(0xFFFFFFFF) == Color::White());
	EXPECT_FLOAT_EQ(Color::FromRGB8(0, 0, 0, 0).a, 0.0f);
}

TEST(ColorMath, GammaAndLinearAreInverses) {
	constexpr Color color(0.25f, 0.5f, 0.81f, 1.0f);

	const Color roundTripped { color.ToLinear().ToGamma() };

	EXPECT_NEAR(roundTripped.r, color.r, 1e-5f);
	EXPECT_NEAR(roundTripped.g, color.g, 1e-5f);
	EXPECT_NEAR(roundTripped.b, color.b, 1e-5f);
	EXPECT_FLOAT_EQ(roundTripped.a, color.a) << "alpha is not a colour channel and must pass through untouched";
}

TEST(ColorMath, LuminanceWeightsSumToWhite) {
	EXPECT_NEAR(Color::White().Luminance(), 1.0f, 1e-5f);
	EXPECT_NEAR(Color::Black().Luminance(), 0.0f, 1e-5f);
	EXPECT_GT(Color::Green().Luminance(), Color::Red().Luminance()) << "the eye weights green highest";
	EXPECT_GT(Color::Red().Luminance(), Color::Blue().Luminance());
}

TEST(ColorMath, ClampedAndWithHelpersLeaveTheRestAlone) {
	constexpr Color color(1.5f, -0.2f, 0.5f, 2.0f);

	const Color clamped { color.Clamped() };

	EXPECT_FLOAT_EQ(clamped.r, 1.0f);
	EXPECT_FLOAT_EQ(clamped.g, 0.0f);
	EXPECT_FLOAT_EQ(clamped.b, 0.5f);
	EXPECT_FLOAT_EQ(clamped.a, 1.0f);

	EXPECT_TRUE(Color::Red().WithAlpha(0.5f) == Color(1.0f, 0.0f, 0.0f, 0.5f));
	EXPECT_TRUE(Color::Red().WithG(1.0f) == Color::Yellow());
}

TEST(ColorMath, LerpMovesBetweenTwoColours) {
	const Color halfway { Color::Lerp(Color::Black(), Color::White(), 0.5f) };

	EXPECT_FLOAT_EQ(halfway.r, 0.5f);
	EXPECT_FLOAT_EQ(halfway.g, 0.5f);
	EXPECT_FLOAT_EQ(halfway.b, 0.5f);
	EXPECT_TRUE(Color::Lerp(Color::Red(), Color::Blue(), 0.0f) == Color::Red());
	EXPECT_TRUE(Color::Lerp(Color::Red(), Color::Blue(), 1.0f) == Color::Blue());
}

// ─────────────────────────────────────────────
//  Mat3 / Mat4
// ─────────────────────────────────────────────

TEST(Mat4Transforms, InverseUndoesATransform) {
	const Mat4 transform { Mat4::TRS(Vec3(3.0f, -1.0f, 2.0f), Quat::FromEuler(20.0f, 45.0f, -10.0f), Vec3(2.0f, 2.0f, 2.0f)) };
	constexpr Vec3 point(1.0f, 2.0f, 3.0f);

	const Vec3 roundTripped { Inverse(transform).TransformPoint(transform.TransformPoint(point)) };

	EXPECT_TRUE(IsNear(roundTripped, point, 1e-3f));
}

TEST(Mat4Transforms, TransformPointIsAffectedByTranslationButDirectionIsNot) {
	const Mat4 translation { Mat4::Translate(Vec3(10.0f, 0.0f, 0.0f)) };

	EXPECT_TRUE(IsNear(translation.TransformPoint(Vec3::Zero()), Vec3(10.0f, 0.0f, 0.0f)));
	EXPECT_TRUE(IsNear(translation.TransformDirection(Vec3::Forward()), Vec3::Forward()));
}

TEST(Mat4Transforms, TRSAppliesScaleThenRotationThenTranslation) {
	const Mat4 transform { Mat4::TRS(Vec3(0.0f, 5.0f, 0.0f), Quat::FromAngleAxis(90.0f, Vec3::Up()), Vec3(2.0f, 2.0f, 2.0f)) };

	const Vec3 transformed { transform.TransformPoint(Vec3::Right()) };

	// Right, scaled to length 2, yawed a quarter turn, then lifted by 5.
	EXPECT_NEAR(transformed.y, 5.0f, 1e-4f);
	EXPECT_NEAR(Vec3(transformed.x, 0.0f, transformed.z).Length(), 2.0f, 1e-4f);
}

TEST(Mat4Transforms, RowMajorConstructorPutsTranslationInTheLastColumn) {
	constexpr Mat4 matrix(
		1.0f, 0.0f, 0.0f, 7.0f,
		0.0f, 1.0f, 0.0f, 8.0f,
		0.0f, 0.0f, 1.0f, 9.0f,
		0.0f, 0.0f, 0.0f, 1.0f
	);

	EXPECT_TRUE(IsNear(matrix.GetTranslation(), Vec3(7.0f, 8.0f, 9.0f)));
	EXPECT_TRUE(IsNear(matrix.TransformPoint(Vec3::Zero()), Vec3(7.0f, 8.0f, 9.0f)));
}

TEST(Mat4Transforms, TransposeIsItsOwnInverse) {
	const Mat4 matrix { Mat4::TRS(Vec3(1.0f, 2.0f, 3.0f), Quat::FromEuler(10.0f, 20.0f, 30.0f), Vec3(1.0f, 2.0f, 3.0f)) };

	EXPECT_TRUE(matrix.Transposed().Transposed() == matrix);
}

// The whole point of the normal matrix: under non-uniform scale a normal carried by the
// model matrix stops being perpendicular to its surface, and this is what fixes it.
TEST(Mat3Math, NormalMatrixKeepsNormalsPerpendicularUnderNonUniformScale) {
	const Mat4 model { Mat4::TRS(Vec3(4.0f, 0.0f, 0.0f), Quat::FromEuler(15.0f, 40.0f, 5.0f), Vec3(1.0f, 4.0f, 0.5f)) };

	// Both vectors have to sit oblique to the scale axes. A normal aligned with one of
	// them survives even the naive transform, which would make the check below vacuous.
	const Vec3 normal { Vec3(1.0f, 1.0f, 0.0f).Normalized() };
	const Vec3 tangent { Vec3(1.0f, -1.0f, 0.0f).Normalized() };
	ASSERT_NEAR(Dot(normal, tangent), 0.0f, 1e-6f);

	const Vec3 worldTangent { model.TransformDirection(tangent).Normalized() };
	const Vec3 worldNormal { (NormalMatrix(model) * normal).Normalized() };

	EXPECT_NEAR(Dot(worldNormal, worldTangent), 0.0f, 1e-4f);
	EXPECT_GT(Abs(Dot(model.TransformDirection(normal).Normalized(), worldTangent)), 1e-3f)
		<< "if the naive transform were already perpendicular this test would prove nothing";
}

TEST(Mat3Math, IdentityLeavesAVectorAlone) {
	EXPECT_TRUE(IsNear(Mat3::Identity() * Vec3(1.0f, 2.0f, 3.0f), Vec3(1.0f, 2.0f, 3.0f)));
	EXPECT_FLOAT_EQ(Mat3::Identity().Determinant(), 1.0f);
}

// ─────────────────────────────────────────────
//  Quat
// ─────────────────────────────────────────────

TEST(QuatRotations, InverseUndoesTheRotation) {
	const Quat rotation { Quat::FromEuler(23.0f, -47.0f, 12.0f) };
	constexpr Vec3 v(1.0f, 2.0f, 3.0f);

	EXPECT_TRUE(IsNear(Inverse(rotation) * (rotation * v), v, 1e-4f));
}

TEST(QuatRotations, NormalizedKeepsUnitLengthAfterManyMultiplications) {
	Quat rotation { Quat::Identity() };

	for (int i = 0; i < 500; ++i) {
		rotation = (rotation * Quat::FromAngleAxis(7.3f, Normalize(Vec3(1.0f, 2.0f, -1.0f)))).Normalized();
	}

	EXPECT_NEAR(rotation.Forward().Length(), 1.0f, 1e-3f);
}

TEST(QuatRotations, LookRotationPointsForwardAtTheGivenDirection) {
	const Vec3 direction { Vec3(1.0f, 0.0f, 1.0f).Normalized() };

	const Quat rotation { Quat::LookRotation(direction) };

	EXPECT_TRUE(IsNear(rotation.Forward(), direction, 1e-4f));
	EXPECT_NEAR(Dot(rotation.Right(), rotation.Up()), 0.0f, 1e-4f);
	EXPECT_NEAR(Dot(rotation.Forward(), rotation.Up()), 0.0f, 1e-4f);
}

TEST(QuatRotations, EulerRoundTripsThroughTheQuaternion) {
	const Quat original { Quat::FromEuler(20.0f, 35.0f, -15.0f) };

	const Quat rebuilt { Quat::FromEuler(original.ToEuler()) };

	EXPECT_TRUE(IsNear(rebuilt, original));
}

TEST(QuatRotations, DirectionVectorsAreOrthonormalForAnyRotation) {
	const Quat rotation { Quat::FromEuler(-63.0f, 121.0f, 44.0f) };

	EXPECT_NEAR(rotation.Forward().Length(), 1.0f, 1e-5f);
	EXPECT_NEAR(rotation.Right().Length(), 1.0f, 1e-5f);
	EXPECT_NEAR(rotation.Up().Length(), 1.0f, 1e-5f);
	EXPECT_NEAR(Dot(rotation.Forward(), rotation.Right()), 0.0f, 1e-5f);
	EXPECT_NEAR(Dot(rotation.Forward(), rotation.Up()), 0.0f, 1e-5f);
	EXPECT_NEAR(Dot(rotation.Right(), rotation.Up()), 0.0f, 1e-5f);
}

// ─────────────────────────────────────────────
//  Mat4 decomposition
// ─────────────────────────────────────────────

TEST(Mat4Decompose, RoundTripsATrsMatrix) {
	const Vec3 position { 3.0f, -4.0f, 12.0f };
	const Quat rotation { Quat::FromEuler(25.0f, -70.0f, 15.0f) };
	const Vec3 scale { 2.0f, 0.5f, 3.0f };

	Vec3 outPosition{}, outScale{};
	Quat outRotation{};

	ASSERT_TRUE(Mat4::TRS(position, rotation, scale).Decompose(outPosition, outRotation, outScale));

	EXPECT_TRUE(IsNear(outPosition, position));
	EXPECT_TRUE(IsNear(outRotation, rotation));
	EXPECT_TRUE(IsNear(outScale, scale));
}

// A quarter turn of pitch is where extracting Euler angles gives up: the yaw and roll axes
// line up and the split between them becomes arbitrary. Decomposing to a quaternion has no
// such singularity, and the gizmo leans on that to survive a drag through straight up.
TEST(Mat4Decompose, SurvivesTheEulerSingularityAtStraightUp) {
	const Quat rotation { Quat::FromAngleAxis(90.0f, Vec3::Right()) };

	Vec3 outPosition{}, outScale{};
	Quat outRotation{};

	ASSERT_TRUE(Mat4::TRS(Vec3::Zero(), rotation, Vec3::One()).Decompose(outPosition, outRotation, outScale));

	EXPECT_TRUE(IsNear(outRotation, rotation));
	EXPECT_NEAR(Abs(Dot(outRotation * Vec3::Forward(), Vec3::Up())), 1.0f, 1e-4f)
		<< "a quarter turn of pitch has to leave forward pointing straight up or straight down";
}

// A mirrored basis is not a rotation, so it cannot come back as one. Folding the mirror into
// the X scale keeps the decomposition reversible instead of silently dropping the flip.
TEST(Mat4Decompose, FoldsAMirrorIntoTheXScale) {
	const Mat4 mirrored { Mat4::TRS(Vec3(1.0f, 2.0f, 3.0f), Quat::FromEuler(0.0f, 30.0f, 0.0f), Vec3(-2.0f, 2.0f, 2.0f)) };
	ASSERT_LT(mirrored.Determinant(), 0.0f);

	Vec3 outPosition{}, outScale{};
	Quat outRotation{};

	ASSERT_TRUE(mirrored.Decompose(outPosition, outRotation, outScale));

	EXPECT_LT(outScale.x, 0.0f);

	// The recovered rotation is a real rotation, and putting the parts back together
	// reproduces the matrix it came from.
	const Mat4 rebuilt { Mat4::TRS(outPosition, outRotation, outScale) };

	EXPECT_NEAR(Mat4::Rotate(outRotation).Determinant(), 1.0f, 1e-4f);
	EXPECT_TRUE(IsNear(rebuilt.TransformPoint(Vec3::One()), mirrored.TransformPoint(Vec3::One())));
	EXPECT_TRUE(IsNear(rebuilt.TransformPoint(Vec3(-2.0f, 5.0f, 1.0f)), mirrored.TransformPoint(Vec3(-2.0f, 5.0f, 1.0f))));
}

TEST(Mat4Decompose, RefusesADegenerateBasisAndLeavesTheOutputsAlone) {
	const Mat4 flattened { Mat4::TRS(Vec3::Zero(), Quat::Identity(), Vec3(1.0f, 0.0f, 1.0f)) };

	Vec3 outPosition { 9.0f, 9.0f, 9.0f };
	Vec3 outScale { 9.0f, 9.0f, 9.0f };
	Quat outRotation { Quat::FromEuler(11.0f, 22.0f, 33.0f) };

	EXPECT_FALSE(flattened.Decompose(outPosition, outRotation, outScale));

	EXPECT_TRUE(IsNear(outPosition, Vec3(9.0f, 9.0f, 9.0f)));
	EXPECT_TRUE(IsNear(outScale, Vec3(9.0f, 9.0f, 9.0f)));
	EXPECT_TRUE(IsNear(outRotation, Quat::FromEuler(11.0f, 22.0f, 33.0f)));
}
