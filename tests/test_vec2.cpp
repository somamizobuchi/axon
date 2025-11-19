/**
 * @file test_vec2.cpp
 * @brief Unit tests for Vec2 type
 */

#include "axon/vec2.hpp"
#include <gtest/gtest.h>
#include <cmath>

using namespace axon;

TEST(Vec2Test, DefaultConstructor) {
    Vec2f v;
    EXPECT_FLOAT_EQ(v.x, 0.0f);
    EXPECT_FLOAT_EQ(v.y, 0.0f);
}

TEST(Vec2Test, ParameterizedConstructor) {
    Vec2f v(3.0f, 4.0f);
    EXPECT_FLOAT_EQ(v.x, 3.0f);
    EXPECT_FLOAT_EQ(v.y, 4.0f);
}

TEST(Vec2Test, Addition) {
    Vec2f v1(1.0f, 2.0f);
    Vec2f v2(3.0f, 4.0f);
    Vec2f result = v1 + v2;
    EXPECT_FLOAT_EQ(result.x, 4.0f);
    EXPECT_FLOAT_EQ(result.y, 6.0f);
}

TEST(Vec2Test, Subtraction) {
    Vec2f v1(5.0f, 7.0f);
    Vec2f v2(2.0f, 3.0f);
    Vec2f result = v1 - v2;
    EXPECT_FLOAT_EQ(result.x, 3.0f);
    EXPECT_FLOAT_EQ(result.y, 4.0f);
}

TEST(Vec2Test, ScalarMultiplication) {
    Vec2f v(2.0f, 3.0f);
    Vec2f result = v * 2.0f;
    EXPECT_FLOAT_EQ(result.x, 4.0f);
    EXPECT_FLOAT_EQ(result.y, 6.0f);
}

TEST(Vec2Test, ScalarMultiplicationReversed) {
    Vec2f v(2.0f, 3.0f);
    Vec2f result = 2.0f * v;
    EXPECT_FLOAT_EQ(result.x, 4.0f);
    EXPECT_FLOAT_EQ(result.y, 6.0f);
}

TEST(Vec2Test, ScalarDivision) {
    Vec2f v(6.0f, 8.0f);
    Vec2f result = v / 2.0f;
    EXPECT_FLOAT_EQ(result.x, 3.0f);
    EXPECT_FLOAT_EQ(result.y, 4.0f);
}

TEST(Vec2Test, CompoundAddition) {
    Vec2f v1(1.0f, 2.0f);
    Vec2f v2(3.0f, 4.0f);
    v1 += v2;
    EXPECT_FLOAT_EQ(v1.x, 4.0f);
    EXPECT_FLOAT_EQ(v1.y, 6.0f);
}

TEST(Vec2Test, CompoundSubtraction) {
    Vec2f v1(5.0f, 7.0f);
    Vec2f v2(2.0f, 3.0f);
    v1 -= v2;
    EXPECT_FLOAT_EQ(v1.x, 3.0f);
    EXPECT_FLOAT_EQ(v1.y, 4.0f);
}

TEST(Vec2Test, CompoundMultiplication) {
    Vec2f v(2.0f, 3.0f);
    v *= 2.0f;
    EXPECT_FLOAT_EQ(v.x, 4.0f);
    EXPECT_FLOAT_EQ(v.y, 6.0f);
}

TEST(Vec2Test, CompoundDivision) {
    Vec2f v(6.0f, 8.0f);
    v /= 2.0f;
    EXPECT_FLOAT_EQ(v.x, 3.0f);
    EXPECT_FLOAT_EQ(v.y, 4.0f);
}

TEST(Vec2Test, UnaryMinus) {
    Vec2f v(3.0f, -4.0f);
    Vec2f result = -v;
    EXPECT_FLOAT_EQ(result.x, -3.0f);
    EXPECT_FLOAT_EQ(result.y, 4.0f);
}

TEST(Vec2Test, Equality) {
    Vec2f v1(3.0f, 4.0f);
    Vec2f v2(3.0f, 4.0f);
    Vec2f v3(3.0f, 5.0f);
    EXPECT_TRUE(v1 == v2);
    EXPECT_FALSE(v1 == v3);
}

