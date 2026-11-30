#include "freya_render.h"
#include "freya_input.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

///---------------------------------------------------------------------------------------------------------------------
/// PlaneType
enum PlaneType {
  PLANE_TOP, 
  PLANE_BOTTOM,
  PLANE_LEFT, 
  PLANE_RIGHT,
  PLANE_NEAR, 
  PLANE_FAR,
};
/// PlaneType
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// CameraBasis
struct CameraBasis {
  Vec3 right; 
  Vec3 up; 
  Vec3 front;

  f32 half_tan;
};
/// CameraBasis
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Private functions

static void update_camera_basis(Camera& camera, CameraBasis& out_basis) {
  // Calculate the height and width of the near plane  

  out_basis.half_tan = (f32)freya::tan(FREYA_TO_RADIANS(camera.fov) / 2.0f);

  camera.near_height = camera.near_plane  * out_basis.half_tan; 
  camera.near_width  = camera.near_height * camera.aspect;

  // Get the required vectors 

  out_basis.right =  Vec3(camera.view[0][0], camera.view[1][0], camera.view[2][0]);
  out_basis.up    =  Vec3(camera.view[0][1], camera.view[1][1], camera.view[2][1]);
  out_basis.front = -Vec3(camera.view[0][2], camera.view[1][2], camera.view[2][2]);
}

static void update_camera_corners(Camera& camera, const CameraBasis& basis, const Transform& transform) {
  // Calculate the 8 corners of the camera 

  f32 dist[2] = {camera.near_plane, camera.far_plane};
  for(sizei i = 0; i < 2; i++) {
    Vec3 center = transform._position + (basis.front * dist[i]);

    f32 height = dist[i] * basis.half_tan;
    f32 width  = dist[i] * basis.half_tan * camera.aspect;

    camera.corners[i * 4 + 0] = center - basis.right * width - basis.up * height;
    camera.corners[i * 4 + 1] = center + basis.right * width - basis.up * height;
    camera.corners[i * 4 + 2] = center + basis.right * width + basis.up * height;
    camera.corners[i * 4 + 3] = center - basis.right * width + basis.up * height;
  }
}

/// Private functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Camera functions

bool camera_check_bounds(const Camera& camera, const BoundingBox& bounds) {
  bool result = true;

  // Go through each plane and check against the bounds
  //
  // @NOTE: The code here was taken from the source below: 
  // https://github.com/Angelo1211/HybridRenderingEngine/blob/master/src/geometry.cpp
  //

  for(sizei i = 0; i < 6; i++) {
    // Check against each corner of the box
    
    i32 out = 0; 

    out += ((plane_get_distance(camera.planes[i], bounds.min) < 0.0f) ? 1 : 0);
    out += ((plane_get_distance(camera.planes[i], Vec3(bounds.max.x, bounds.min.y, bounds.min.z)) < 0.0f) ? 1 : 0);
    out += ((plane_get_distance(camera.planes[i], Vec3(bounds.min.x, bounds.max.y, bounds.min.z)) < 0.0f) ? 1 : 0);
    out += ((plane_get_distance(camera.planes[i], Vec3(bounds.max.x, bounds.max.y, bounds.min.z)) < 0.0f) ? 1 : 0);
    out += ((plane_get_distance(camera.planes[i], Vec3(bounds.min.x, bounds.min.y, bounds.max.z)) < 0.0f) ? 1 : 0);
    out += ((plane_get_distance(camera.planes[i], Vec3(bounds.max.x, bounds.min.y, bounds.max.z)) < 0.0f) ? 1 : 0);
    out += ((plane_get_distance(camera.planes[i], Vec3(bounds.min.x, bounds.max.y, bounds.min.z)) < 0.0f) ? 1 : 0);
    out += ((plane_get_distance(camera.planes[i], bounds.max) < 0.0f) ? 1 : 0);

    // Check if we missed any corners

    if (out != 8) {
      continue;
    }

    // We missed every single one!
    
    result = false; 
    break;
  }

  // Done!
  return result;
}

void camera_update_internals(Camera& camera, const Transform& transform) {
  // Update the basis of the camera
  
  CameraBasis basis;
  update_camera_basis(camera, basis);
  
  // Get the world-space center points of the near and far planes 

  Vec3 near_center = transform._position + basis.front * camera.near_plane;
  Vec3 far_center  = transform._position + basis.front * camera.far_plane;

  // 
  // Calculate the planes 
  //

  Vec3 point, normal;

  // Near and far 
  
  plane_create(camera.planes[PLANE_NEAR], basis.front, near_center);
  plane_create(camera.planes[PLANE_FAR], -basis.front, far_center);

  // Top 

  point  = near_center + basis.up * camera.near_height; 
  normal = vec3_cross(vec3_normalize(point - transform._position), basis.right); 

  plane_create(camera.planes[PLANE_TOP], normal, point);

  // Bottom

  point  = near_center - basis.up * camera.near_height; 
  normal = vec3_cross(basis.right, vec3_normalize(point - transform._position)); 

  plane_create(camera.planes[PLANE_BOTTOM], normal, point);

  // Left

  point  = near_center - basis.right * camera.near_width; 
  normal = vec3_cross(vec3_normalize(point - transform._position), basis.up); 

  plane_create(camera.planes[PLANE_LEFT], normal, point);
  
  // Right

  point  = near_center + basis.right * camera.near_width; 
  normal = vec3_cross(basis.up, vec3_normalize(point - transform._position)); 

  plane_create(camera.planes[PLANE_RIGHT], normal, point);

  // Update the corners of the camera 
  update_camera_corners(camera, basis, transform);
}

Vec2 camera_world_to_screen_space(const Camera& camera, const Vec3& point) {
  // Get the window size
 
  Window* window    = renderer_get_window();
  IVec2 window_size = window_get_size(window);

  // Transform the given position to NDC

  Vec4 clip_pos = Vec4(point, 1.0f);
  clip_pos      = camera.view_projection * clip_pos;

  Vec3 ndc = Vec3(clip_pos) / clip_pos.w;

  // Convert the NDC coordinates into pixels 

  Vec2 result; 

  result.x = (ndc.x * 0.5f + 0.5f) * window_size.x;
  result.y = (1.0f - (ndc.y * 0.5f + 0.5f)) * window_size.y;

  // Done! 
  return result;
}

RayCastDesc camera_screen_to_world_space(const Camera& camera, const Vec2& point) {
  // Get the window size
 
  Window* window    = renderer_get_window();
  IVec2 window_size = window_get_size(window);

  // Converting the given position to NDC coords
  
  Vec2 ndc_coords = Vec2((point.x / window_size.x - 0.5f) * 2.0f, 
                         (point.y / window_size.y - 0.5f) * 2.0f);

  // "Unprojecting" the NDC coords and bringing it back to view space 
  // to get the near and far planes.

  Mat4 inv_proj = mat4_inverse(camera.view_projection);

  Vec4 near_point = inv_proj * Vec4(ndc_coords.x, -ndc_coords.y, -1.0f, 1.0f);
  Vec4 far_point  = inv_proj * Vec4(ndc_coords.x, -ndc_coords.y,  1.0f, 1.0f);

  near_point /= near_point.w;
  far_point  /= far_point.w;

  // Convert whatever is up there to a ray

  return RayCastDesc {
    .origin    = Vec3(camera.transform[3]),
    .direction = vec3_normalize(Vec3(far_point - near_point)),
    .distance  = 1000000.0f,
  };
}

/// Camera functions
///---------------------------------------------------------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
