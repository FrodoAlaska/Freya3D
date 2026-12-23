#pragma once

#include "freya_math.h"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Character/Character.h>

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

///---------------------------------------------------------------------------------------------------------------------
/// Consts 

/// The default maximum number of bodies a world can have. 
///
/// @NOTE: This value will be set as a default in the `PhysicsWorldDesc` 
/// upon the creation of the physics world.
const u32 PHYSICS_DEFAULT_MAX_BODIES              = 2048;

/// The default maximum number of body pairs to process at a time. 
///
/// @NOTE: This value will be set as a default in the `PhysicsWorldDesc` 
/// upon the creation of the physics world.
const u32 PHYSICS_DEFAULT_MAX_BODY_PAIRS          = 10240;

/// The default maximum number of constraints a world can have. 
///
/// @NOTE: This value will be set as a default in the `PhysicsWorldDesc` 
/// upon the creation of the physics world.
const u32 PHYSICS_DEFAULT_MAX_CONTACT_CONSTRAINTS = 10240;

/// A value to indicate an invalid ID for any physics object.
const u32 PHYSICS_ID_INVALID = ((u32)-1);

/// Consts 
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// PhysicsBroadPhaseLayer
enum PhysicsBroadPhaseLayer {
  /// The broad phase layer where all static bodies will live.
  PHYSICS_BROAD_PHASE_LAYER_STATIC  = 0,
  
  /// The broad phase layer where all dynamic bodies will live.
  PHYSICS_BROAD_PHASE_LAYER_DYNAMIC,

  /// The maximum number of broad phase layers that 
  /// currently can be used.
  PHYSICS_BROAD_PHASE_LAYERS_MAX,
};
/// PhysicsBroadPhaseLayer
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// PhysicsObjectLayer
enum PhysicsObjectLayer {
  /// This flag indicates a "none" layer, 
  /// which can be used to disable collisions 
  /// with certain layers in the layers matrix.
  PHYSICS_OBJECT_LAYER_NONE = 0,
  
  /// Physics layers for objects that collides with both 
  /// the STATIC and DYNAMIC broad phase layers.
  
  PHYSICS_OBJECT_LAYER_0,
  PHYSICS_OBJECT_LAYER_1,
  PHYSICS_OBJECT_LAYER_2,
  PHYSICS_OBJECT_LAYER_3,
  PHYSICS_OBJECT_LAYER_4,
  PHYSICS_OBJECT_LAYER_5,

  /// Physics layers for objects that collides with  
  /// the _only_ STATIC broad phase layer.
  
  PHYSICS_OBJECT_LAYER_6,
  PHYSICS_OBJECT_LAYER_7,
  
  /// Physics layers for objects that collides with  
  /// the _only_ DYNAMIC broad phase layer.
  
  PHYSICS_OBJECT_LAYER_8,
  PHYSICS_OBJECT_LAYER_9,

  /// The maximum number of layers that currently 
  /// can be used.
  PHYSICS_OBJECT_LAYERS_MAX,
};
/// PhysicsObjectLayer
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// PhysicsBodyType
enum PhysicsBodyType {
  /// Indicates to a physics body to be static, 
  /// completely unmoving, even by external forces.
  PHYSICS_BODY_STATIC, 

  /// Indicates to a physics body to be dynmaic. 
  /// Affected by all forces. 
  PHYSICS_BODY_DYNAMIC, 

  /// Indicates to a physics body to be kinematic. 
  /// Not affected by external forces, but movable.
  PHYSICS_BODY_KINEMATIC, 
};
/// PhysicsBodyType
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// GroundState
enum GroundState {
  /// A value indicating a character is 
  /// currently touching a ground surface.
  GROUND_STATE_ON_GROUND = 0, 

  /// A value indicating a character is 
  /// currently touching a steep surface.
  GROUND_STATE_ON_STEEP_GROUND, 

  /// A value indicating a character is 
  /// on touching a surface but is not 
  /// supported by it and should fall.
  GROUND_STATE_NOT_SUPPORTED, 

