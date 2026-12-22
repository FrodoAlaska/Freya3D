#include "freya_math.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

/// ----------------------------------------------------------------------
/// Quat functions

Quat quat_identity() {
  return Quat(1.0f, 0.0f, 0.0f, 0.0f);
}

const f32 quat_dot(const Quat& q1, const Quat& q2) {
  return glm::dot(q1, q2);
}

const Quat quat_normalize(const Quat& q) {
  return glm::normalize(q);
}

const Quat quat_lerp(const Quat& start, const Quat& end, const f32 amount) {
  return glm::lerp(start, end, amount);
}

const Quat quat_slerp(const Quat& start, const Quat& end, const f32 amount) {
  return glm::slerp(start, end, amount);
}

const Quat quat_set_mat3(const Mat3& mat) {
  return glm::quat_cast(mat);
}

const Quat quat_set_mat4(const Mat4& mat) {
  return glm::quat_cast(mat);
}

const Quat quat_angle_axis(const Vec3& axis, const f32 angle) {
  return glm::angleAxis(angle, axis);
}

const Quat quat_look_at(const Vec3& direction, const Vec3& up) {
  return glm::quatLookAt(direction, up);
}

const Mat3 quat_to_mat3(const Quat& q) {
  return glm::mat3_cast(q);
}

const Mat4 quat_to_mat4(const Quat& q) {
  return glm::mat4_cast(q);
}

const Vec3 quat_to_euler(const Quat& q) {
  return glm::eulerAngles(q);
}

bool quat_is_equal(const Quat& q1, const Quat& q2) {
  return (q1.x == q2.x) && (q1.y == q2.y) && (q1.z == q2.z) && (q1.w == q2.w);
}

/// Quat functions
/// ----------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
