#pragma once

#include "freya_noise.h"
#include "freya_timer.h"
#include "freya_camera.h"
#include "freya_physics.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

/// ----------------------------------------------------------------------
/// Forward declarations

struct Animator;
struct AnimatorDesc;

/// Forward declarations
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// EntityID
using EntityID = entt::entity;
/// EntityID
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// EntityWorld
using EntityWorld = entt::registry;
/// EntityWorld
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// Consts

/// Used to indicate an invalid entity ID.
const EntityID ENTITY_NULL = entt::null;

/// Consts
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// Callbacks

/// Called when the timer of `entt` has runout, passing in `user_data`.
using OnTimerRunoutFn = std::function<void(EntityWorld& world, EntityID& entt, void* user_data)>;

/// Called when the physics body of `entt` is collided with `other` in the physics world, 
/// passing in the generated `normal` from the collision, and `user_data`.
using OnCollisionFn = std::function<void(EntityWorld& world, 
                                         EntityID& entt, 
                                         EntityID& other, 
                                         const Vec3& normal, 
                                         void* user_data)>;

/// Called when the physics body of `entt` is hit by a raycast in the physics world, 
/// passing in `point`, `direction` (of the ray), and `user_data`.
using OnRayCastHitFn = std::function<void(EntityWorld& world, 
                                          EntityID& entt, 
                                          const Vec3& point, 
                                          const Vec3& direction, 
                                          void* user_data)>;

/// Called every update frame on `entt` which must have both `CameraControllerComponent`, 
/// and `Camera` components to update the movements of the camera.
using OnCameraControllerMoveFn = std::function<void(EntityWorld& world, EntityID& entt, f32 dt)>;

/// Called every GUI frame on `entt`, passing in `user_data`. 
using OnGuiFn = std::function<void(EntityWorld& world, EntityID& entt, void* user_data)>;

/// Callbacks
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// OcclusionFlag
struct OcclusionFlag {
  // 
  // @NOTE: 
  //
  // Contains nothing except a dummy value, but is given 
  // to entities that are occluded and cannot be seen by the camera.
  //
  i32 __dummy = 0;
};
/// OcclusionFlag
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// EntityDesc
struct EntityDesc {
  Vec3 position = Vec3(0.0f);
  Quat rotation = Quat(1.0f, 0.0f, 0.0f, 0.0f);
  Vec3 scale    = Vec3(1.0f);

  String tag      = "_";
  EntityID parent = ENTITY_NULL;
};
/// EntityDesc
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// SceneComponent
struct SceneComponent {
  String tag      = "_"; 
  EntityID parent = ENTITY_NULL;
  
  Mat4 local_transform = Mat4(1.0f);
  Mat4 world_transform = Mat4(1.0f);  

  BoundingBox bounds = {};
};
/// SceneComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// TimerComponent
struct TimerComponent {
  /// The internal timer that can be used with `timer_*` functions.
  Timer timer; 

  /// The callback that will be initiated when the timer runs out.
  OnTimerRunoutFn runout_func = nullptr;

  /// The internal user data that will be passed to `runout_func` 
  /// upon initiation.
  void* user_data             = nullptr;
};
/// TimerComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// CameraControllerComponent
struct CameraControllerComponent {
  f32 yaw, pitch;
  f32 speed, sensitivity;

  Vec3 offset;

  bool can_update                    = true;
  OnCameraControllerMoveFn move_func = nullptr;
};
/// CameraControllerComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// DirectionalLightComponent
struct DirectionalLightComponent {
  Vec3 direction = Vec3(1.0f);
  Vec3 color     = Vec3(1.0f);

  bool is_active = true;
};
/// DirectionalLightComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// PointLightComponent
struct PointLightComponent {
  Vec3 position  = Vec3(0.0f);
  Vec3 color     = Vec3(1.0f);

  f32 radius   = 2.5f;
  f32 fall_off = 1.0f;
};
/// PointLightComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// SkyboxComponent
struct SkyboxComponent {
  Cubemap cubemap; 
  Vec3 ambient_color;
};
/// SkyboxComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// MeshComponent
struct MeshComponent {
  Mesh mesh;
  Material material;