  /// A value indicating a character is currently 
  /// not touching anything and is falling.
  GROUND_STATE_IN_AIR,
};
/// GroundState
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// PhysicsBodyID
using PhysicsBodyID      = JPH::BodyID;
/// PhysicsBodyID
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// ColliderRef
using ColliderRef        = JPH::Ref<JPH::Shape>;
/// ColliderRef
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// ColliderRef
using ColliderRefConst   = JPH::RefConst<JPH::Shape>;
/// ColliderRef
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// CharacterRef
using CharacterRef       = JPH::Ref<JPH::Character>;
/// Character
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// PhysicsBatchHandle
using PhysicsBatchHandle = void*;
/// PhysicsBatchHandle
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// AABox
struct AABox {
  Vec3 min = Vec3(0.0f);
  Vec3 max = Vec3(0.0f);
};
/// AABox
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// CollisionData
struct CollisionData {
  /// The physics body that were involved in the collision.
  
  PhysicsBodyID body1;
  PhysicsBodyID body2; 

  /// An offset to which all contacts are relative to.
  Vec3 base_offset      = Vec3(0.0f);
  
  /// The world space normal generated from the collision. 
  Vec3 normal           = Vec3(0.0f);

  /// The penetration depth of the collision,
  /// that is by how much both bodies were touching. 
  f32 penetration_depth = 0.0f;
};
/// CollisionData
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// RayCastDesc
struct RayCastDesc {
  /// The starting point of the ray.
  Vec3 origin    = Vec3(0.0f); 

  /// The direction which the ray will be pointing towards.
  Vec3 direction = Vec3(0.0f);

  /// The distance of the ray towards `direction`.
  ///
  /// @NOTE: If you wanted to simulate an "infinite" ray, 
  /// simply make this number large, i.e `100000000.0f`.
  f32 distance   = 1.0f;

  /// The broad phase layer that the ray will be generated in.
  PhysicsBroadPhaseLayer broad_phase_layer = PHYSICS_BROAD_PHASE_LAYER_DYNAMIC;

  /// The ray will only collide with objects in this layer.
  PhysicsObjectLayer object_layer          = PHYSICS_OBJECT_LAYER_0;
};
/// RayCastDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// RayCastResult
struct RayCastResult {
  /// The body that was hit by the ray.
  PhysicsBodyID body  = {};

  /// The exact point in world space of the hit point.
  Vec3 point          = Vec3(0.0f);

  /// The original direction of the ray that hit the body. 
  Vec3 ray_direction  = Vec3(0.0f);
};
/// RayCastResult
///---------------------------------------------------------------------------------------------------------------------
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// PhysicsLayersMatrix
using PhysicsLayersMatrix = PhysicsObjectLayer[PHYSICS_OBJECT_LAYERS_MAX][PHYSICS_OBJECT_LAYERS_MAX];
/// PhysicsLayersMatrix
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// PhysicsWorldDesc
struct PhysicsWorldDesc {
  /// The maximum number of bytes allowed to be allocated 
  /// in the physics world. 
  ///
  /// @NOTE: By default, this value is set to `MiB(10)`.
  sizei allocater_size = MiB(10);

  /// The maximum number of physics jobs allowed in the simulation.
  ///
  /// @NOTE: By default, this value is set to `256`.
  u32 max_jobs     = 256; 

  /// The maximum number of memory barriers allowed in the simulation.
  ///
  /// @NOTE: By default, this value is set to `16`.
  u32 max_barriers = 16;

  /// The maximum number of threads allowed in the simulation.
  ///
  /// @NOTE: By default, this value is set to `-1`, 
  /// which will let the physics world decide how many threads to use.
  i32 max_threads  = -1;
  
  /// The maximum number of body mutexes allowed in the simulation.
  ///
  /// @NOTE: By default, this value is set to `0`, 
  /// which will let the physics world decide how many to use.
  u32 max_mutexes  = 0;
  
  /// The maximum number of bodies allowed in the simulation.
  ///
  /// @NOTE: By default, this value is set to `PHYSICS_DEFAULT_MAX_BODIES`. 
  u32 max_bodies              = PHYSICS_DEFAULT_MAX_BODIES;
  