TEST(Vec2Test, DotProduct) {
    Vec2f v1(2.0f, 3.0f);
    Vec2f v2(4.0f, 5.0f);
    float result = v1.dot(v2);
    EXPECT_FLOAT_EQ(result, 23.0f); // 2*4 + 3*5 = 8 + 15 = 23
}

TEST(Vec2Test, Magnitude) {
    Vec2f v(3.0f, 4.0f);
    float mag = v.magnitude();
    EXPECT_FLOAT_EQ(mag, 5.0f);
}

TEST(Vec2Test, MagnitudeSquared) {
    Vec2f v(3.0f, 4.0f);
    float magSq = v.magnitudeSquared();
    EXPECT_FLOAT_EQ(magSq, 25.0f);
}

TEST(Vec2Test, Normalized) {
    Vec2f v(3.0f, 4.0f);
    Vec2f normalized = v.normalized();
    EXPECT_FLOAT_EQ(normalized.x, 0.6f);
    EXPECT_FLOAT_EQ(normalized.y, 0.8f);
    EXPECT_NEAR(normalized.magnitude(), 1.0f, 1e-6f);
}

TEST(Vec2Test, NormalizeInPlace) {
    Vec2f v(3.0f, 4.0f);
    v.normalize();
    EXPECT_FLOAT_EQ(v.x, 0.6f);
    EXPECT_FLOAT_EQ(v.y, 0.8f);
    EXPECT_NEAR(v.magnitude(), 1.0f, 1e-6f);
}

TEST(Vec2Test, NormalizeZeroVector) {
    Vec2f v(0.0f, 0.0f);
    Vec2f normalized = v.normalized();
    EXPECT_FLOAT_EQ(normalized.x, 0.0f);
    EXPECT_FLOAT_EQ(normalized.y, 0.0f);
}

TEST(Vec2Test, Distance) {
    Vec2f v1(1.0f, 2.0f);
    Vec2f v2(4.0f, 6.0f);
    float dist = v1.distance(v2);
    EXPECT_FLOAT_EQ(dist, 5.0f);
}

TEST(Vec2Test, DistanceSquared) {
    Vec2f v1(1.0f, 2.0f);
    Vec2f v2(4.0f, 6.0f);
    float distSq = v1.distanceSquared(v2);
    EXPECT_FLOAT_EQ(distSq, 25.0f);
}

TEST(Vec2Test, Lerp) {
    Vec2f v1(0.0f, 0.0f);
    Vec2f v2(10.0f, 20.0f);
    Vec2f mid = v1.lerp(v2, 0.5f);
    EXPECT_FLOAT_EQ(mid.x, 5.0f);
    EXPECT_FLOAT_EQ(mid.y, 10.0f);
}

TEST(Vec2Test, LerpAtZero) {
    Vec2f v1(2.0f, 3.0f);
    Vec2f v2(10.0f, 20.0f);
    Vec2f result = v1.lerp(v2, 0.0f);
    EXPECT_FLOAT_EQ(result.x, 2.0f);
    EXPECT_FLOAT_EQ(result.y, 3.0f);
}

TEST(Vec2Test, LerpAtOne) {
    Vec2f v1(2.0f, 3.0f);
    Vec2f v2(10.0f, 20.0f);
    Vec2f result = v1.lerp(v2, 1.0f);
    EXPECT_FLOAT_EQ(result.x, 10.0f);
    EXPECT_FLOAT_EQ(result.y, 20.0f);
}

TEST(Vec2Test, DoubleType) {
    Vec2d v(3.0, 4.0);
    double mag = v.magnitude();
    EXPECT_DOUBLE_EQ(mag, 5.0);
}

TEST(Vec2Test, ConstexprOperations) {
    constexpr Vec2f v1(1.0f, 2.0f);
    constexpr Vec2f v2(3.0f, 4.0f);
    constexpr Vec2f sum = v1 + v2;
    constexpr float dot = v1.dot(v2);

    EXPECT_FLOAT_EQ(sum.x, 4.0f);
    EXPECT_FLOAT_EQ(sum.y, 6.0f);
    EXPECT_FLOAT_EQ(dot, 11.0f);
}