  bool is_visible = true;
};
/// MeshComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// ModelComponent
struct ModelComponent {
  Model* model = nullptr;
  DynamicArray<EntityID> mesh_ids;
};
/// ModelComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// BillboardComponent
struct BillboardComponent {
  Texture texture = {}; 
  bool is_visible = true;
};
/// BillboardComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// StaticBodyComponent
struct StaticBodyComponent {
  /// The internal handle of the physics body, 
  /// to be used with `physics_body_*` functions.
  PhysicsBodyID body; 

  /// Function pointers that will be called either 
  /// on collision enter or collision exit or raycast hit.
  
  OnCollisionFn enter_func = nullptr;
  OnCollisionFn exit_func  = nullptr;

  OnRayCastHitFn ray_func = nullptr;
};
/// StaticBodyComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// DynamicBodyComponent
struct DynamicBodyComponent {
  /// The internal handle of the physics body, 
  /// to be used with `physics_body_*` functions.
  PhysicsBodyID body; 

  /// Function pointers that will be called either 
  /// on collision enter or collision exit or raycast hit.
  
  OnCollisionFn enter_func = nullptr;
  OnCollisionFn exit_func  = nullptr;

  OnRayCastHitFn ray_func = nullptr;
};
/// DynamicBodyComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// CharacterComponent
struct CharacterComponent {
  /// The internal handle of the character body, 
  /// to be used with `character_body_*` functions.
  CharacterRef character = nullptr; 

  /// Function pointers that will be called either 
  /// on collision enter or collision exit or raycast hit.
  
  OnCollisionFn enter_func = nullptr;
  OnCollisionFn exit_func  = nullptr;

  OnRayCastHitFn ray_func = nullptr;

  /// The max distance between the floor and the character to still
  /// consider the character standing on the floor.
  f32 collision_tolerance  = 0.05f;
};
/// CharacterComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// GUIComponent
struct GUIComponent {
  String name = "";

  OnGuiFn gui_func = nullptr;
  void* user_data  = nullptr;
};
/// GUIComponent
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// EntityWorld functions

/// Clear (and thereby destroy) the given `world` of any 
/// entities and their components.
FREYA_API void entity_world_clear(EntityWorld& world);

/// Update all the components of `world` in a data-oriented manner, using 
/// `delta_time` as the time scale. 
///
/// @NOTE: This function _MUST_ be called only once per frame. 
FREYA_API void entity_world_update(EntityWorld& world, const f32 delta_time);

/// EntityWorld functions
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// EntityID functions

/// Create and return a new entity in the given `world` using the information 
/// given in the passed `desc`.
FREYA_API EntityID entity_create(EntityWorld& world, const EntityDesc& desc);

/// Destroy the given `entt` and remove it and its components from `world`.
FREYA_API void entity_destroy(EntityWorld& world, EntityID& entt);

/// Add a generic component `Comp` with `Args` initialization arguments 
/// to the given `entt` in the respective `world`.
template<typename Comp, typename... Args>
FREYA_API Comp& entity_add_component(EntityWorld& world, EntityID& entt, Args&&... args) {
  return world.emplace<Comp>(entt, std::forward<Args>(args)...);
}

/// Add or replace a generic component `Comp` with `Args` initialization arguments 
/// to the given `entt` in the respective `world`.
template<typename Comp, typename... Args>
FREYA_API Comp& entity_add_or_replace_component(EntityWorld& world, EntityID& entt, Args&&... args) {
  return world.emplace_or_replace<Comp>(entt, std::forward<Args>(args)...);
}

/// A helper function to add a camera to `entt`, using the information in `desc`.
FREYA_API Camera& entity_add_camera(EntityWorld& world, EntityID& entt, const CameraDesc& desc);

/// A helper function to add a camera controller to `entt` using `speed`, `sensitivity`, 
/// `offset`, and `move_func` which will be called every update frame.
FREYA_API CameraControllerComponent& entity_add_camera_controller(EntityWorld& world, 
                                                                  EntityID& entt, 
                                                                  f32 speed, 
                                                                  f32 sensitivity, 
                                                                  const Vec3& offset                        = Vec3(0.0f), 
                                                                  const OnCameraControllerMoveFn& move_func = nullptr);

/// A helper function to add an audio source to `entt`, using the information 
/// in `desc`, and the `audio_buffer_id` as the main buffer.
///
/// @NOTE: The position of the given `desc` will be set inside the function
/// using the current position of `entt`.
/// However, the rest of the memebers of `desc` must be filled by the caller.
FREYA_API AudioSourceID& entity_add_audio_source(EntityWorld& world, 
                                                 EntityID& entt, 
                                                 AudioSourceDesc& desc, 
                                                 const AssetID& audio_buffer_id);