  /// The maximum number of body pairs to process at a time.
  ///
  /// @NOTE: By default, this value is set to `PHYSICS_DEFAULT_MAX_BODY_PAIRS`. 
  u32 max_body_pairs          = PHYSICS_DEFAULT_MAX_BODY_PAIRS;
  
  /// The maximum number of contact constraints to process at a time.
  ///
  /// @NOTE: By default, this value is set to `PHYSICS_DEFAULT_MAX_CONTACT_CONSTRAINTS`. 
  u32 max_contact_constraints = PHYSICS_DEFAULT_MAX_CONTACT_CONSTRAINTS;

  /// A layer matrix determining the collision relationship each layer has with the each other. 
  ///
  /// @NOTE: By default, all entries in the matrix are set to `PHYSICS_OBJECT_LAYER_NONE`
  PhysicsLayersMatrix layers_matrix; 

  /// The initial gravity of the simulation. 
  /// This value can later be changed using the 
  /// `physics_world_set_gravity` function.
  /// 
  /// @NOTE: By default, this value is set to `Vec3(0.0f, -9.81f, 0.0f)`. 
  Vec3 gravity = Vec3(0.0f, -9.81f, 0.0f);
};
/// PhysicsWorldDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// PhysicsBodyDesc
struct PhysicsBodyDesc {
  /// The starting position of the physics body.
  Vec3 position;
  
  /// The starting rotation of the physics body.
  Quat rotation;
  
  /// The starting body type of the physics body.
  PhysicsBodyType type;
  
  /// The object layer which this body will live in.
  PhysicsObjectLayer layers;
 
  /// The pre-created collider to assign to this body.
  ColliderRef collider;

  /// The starting restitution of the physics body.
  /// Make sure to set this value between a range of `[0, 1]`. 
  ///
  /// @NOTE: This value is set to `0.1f` by default.
  f32 restitution            = 0.1f;

  /// The starting friction of the physics body.
  /// Make sure to set this value between a range of `[0, 1]`. 
  ///
  /// @NOTE: This value is set to `0.0f` by default.
  f32 friction               = 0.0f;

  /// The starting factor which will determine by 
  /// how much the physics body is affected by gravity. 
  /// Make sure to set this value between a range of `[0, 1]`. 
  ///
  /// @NOTE: This value is set to `1.0f` by default.
  f32 gravity_factor         = 1.0f;

  /// User-specific data to keep in the physics body 
  /// for later retrieval.
  u64 user_data              = 0;

  /// If this flag is set to `true`, the body will 
  /// act as a sensor, which will detect collisions 
  /// but never resolve them. Effectively, using it 
  /// as a trigger.
  ///
  /// @NOTE: By default, this value is set to `false`.
  bool is_sensor             = false;    

  /// Indicates to the physics engine that extra effort 
  /// is allocated to remove ghost contacts,
  /// or collisions with internal edges. It is more 
  /// expensive, however, so be cautious whilst using it.
  ///
  /// @NOTE: By default, this value is set to `false`.
  bool internal_edge_removal = false;
};
/// PhysicsBodyDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// BoxColliderDesc
struct BoxColliderDesc {
  Vec3 half_size = Vec3(0.0f);
};
/// BoxColliderDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// SphereColliderDesc
struct SphereColliderDesc {
  f32 radius = 0.0f;
};
/// SphereColliderDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// CapsuleColliderDesc 
struct CapsuleColliderDesc {
  f32 half_height = 0.0f;
  f32 radius      = 0.0f;
};
/// CapsuleColliderDesc 
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// ConvexHullColliderDesc
struct ConvexHullColliderDesc {
  DynamicArray<Vec3> points;
};
/// ConvexHullColliderDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// ColliderCompoundDesc
struct ColliderCompoundDesc {
  /// The collider's position relative to the body's center 
  Vec3 position = Vec3(0.0f);

  /// The collider's rotation relative to the body's rotation 
  Quat rotation = quat_identity();
};
/// ColliderCompoundDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// CharacterBodyDesc
struct CharacterBodyDesc {
  /// The starting position of the character.
  Vec3 position;
  
  /// The starting rotation of the character.
  Quat rotation;
  
