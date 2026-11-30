#pragma once

#include <Leadwort/core/math/public/Math.h>
#include <Leadwort/core/public/IScene.h>

#include <gtest/gtest.h>

namespace Leadwort::Tests {

	// IScene is abstract only because of Create(). Its constructor builds nothing but the
	// root entity, so an empty Create() is enough to exercise everything entity-related
	// without a window, a GL context or an asset database.
	class TestScene final : public Core::IScene {
	public:
		void Create() override {}
	};

	// Component-wise comparison with a tolerance, reported with both values so a failure
	// says what actually came out instead of just "false".
	inline testing::AssertionResult IsNear(const Vec3& actual, const Vec3& expected, const float epsilon = 1e-4f) {
		if (Abs(actual.x - expected.x) <= epsilon
		 && Abs(actual.y - expected.y) <= epsilon
		 && Abs(actual.z - expected.z) <= epsilon) {
			return testing::AssertionSuccess();
		}

		return testing::AssertionFailure() << "expected " << expected.ToString() << " but was " << actual.ToString();
	}

	// q and -q are the same rotation, so compare through |dot| rather than component-wise.
	inline testing::AssertionResult IsNear(const Quat& actual, const Quat& expected, const float epsilon = 1e-4f) {
		if (Abs(Abs(actual.Dot(expected)) - 1.0f) <= epsilon) {
			return testing::AssertionSuccess();
		}

		return testing::AssertionFailure() << "expected " << expected.ToString() << " but was " << actual.ToString();
	}

} // namespace Leadwort::Tests
