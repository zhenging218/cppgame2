
#include "maths/vector3.hpp"
#include "maths/quaternion.hpp"

#include <cmath>
#include <limits>
#include <numbers>

namespace cppengine {
    namespace {
        constexpr float epsilon = std::numeric_limits<float>::epsilon();
        constexpr float pi = std::numbers::pi;
        constexpr float two_pi = 2 * pi;
        constexpr float half_pi = pi / 2;
    }

    Vector3::Vector3(Quaternion const &rotation) {

        // todo: debug assert that magnitude(rotation) == 1, if not this conversion will be wrong

        float sinr_cosp = 2 * (rotation.w * rotation.i + rotation.j * rotation.k);
        float cosr_cosp = 1 - 2 * (rotation.i * rotation.i + rotation.j * rotation.j);

        float sinp = 2 * (rotation.w * rotation.j - rotation.k * rotation.i);

        float siny_cosp = 2 * (rotation.w * rotation.k + rotation.i * rotation.j);
        float cosy_cosp = 1 - 2 * (rotation.j * rotation.j + rotation.k * rotation.k);

        float abs_sinp = std::abs(sinp);

        // roll, pitch, yaw

        if (abs_sinp < 1.f) {
            x = std::atan2(sinr_cosp, cosr_cosp);
            y = std::asin(sinp);
            z = std::atan2(siny_cosp, cosy_cosp);
        } else {
            // gimbal locked, need to set x = 0 and z = +-2 * atan2(i, w) to unlock it
            // z is +2 if sinp < 1, -2 if sinp >= 1
            x = 0.f;
            y = std::copysignf(half_pi, sinp);
            z = std::remainder((sinp >= 1.f ? -2.f : 2.f) * std::atan2(rotation.i, rotation.w), two_pi);
        }
    }

    Vector3& Vector3::operator+=(Vector3 const& other) {
        x += other.x;
        y += other.y;
        z += other.z;

        return *this;
    }

    Vector3& Vector3::operator-=(Vector3 const& other) {
        x -= other.x;
        y -= other.y;
        z -= other.z;

        return *this;
    }

    Vector3& Vector3::operator*=(float v) {
        x *= v;
        y *= v;
        z *= v;

        return *this;
    }

    Vector3& Vector3::operator/=(float v) {
        x /= v;
        y /= v;
        z /= v;

        return *this;
    }

    Vector3 operator+(Vector3 const& lhs, Vector3 const& rhs) {
        return Vector3{ lhs } += rhs;
    }

    Vector3 operator-(Vector3 const& lhs, Vector3 const& rhs) {
        return Vector3{ lhs } -= rhs;
    }

    Vector3 operator*(Vector3 const& lhs, float v) {
        return Vector3{ lhs } *= v;
    }

    Vector3 operator*(float v, Vector3 const& rhs) {
        return Vector3{ rhs } *= v;
    }

    Vector3 operator/(Vector3 const& lhs, float v) {
        return Vector3{ lhs } /= v;
    }

    bool operator==(Vector3 const& lhs, Vector3 const& rhs) {
        return &lhs == &rhs || std::abs(lhs.x - rhs.x) < epsilon && std::abs(lhs.y - rhs.y) < epsilon && std::abs(lhs.z - rhs.z) < epsilon;
    }

    bool operator!=(Vector3 const& lhs, Vector3 const& rhs) {
        return !(lhs == rhs);
    }

    float dot(Vector3 const& lhs, Vector3 const& rhs) {
        return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
    }

    float magnitude(Vector3 const& v) {
        return std::sqrt(dot(v, v));
    }

    Vector3 normalise(Vector3 const& v) {
        // todo: add debug assert on magnitude(v) > 0
        return Vector3{ v } /= magnitude(v);
    }

    Vector3 cross(Vector3 const& lhs, Vector3 const& rhs) {
        return Vector3{
            lhs.y * rhs.z - lhs.z * rhs.y,
            lhs.z * rhs.x - lhs.x * rhs.z,
            lhs.x * rhs.y - lhs.y * rhs.x
        };
    }
}