  /// The object layer which the character will live in.
  PhysicsObjectLayer layer; 
 
  /// The pre-created collider to assign to this body.
  ColliderRef collider;

  /// Determines the maximum angle (in radians) of 
  /// slope which is allowed to be climbed by the character. 
  /// Any value beyond this member will make the character slide.
  ///
  /// @NOTE: This value is set to `0.872665f` (or `50.0f` in degrees) by default.
  f32 max_slope_angle = (50.0f * DEG2RAD);
  
  /// The mass of the character's body. 
  ///
  /// @NOTE: This value is set to `80.0f` by default.
  f32 mass            = 80.0f;
  
  /// The starting friction of the character body.
  /// Make sure to set this value between a range of `[0, 1]`. 
  ///
  /// @NOTE: This value is set to `0.5f` by default.
  f32 friction        = 0.5f;

  /// The starting factor which will determine by 
  /// how much the physics body is affected by gravity. 
  /// Make sure to set this value between a range of `[0, 1]`. 
  ///
  /// @NOTE: This value is set to `1.0f` by default.
  f32 gravity_factor  = 1.0f;

  /// The axis that will represent the character's up direction. 
  /// This will be used to detemine slopes, ground surfaces, and so on.
  ///
  /// @NOTE: This value is set to `Vec3(0.0f, 1.0f, 0.0f)` by default.
  Vec3 up_axis        = Vec3(0.0f, 1.0f, 0.0f);

  /// User-specific data to keep in the physics body 
  /// for later retrieval.
  u64 user_data       = 0;
};
/// CharacterBodyDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Physics world functions

/// Initialize the physics world with the given information in the given `desc`.
FREYA_API void physics_world_init(const PhysicsWorldDesc& desc);

/// Shutdown the physics world, reclaiming any allocated memory in the process.
FREYA_API void physics_world_shutdown();

/// Step through the physics simulation every frame, using the given `collision_steps`.
///
/// The `collision_steps` parametar determines the number of iterations to go through a "physics step", 
/// which consists of collision detection followed by numerical integration.
/// The higher the value, the more accurate the physics is, but the more performance will suffer.
///
/// @NOTE: The `collision_steps` parametar is set to `1` by default.
FREYA_API void physics_world_step(i32 collision_steps = 1);

/// Optimize the broadphase of the physics system. This call is only needed if 
/// a batch of bodies have been added to the world prior to `physics_world_step`.
///
/// @NOTE: Do _NOT_ call this every frame. Only call it once when a batch of bodies 
/// have been added. That's it.
FREYA_API void physics_world_optimize_broadphase();

/// Create and allocate a physics body using the information provided in the given `desc`, 
/// returning back a valid `PhysicsBodyID` to be used later.
FREYA_API PhysicsBodyID physics_world_create_body(const PhysicsBodyDesc& desc);

/// Add a previously-created physics body `body` to the physics world. The `is_active` parametar
/// indicates whether to wake the body upon addition or not.
FREYA_API void physics_world_add_body(const PhysicsBodyID& body, bool is_active = true);

/// Add a previously-created character body `character` to the physics world. The `is_active` parametar
/// indicates whether to wake the body upon addition or not.
FREYA_API void physics_world_add_character(const CharacterRef character, bool is_active = true);

/// Combines the `physics_world_create_body` and `physics_world_add_body` functions into one for convenience.
FREYA_API PhysicsBodyID physics_world_create_and_add_body(const PhysicsBodyDesc& desc, bool is_active = true);

/// Prepare a `bodies` to be created, and return a `PhysicsBatchHandle` to give 
/// to either `physics_world_finalize_bodies` or `physics_world_abort_bodies`.
FREYA_API PhysicsBatchHandle physics_world_prepare_bodies(const DynamicArray<PhysicsBodyID>& bodies);

/// Finalize the `batch_handle` prepare process, with the given `bodies` array. 
/// In addition, `is_active` indicates whether to wake the bodies upon addition or not.
///
/// @NOTE: Please make sure that the `bodies` was not modiefied in any way after the `physics_world_prepare_bodies`
/// function call. It _MUST_ be the same. 
FREYA_API void physics_world_finalize_bodies(const DynamicArray<PhysicsBodyID>& bodies, 
                                             PhysicsBatchHandle batch_handle, 
                                             bool is_active = true);