/// A helper function to add a noise generator to `entt`, using the information 
/// in `desc`, mirroring the `noise_generator_create` function.
FREYA_API NoiseGenerator* entity_add_noise_generator(EntityWorld& world, EntityID& entt, const NoiseGeneratorDesc& desc);

/// A helper function to add a timer component to `entt`, using the given `desc`,
/// mirroring the `timer_create` function, and the `runout_func` and `user_data`.
FREYA_API TimerComponent& entity_add_timer(EntityWorld& world, 
                                           EntityID& entt, 
                                           const TimerDesc& desc, 
                                           const OnTimerRunoutFn& runout_func, 
                                           void* user_data = nullptr);

/// A helper function to add an animation component to `entt`, using the given 
/// `desc`, mirroring the `animator_create` function.
FREYA_API Animator& entity_add_animator(EntityWorld& world, EntityID& entt, const AnimatorDesc& desc);

/// A helper function to add a directional light component to `entt`, using the given `direction`, `color`, `active`. 
FREYA_API DirectionalLightComponent& entity_add_directional_light(EntityWorld& world, 
                                                                  EntityID& entt, 
                                                                  const Vec3& direction, 
                                                                  const Vec3& color = Vec3(1.0f), 
                                                                  bool active       = true);

/// A helper function to add a point light component to `entt`, using the given, `color, 
/// `radius`, and `fall_off`. 
FREYA_API PointLightComponent& entity_add_point_light(EntityWorld& world, 
                                                      EntityID& entt, 
                                                      const Vec3& color = Vec3(1.0f), 
                                                      f32 radius        = 2.5f, 
                                                      f32 fall_off      = 1.0f);

/// A helper function to add a skybox component to `entt`, using the 
/// given `cubemap_id` and `ambient_color`.
FREYA_API SkyboxComponent& entity_add_skybox(EntityWorld& world, 
                                             EntityID& entt, 
                                             const AssetID& cubemap_id, 
                                             const Vec3& ambient_color = Vec3(1.0f));

/// A helper function to add a mesh component to `entt`, using the 
/// given `mesh_id` and `material_id`.
FREYA_API MeshComponent& entity_add_mesh(EntityWorld& world, 
                                         EntityID& entt, 
                                         const AssetID& mesh_id, 
                                         const AssetID& material_id = {});

/// A helper function to add a model component to `entt`, using the given `model_id`.
FREYA_API ModelComponent& entity_add_model(EntityWorld& world, EntityID& entt, const AssetID& model_id);

/// A helper function to add a billboard component to `entt`, using the given
/// `texture_id` to give to the render command.
FREYA_API BillboardComponent& entity_add_billboard(EntityWorld& world, 
                                                   EntityID& entt, 
                                                   const AssetID& texture_id);

/// A helper function to add a static body to `entt`, using the information 
/// in `desc`, and `enter_func`, and `exit_func`, to call later on collision events. 
///
/// @NOTE: The position, rotation, type, and user data of the given `desc` will be
/// set inside the function using the transform of `entt` and its ID respectively.
/// The type, too, will be set as `PHYSICS_BODY_STATIC`.
/// However, the rest of the memebers of `desc` must be filled by the caller.
FREYA_API StaticBodyComponent& entity_add_static_body(EntityWorld& world, 
                                                      EntityID& entt, 
                                                      PhysicsBodyDesc& desc, 
                                                      const OnCollisionFn& enter_func = nullptr, 
                                                      const OnCollisionFn& exit_func  = nullptr, 
                                                      const OnRayCastHitFn& ray_func  = nullptr);

/// A helper function to add a dynamic body to `entt`, using the information 
/// in `desc`, and `enter_func`, and `exit_func`, to call later on collision events. 
///
/// @NOTE: The position, rotation, and user data of the given `desc` will be
/// set inside the function using the transform of `entt` and its ID respectively.
/// However, the rest of the memebers of `desc` must be filled by the caller.
///
/// Important to note that the type of the body MUST be either `PHYSICS_BODY_DYNAMIC` or `PHYSICS_BODY_KINEMATIC`.
FREYA_API DynamicBodyComponent& entity_add_dynamic_body(EntityWorld& world, 
                                                        EntityID& entt, 
                                                        PhysicsBodyDesc& desc, 
                                                        const OnCollisionFn& enter_func = nullptr, 
                                                        const OnCollisionFn& exit_func  = nullptr, 
                                                        const OnRayCastHitFn& ray_func  = nullptr);

