#pragma once

#include "freya_physics.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

///---------------------------------------------------------------------------------------------------------------------
/// Consts

/// The maximum degrees the camera can achieve. 
const f32 CAMERA_MAX_DEGREES         = 89.0f;

/// The maximum amount of zoom the camera can achieve.
const f32 CAMERA_MAX_ZOOM            = 180.0f;

/// The maximum amount of corners a camera's frustum can have. 
const u32 CAMERA_FRUSTUM_CORNERS_MAX = 8;

/// Consts
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// 
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// CameraDesc
struct CameraDesc {
  /// The near distance of the camera. 
  ///
  /// @NOTE: This is set to `0.1f` by default.
  f32 near_plane = 0.1f;

  /// The far distance of the camera. 
  ///
  /// @NOTE: This is set to `100.0f` by default.
  f32 far_plane  = 100.0f;

  /// The FOV value of the camera. 
  ///
  /// @NOTE: This is set to `45.0f` by default.
  f32 fov        = 45.0f;

  /// The exposure value of the camera. 
  ///
  /// @NOTE: This is set to `1.0f` by default.
  f32 exposure   = 1.0f;
};
/// CameraDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Camera 
struct Camera {
  f32 fov;
  f32 exposure;

  f32 near_plane, far_plane;
  f32 near_width, near_height;
  f32 aspect;

  Mat4 transform;
  Mat4 view, projection;
  Mat4 view_projection;

  Plane planes[6];
  Vec3 corners[CAMERA_FRUSTUM_CORNERS_MAX];
};
/// Camera 
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Camera functions

/// Check if the given `bounds` is inside the frustum of `camera`. 
FREYA_API bool camera_check_bounds(const Camera& camera, const BoundingBox& bounds);

/// Update the given `camera`'s internals using the given `transform`.
///
/// @NOTE: Make sure to call this when the camera makes _any_ movement.
FREYA_API void camera_update_internals(Camera& camera, const Transform& transform);

/// Turn the given `point` into 2D screen-space coordinates using the configration of 
/// the given `camera`.
FREYA_API Vec2 camera_world_to_screen_space(const Camera& camera, const Vec3& point);

/// Using the given `camera`, convert the screen space `point`, returning back a ray with 
/// the direction and the origin in world space coordinates. 
FREYA_API RayCastDesc camera_screen_to_world_space(const Camera& camera, const Vec2& point);

/// Camera functions
///---------------------------------------------------------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