/// Abort the `batch_handle` prepare process, with the given `bodies`. 
/// After this function is called the `batch_handle` will be invalidated.
FREYA_API void physics_world_abort_bodies(const DynamicArray<PhysicsBodyID>& bodies, PhysicsBatchHandle batch_handle);

/// Remove the given `body` from the physics world.
///
/// @NOTE: Make sure to call `physics_world_destroy_body` to remove 
/// the body from the world completely.
FREYA_API void physics_world_remove_body(PhysicsBodyID& body);

/// Destroy the given `body`, deallocating any memory and disabling it in the world. 
///
/// @NOTE: Make sure to call `physics_world_remove_body` _before_ this function.
FREYA_API void physics_world_destroy_body(PhysicsBodyID& body);

/// Combines the `physics_world_destroy_body` and `physics_world_remove_body` functions into one for convenience.
FREYA_API void physics_world_remove_and_destroy_body(PhysicsBodyID& body);

/// Remove the given `character` from the physics world.
///
/// @NOTE: Make sure to call `character_body_destroy` beforhand 
/// to remove the character completely.
FREYA_API void physics_world_remove_character(CharacterRef character);

/// Cast a ray using the information provided by `cast_desc` into the world, 
/// returning the success status and writing back the results to `out_result` upon 
/// any and successful intersections. 
///
/// Casting a ray in the broad phase will test against the AABB of the bodies, and not the shapes. 
/// This is good for fast ray casts, where accuracy of the exact shape is not important.
FREYA_API bool physics_world_broad_phase_cast_ray(const RayCastDesc& cast_desc, DynamicArray<RayCastResult>& out_results);

/// Similar to the `physics_world_broadphase_cast_ray`, but casts the ray in the 
/// narrow phase, which is very accurate when it comes to exact shapes of the bodies. 
///
/// Unlike, `physics_world_broad_phase_cast_ray`, though, this function returns the closest 
/// and immediate shape that was hit by the ray, and writes its result back to `out_result`.
FREYA_API bool physics_world_narrow_phase_cast_ray(const RayCastDesc& cast_desc, RayCastResult& out_result);

/// When safe mode is on, the physics world will access the bodies in a 
/// multithreaded-fashion, making sure to surround the body access functions 
/// with mutex locks. 
///
/// Otherwise, the physics world will not have this thread-safe accessing.
///
/// @WARNING: You _MUST_ first turn safe mode off when accessing bodies 
/// from events and then turn it back on when you're done. Otherwise, the 
/// physics world will assert and crash the program.
FREYA_API void physics_world_set_safe_mode(bool safe);

/// Set the gravity of the physics world to the given `gravity`.
FREYA_API void physics_world_set_gravity(const Vec3& gravity);

/// Set the fixed timestep of the physics engine. 
///
/// @NOTE: This will influence the speed of the physics simulation.
/// By default, it is set to `1.0f`.
FREYA_API void physics_world_set_fixed_timestep(f32 timestep);

/// Set the internal collision relationship between the layers.
FREYA_API void physics_world_set_layers_matrix(PhysicsLayersMatrix matrix);

/// Retrieve the current gravity value of the physics world.
FREYA_API Vec3 physics_world_get_gravity();

/// Retrieve the current set fixed timestep of the physics engine.
FREYA_API f32 physics_world_get_fixed_timestep();

/// Toggle "pause" mode either on or off, depending on the current state. 
/// Pause mode will simply stop updating the physics world, which prompts 
/// all the bodies to stop simulating physics.
FREYA_API void physics_world_toggle_paused();

/// Retrieve the current pause state of the physics world.
FREYA_API bool physics_world_is_paused();

/// Physics world functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Physics body functions

/// Set the position of the given `body` to `position`.
/// The `activate` flag indicates whether to wake the body after this operation or not.
FREYA_API void physics_body_set_position(PhysicsBodyID& body, const Vec3& position, bool activate = true);