/// A helper function to add a character body to `entt`, using the information 
/// in `desc` with `collision_tolerance` to use every character update, and 
/// `enter_func` and `exit_func` to call later on collision events. 
///
/// @NOTE: The position, rotation, and user data of the given `desc` will be
/// set inside the function using the transform of `entt` and its ID respectively.
/// However, the rest of the memebers of `desc` must be filled by the caller.
FREYA_API CharacterComponent& entity_add_character_body(EntityWorld& world, 
                                                        EntityID& entt, 
                                                        CharacterBodyDesc& desc, 
                                                        const OnCollisionFn& enter_func = nullptr, 
                                                        const OnCollisionFn& exit_func  = nullptr, 
                                                        const OnRayCastHitFn& ray_func  = nullptr,
                                                        f32 collision_tolerance         = 0.05f);

/// A helper function to add a GUI component to `entt`, calling `gui_func` with a `name` section every 
/// GUI frame and passing in `user_data`.
FREYA_API GUIComponent& entity_add_gui(EntityWorld& world, 
                                       EntityID& entt, 
                                       const String& name,
                                       const OnGuiFn& gui_func,
                                       void* user_data = nullptr);

/// A helper function to call the on enter collision function for the given `entt` if it's available, 
/// passing in `other` and `normal`, and returning `true` if the function was successfully called, and `false` otherwise.
FREYA_API bool entity_on_collision_enter(EntityWorld& world, EntityID& entt, EntityID& other, const Vec3& normal, void* user_data);

/// A helper function to call the on exit collision function for the given `entt` if it's available, 
/// passing in `other` and `normal`, and returning `true` if the function was successfully called, and `false` otherwise.
FREYA_API bool entity_on_collision_exit(EntityWorld& world, EntityID& entt, EntityID& other, const Vec3 normal, void* user_data);

/// A helper function to call the on raycast function for the given `entt` if it's available, 
/// passing in `entt`, `point`, `direction`, and `user_data`, and returning 
/// `true` if the function was successfully called, and `false` otherwise.
FREYA_API bool entity_on_raycast_hit(EntityWorld& world, 
                                     EntityID& entt, 
                                     const Vec3& point, 
                                     const Vec3& direction, 
                                     void* user_data);

/// A helper function that models a free camera controller.
FREYA_API void entity_free_camera_controller_func(EntityWorld& world, EntityID& entt, f32 dt);

/// A helper function that models a FPS camera controller.
FREYA_API void entity_fps_camera_controller_func(EntityWorld& world, EntityID& entt, f32 dt);

/// A helper function to toggle the active status of the `CameraControllerComponent` that is attached to the given `entt`.
FREYA_API void entity_camera_controller_toggle_active(EntityWorld& world, EntityID& entt);

/// Retrieve a reference to a generic component `Comp` from `entt` that lives in the given `world`.
///
/// @NOTE: It is often advised to first use `entity_has_component` to first check 
/// if the given `entt` has that component in the first place.
template<typename Comp>
FREYA_API Comp& entity_get_component(EntityWorld& world, EntityID& entt) {
  return world.get<Comp>(entt);
}

/// Retrieve a const reference to a generic component `Comp` from `entt` that lives in the given `world`.
///
/// @NOTE: It is often advised to first use `entity_has_component` to first check 
/// if the given `entt` has that component in the first place.
template<typename Comp>
FREYA_API const Comp& entity_get_component_const(const EntityWorld& world, const EntityID& entt) {
  return world.get<Comp>(entt);
}

/// Return true if the given `Comp` component type currently exists in 
/// the given `entt` that lives in `world`.

template<typename Comp>
FREYA_API bool entity_has_component(EntityWorld& world, EntityID& entt) {
  return world.any_of<Comp>(entt);
}

template<typename Comp>
FREYA_API bool entity_has_component(const EntityWorld& world, const EntityID& entt) {
  return world.any_of<Comp>(entt);
}

/// EntityID functions
/// ----------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