/// Set the rotation of the given `body` to `rotation`.
/// The `activate` flag indicates whether to wake the body after this operation or not.
FREYA_API void physics_body_set_rotation(PhysicsBodyID& body, const Quat& rotation, bool activate = true);

/// Set the rotation of the given `body` to using the `axis` and `angle`.
/// The `activate` flag indicates whether to wake the body after this operation or not.
FREYA_API void physics_body_set_rotation(PhysicsBodyID& body, const Vec3& axis, f32 angle, bool activate = true);

/// Set the transform of the given `body` to `transform`.
/// The `activate` flag indicates whether to wake the body after this operation or not.
FREYA_API void physics_body_set_transform(PhysicsBodyID& body, const Transform& transform, bool activate = true);

/// Set the linear velocity of the given `body` to `velocity`.
FREYA_API void physics_body_set_linear_velocity(PhysicsBodyID& body, const Vec3& velocity);

/// Set the angular velocity of the given `body` to `velocity`.
FREYA_API void physics_body_set_angular_velocity(PhysicsBodyID& body, const Vec3& velocity);

/// Set the active state of the given `body` to `active`.
FREYA_API void physics_body_set_active(PhysicsBodyID& body, bool active);

/// Set the internal user data of the given `body` to `user_data`.
FREYA_API void physics_body_set_user_data(PhysicsBodyID& body, u64 user_data);

/// Set the object layer of the given `body` to `layer`.
FREYA_API void physics_body_set_layer(PhysicsBodyID& body, PhysicsObjectLayer layer);

/// Set the restitution of the given `body` to `restitution`.
FREYA_API void physics_body_set_restitution(PhysicsBodyID& body, f32 restitution);

/// Set the friction of the given `body` to `friction`.
FREYA_API void physics_body_set_friction(PhysicsBodyID& body, f32 friction);

/// Set the gravity factor of the given `body` to `gravity_factor`.
FREYA_API void physics_body_set_gravity_factor(PhysicsBodyID& body, f32 factor);

/// Set the body type of the given `body` to `type`.
/// The `activate` flag indicates whether to wake the body after this operation or not.
FREYA_API void physics_body_set_type(PhysicsBodyID& body, PhysicsBodyType type, bool activate = true);

/// Set the collider of the given `body` to `collider`.
/// The `activate` flag indicates whether to wake the body after this operation or not.
FREYA_API void physics_body_set_collider(PhysicsBodyID& body, ColliderRef collider, bool activate = true);

/// Apply linear velocity `velocity` to the given `body`. 
FREYA_API void physics_body_apply_linear_velocity(PhysicsBodyID& body, const Vec3& velocity);

/// Apply force `force` to the given `body`. 
FREYA_API void physics_body_apply_force(PhysicsBodyID& body, const Vec3& force);

/// Apply force `force` at `point` to the given `body`. 
FREYA_API void physics_body_apply_force_at(PhysicsBodyID& body, const Vec3& force, const Vec3& point);

/// Apply torque force `torque` to the given `body`. 
FREYA_API void physics_body_apply_torque(PhysicsBodyID& body, const Vec3& torque);

/// Apply impulse force `impulse` to the given `body`. 
FREYA_API void physics_body_apply_impulse(PhysicsBodyID& body, const Vec3& impulse);

/// Apply impulse force `impulse` at `point` to the given `body`. 
FREYA_API void physics_body_apply_impulse_at(PhysicsBodyID& body, const Vec3& impulse, const Vec3& point);

/// Apply angluar impulse force `impulse` to the given `body`. 
FREYA_API void physics_body_apply_angular_impulse(PhysicsBodyID& body, const Vec3& impulse);

/// Retrieve the position of the given `body`.
FREYA_API Vec3 physics_body_get_position(const PhysicsBodyID& body);

/// Retrieve the center of mass position of the given `body`.
FREYA_API Vec3 physics_body_get_com_position(const PhysicsBodyID& body);

/// Retrieve the quaternion rotation of the given `body`.
FREYA_API Quat physics_body_get_rotation(const PhysicsBodyID& body);

/// Retrieve the linear velocity of the given `body`.
FREYA_API Vec3 physics_body_get_linear_velocity(const PhysicsBodyID& body);

/// Retrieve the angular velocity of the given `body`.
FREYA_API Vec3 physics_body_get_angular_velocity(const PhysicsBodyID& body);

/// Retrieve whether the given `body` is currently active or not.
FREYA_API bool physics_body_is_active(const PhysicsBodyID& body);

/// Retrieve whether the given `body` is a sensor.
FREYA_API bool physics_body_is_sensor(const PhysicsBodyID& body);

/// Retrieve whether the given `body` is a valid entry.
FREYA_API bool physics_body_is_valid(const PhysicsBodyID& body);

/// Retrieve internal user data of the given `body`.
FREYA_API u64 physics_body_get_user_data(const PhysicsBodyID& body);

/// Retrieve the object layer of the given `body`.
FREYA_API PhysicsObjectLayer physics_body_get_layer(const PhysicsBodyID& body);

/// Retrieve the restitution of the given `body`.
FREYA_API f32 physics_body_get_restitution(const PhysicsBodyID& body);

/// Retrieve the friction of the given `body`.
FREYA_API f32 physics_body_get_friction(const PhysicsBodyID& body);

/// Retrieve the gravity factor of the given `body`.
FREYA_API f32 physics_body_get_gravity_factor(const PhysicsBodyID& body);

/// Retrieve the body type of the given `body`.
FREYA_API PhysicsBodyType physics_body_get_type(const PhysicsBodyID& body);

/// Retrieve the transform of the given `body`.
FREYA_API void physics_body_get_transform(const PhysicsBodyID& body, Transform& out_trans);

/// Retrieve a `const` reference of the collider of the given `body`.
FREYA_API ColliderRefConst physics_body_get_collider(const PhysicsBodyID& body);

/// Physics body functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Collider functions

/// Create a box collider using the given `half_size`, returning 
/// back a valid `ColliderRef`.
FREYA_API ColliderRef collider_create(const Vec3& half_size);

/// Create a sphere collider using the given `radius`, returning 
/// back a valid `ColliderRef`.
FREYA_API ColliderRef collider_create(f32 radius);

/// Create a capsule collider using given `half_height` and `radius`, returning 
/// back a valid `ColliderRef`.
FREYA_API ColliderRef collider_create(f32 half_height, f32 radius);

/// Create a convex hull collider using given `points`, returning
/// back a valid `ColliderRef`.
FREYA_API ColliderRef collider_create(const DynamicArray<Vec3>& points);

/// Create a mesh collider using given `triangles`, returning
/// back a valid `ColliderRef`.
FREYA_API ColliderRef collider_create(const DynamicArray<Triangle>& triangles);

/// A group of functions that creates a compound collider, or a collider 
/// that is composed of multiple sub-colliders, and returns the root collider. 

FREYA_API ColliderRef collider_create(const DynamicArray<ColliderCompoundDesc>& colliders, 
                                      const DynamicArray<BoxColliderDesc>& box_descs);

FREYA_API ColliderRef collider_create(const DynamicArray<ColliderCompoundDesc>& colliders, 
                                      const DynamicArray<SphereColliderDesc>& sphere_descs);

FREYA_API ColliderRef collider_create(const DynamicArray<ColliderCompoundDesc>& colliders, 
                                      const DynamicArray<CapsuleColliderDesc>& capsule_descs);

FREYA_API ColliderRef collider_create(const DynamicArray<ColliderCompoundDesc>& colliders, 
                                      const DynamicArray<ConvexHullColliderDesc>& convex_descs);

/// Get the local `AABBox` of the given `collider`.
FREYA_API AABox collider_get_local_aabb(const ColliderRef collider);

/// Collider functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Character body functions

/// Create a character body using the information provided in the given `desc`, returning 
/// back a valid `CharacterRef`.
///
/// A "character" is a convenient physics body to be used for character movements in a game. 
FREYA_API CharacterRef character_body_create(const CharacterBodyDesc& desc);

/// This function _must_ be called for the character to simulate fucntionalities 
/// such as slop travesal and so on with the given `collision_tolerance` used 
/// to indicate the max distance between the floor and the character to still 
/// consider the character standing on the floor. 
///
/// @NOTE: This function _must_ be called _after_ `physics_world_update`.
FREYA_API void character_body_update(CharacterRef character, f32 collision_tolerance);

/// Set the position of the given `character` to `position`.
FREYA_API void character_body_set_position(CharacterRef character, const Vec3& position);

/// Set the rotation of the given `character` to `rotation`.
FREYA_API void character_body_set_rotation(CharacterRef character, const Quat& rotation);

/// Set the rotation of the given `character` to using the `axis` and `angle`.
FREYA_API void character_body_set_rotation(CharacterRef character, const Vec3& axis, f32 angle);

/// Set the linear velocity of the given `character` to `velocity`.
FREYA_API void character_body_set_linear_velocity(CharacterRef character, const Vec3& velocity);

/// Set the object layer of the given `character` to `layer`.
FREYA_API void character_body_set_layer(CharacterRef character, PhysicsObjectLayer layer);

/// Set the maximum slope angle of the given `character` to `max_slope_angle`.
FREYA_API void character_body_set_slope_angle(CharacterRef character, f32 max_slope_angle);

/// Set the collider of the given `character` to `collider`.
/// The given `max_penetration_depth` will be used to determine whether if `collider` is currently 
/// colliding with any other collider before switching.
///
/// @NOTE: The given `collider` _MUST_ be valid, otherwise the function will assert.
FREYA_API void character_body_set_collider(CharacterRef character, ColliderRef collider, f32 max_penetration_depth);

/// Activate the given `character` body.
FREYA_API void character_body_activate(CharacterRef character);

/// Apply linear velocity `velocity` to the given `character`. 
FREYA_API void character_body_apply_linear_velocity(CharacterRef character, const Vec3& velocity);

/// Apply impulse force `impulse` to the given `character`. 
FREYA_API void character_body_apply_impulse(CharacterRef character, const Vec3& impulse);

/// Retrieve the position of the given `character`.
FREYA_API Vec3 character_body_get_position(const CharacterRef character);

/// Retrieve the center of mass position of the given `character`.
FREYA_API Vec3 character_body_get_com_position(const CharacterRef character);

/// Retrieve the quaternion rotation of the given `character`.
FREYA_API Quat character_body_get_rotation(const CharacterRef character);

/// Retrieve the linear velocity of the given `character`.
FREYA_API Vec3 character_body_get_linear_velocity(const CharacterRef character);

/// Retrieve the object layer of the given `character`.
FREYA_API PhysicsObjectLayer character_body_get_layer(const CharacterRef character);

/// Retrieve the maximum slope angle of the given `character`.
FREYA_API f32 character_body_get_slope_angle(const CharacterRef character);

/// Retrieve the transform of the given `character`.
FREYA_API void character_body_get_transform(const CharacterRef character, Transform& out_trans);

/// Retrieve the current ground state of the given `character`.
FREYA_API GroundState character_body_query_ground_state(const CharacterRef character);

/// Check whether the given `character` is currently supported by a surface.
FREYA_API bool character_body_is_supported(const CharacterRef character);

/// Check whether the slope at `surface_normal` is too steep for the given `character`. 
FREYA_API bool character_body_is_slope_too_steep(const CharacterRef character, const Vec3 surface_normal);

/// Retrieve the position of the ground body touching `character`.
FREYA_API Vec3 character_body_get_ground_position(const CharacterRef character);

/// Retrieve the normal of the ground body touching `character`.
FREYA_API Vec3 character_body_get_ground_normal(const CharacterRef character);

/// Retrieve the velocity of the ground body touching `character`.
FREYA_API Vec3 character_body_get_ground_velocity(const CharacterRef character);

/// Retrieve the body ID of the ground body touching `character`.
FREYA_API PhysicsBodyID character_body_get_ground_body(const CharacterRef character);

/// Cast a ray using the information provided in `cast_ray` and check if it collides with 
/// the given `character`.
FREYA_API bool character_body_cast_ray(const CharacterRef character, const RayCastDesc& cast_desc);

/// Character body functions
///---------------------------------------------------------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
