#include "freya_physics.h"
#include "freya_containers.h"
#include "freya_event.h"
#include "freya_render.h"
#include "freya_timer.h"
#include "freya_logger.h"

#include <Jolt/Jolt.h>

#include <Jolt/RegisterTypes.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>

#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>

#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayerInterfaceTable.h>
#include <Jolt/Physics/Collision/BroadPhase/ObjectVsBroadPhaseLayerFilterTable.h>
#include <Jolt/Physics/Collision/ObjectLayerPairFilterTable.h>

#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>

#include <Jolt/Physics/Character/Character.h>
#include <Jolt/Physics/Character/CharacterBase.h>

#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>
#include <Jolt/Physics/Body/BodyInterface.h>

#include <Jolt/Geometry/AABox.h>

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

///---------------------------------------------------------------------------------------------------------------------
/// Consts

const f64 PHYSICS_FIXED_DELTA_TIME = 1 / 60.0;

/// Consts
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Private functions declarations

static inline Vec3 jph_vec3_to_vec3(const JPH::Vec3& vec);
static inline Vec4 jph_vec4_to_vec4(const JPH::Vec4& vec);
static inline Quat jph_quat_to_quat(const JPH::Quat& quat);
static inline PhysicsBodyType jph_body_type_to_body_type(const JPH::EMotionType type);
static inline GroundState jph_ground_state_top_ground_state(const JPH::Character::EGroundState state);
static inline JPH::Vec3 vec3_to_jph_vec3(const Vec3& vec);
static inline JPH::Vec4 vec4_to_jph_vec4(const Vec4& vec);
static inline JPH::Quat quat_to_jph_quat(const Quat& quat);
static inline JPH::EMotionType body_type_to_jph_body_type(const PhysicsBodyType type);
static bool assert_impl(const char* expr, const char* msg, const char* file, JPH::uint line);

/// Private functions declarations
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// FRBodyActivationListener  
class FRBodyActivationListener : public JPH::BodyActivationListener
{
public:
	void OnBodyActivated(const JPH::BodyID &inBodyID, JPH::uint64 inBodyUserData) override {
    Event event = {
      .type = EVENT_PHYSICS_BODY_ACTIVATED,
      .body = inBodyID,
    };
    event_dispatch(event);
	}

	void OnBodyDeactivated(const JPH::BodyID &inBodyID, JPH::uint64 inBodyUserData) override {
    Event event = {
      .type = EVENT_PHYSICS_BODY_DEACTIVATED,
      .body = inBodyID,
    };
    event_dispatch(event);
	}
};
/// FRBodyActivationListener  
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// FRContactListener  
class FRContactListener : public JPH::ContactListener
{
public:
	JPH::ValidateResult OnContactValidate(const JPH::Body& inBody1, 
                                        const JPH::Body& inBody2, 
                                        JPH::RVec3Arg inBaseOffset, 
                                        const JPH::CollideShapeResult& inCollisionResult) override {
		return JPH::ValidateResult::AcceptAllContactsForThisBodyPair;
	}

	void OnContactAdded(const JPH::Body& inBody1, 
                      const JPH::Body& inBody2, 
                      const JPH::ContactManifold& inManifold, 
                      JPH::ContactSettings& ioSettings) override {
    CollisionData data = {
      .body1 = inBody1.GetID(),
      .body2 = inBody2.GetID(),

      .base_offset       = jph_vec3_to_vec3(inManifold.mBaseOffset), 
      .normal            = jph_vec3_to_vec3(inManifold.mWorldSpaceNormal),
      .penetration_depth = inManifold.mPenetrationDepth,
    };

    Event event = {
      .type           = EVENT_PHYSICS_CONTACT_ADDED,
      .collision_data = data,
    };
    event_dispatch(event);
	}

	void OnContactPersisted(const JPH::Body& inBody1, 
                          const JPH::Body& inBody2, 
                          const JPH::ContactManifold& inManifold, 
                          JPH::ContactSettings& ioSettings) override {
    CollisionData data = {
      .body1 = inBody1.GetID(),
      .body2 = inBody2.GetID(),

      .base_offset       = jph_vec3_to_vec3(inManifold.mBaseOffset), 
      .normal            = jph_vec3_to_vec3(inManifold.mWorldSpaceNormal),
      .penetration_depth = inManifold.mPenetrationDepth,
    };

    Event event = {
      .type           = EVENT_PHYSICS_CONTACT_PERSISTED,
      .collision_data = data,
    };
    event_dispatch(event);
	}

	void OnContactRemoved(const JPH::SubShapeIDPair& inSubShapePair) override {
    // @TODO (Physics)
    // CollisionData data = {
    // };
    //
    // Event event = {
    //   .type           = EVENT_PHYSICS_CONTACT_REMOVED,
    //   .collision_data = data,
    // };
    // event_dispatch(event);
	}
};
/// FRContactListener  
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// PhysicsWorld
struct PhysicsWorld {
  JPH::TempAllocatorImpl* temp_allocater;
  JPH::JobSystemThreadPool* job_system;

  JPH::BroadPhaseLayerInterfaceTable* bp_layer_table;
  JPH::ObjectLayerPairFilterTable* obj_vs_obj_layer_table;
  JPH::ObjectVsBroadPhaseLayerFilterTable* obj_vs_bp_layer_table;
  JPH::PhysicsSystem physics_system;

  FRBodyActivationListener activation_listener;
  FRContactListener contact_listener;

  JPH::BodyInterface* body_interface;

  bool is_paused = false;
  
  f32 speed    = 1.0f;
  f32 timestep = PHYSICS_FIXED_DELTA_TIME;
};

static PhysicsWorld* s_world;
/// PhysicsWorld
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Private functions

static inline Vec3 jph_vec3_to_vec3(const JPH::Vec3& vec) {
  return Vec3(vec[0], vec[1], vec[2]);
}

static inline Vec4 jph_vec4_to_vec4(const JPH::Vec4& vec) {
  return Vec4(vec[0], vec[1], vec[2], vec[3]);
}

static inline Quat jph_quat_to_quat(const JPH::Quat& quat) {
  return Quat(quat.GetW(), quat.GetX(), quat.GetY(), quat.GetZ());
}

static inline PhysicsBodyType jph_body_type_to_body_type(const JPH::EMotionType type) {
  switch(type) {
    case JPH::EMotionType::Static:
      return PHYSICS_BODY_STATIC;
    case JPH::EMotionType::Dynamic:
      return PHYSICS_BODY_DYNAMIC;
    case JPH::EMotionType::Kinematic:
      return PHYSICS_BODY_KINEMATIC;
  }
}

static inline GroundState jph_ground_state_top_ground_state(const JPH::Character::EGroundState state) {
  switch(state) {
    case JPH::Character::EGroundState::OnGround:
      return GROUND_STATE_ON_GROUND;
    case JPH::Character::EGroundState::OnSteepGround:
      return GROUND_STATE_ON_STEEP_GROUND;
    case JPH::Character::EGroundState::NotSupported:
      return GROUND_STATE_NOT_SUPPORTED;
    case JPH::Character::EGroundState::InAir:
      return GROUND_STATE_IN_AIR;
  }
}

static inline JPH::Vec3 vec3_to_jph_vec3(const Vec3& vec) {
  return JPH::Vec3(vec.x, vec.y, vec.z);
}

static inline JPH::Vec4 vec4_to_jph_vec4(const Vec4& vec) {
  return JPH::Vec4(vec.x, vec.y, vec.z, vec.w);
}

static inline JPH::Quat quat_to_jph_quat(const Quat& quat) {
  return JPH::Quat(quat.x, quat.y, quat.z, quat.w);
}

static inline JPH::EMotionType body_type_to_jph_body_type(const PhysicsBodyType type) {
  switch(type) {
    case PHYSICS_BODY_STATIC:
      return JPH::EMotionType::Static;
    case PHYSICS_BODY_DYNAMIC:
      return JPH::EMotionType::Dynamic;
    case PHYSICS_BODY_KINEMATIC:
      return JPH::EMotionType::Kinematic;
  }
}

static bool assert_impl(const char* expr, const char* msg, const char* file, JPH::uint line) {
  logger_log_assert(expr, msg, file, line);
  return true;
};

/// Private functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Physics world functions

void physics_world_init(const PhysicsWorldDesc& desc) {
  // World init
  s_world = new PhysicsWorld{};

  // Jolt init
  
  JPH::RegisterDefaultAllocator();
  JPH::Factory::sInstance = new JPH::Factory();
  JPH::RegisterTypes();

  // Assert and trace implementations 
  JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = assert_impl;)

  // Allocaters and job systems init

  s_world->temp_allocater = new JPH::TempAllocatorImpl(desc.allocater_size);
  s_world->job_system     = new JPH::JobSystemThreadPool(desc.max_jobs, desc.max_barriers, desc.max_threads);

  // Broad phase layers init

  s_world->bp_layer_table = new JPH::BroadPhaseLayerInterfaceTable(PHYSICS_OBJECT_LAYERS_MAX, 
                                                                   PHYSICS_BROAD_PHASE_LAYERS_MAX); 

  // Setting fiters that are available for both broad phase layers
  
  for(u32 i = PHYSICS_OBJECT_LAYER_0; i <= PHYSICS_OBJECT_LAYER_5; i++) {
    s_world->bp_layer_table->MapObjectToBroadPhaseLayer((JPH::ObjectLayer)i, 
                                                        (JPH::BroadPhaseLayer)PHYSICS_BROAD_PHASE_LAYER_STATIC);
    s_world->bp_layer_table->MapObjectToBroadPhaseLayer((JPH::ObjectLayer)i, 
                                                        (JPH::BroadPhaseLayer)PHYSICS_BROAD_PHASE_LAYER_DYNAMIC);
  }
  
  // Setting fiters that are available for only the STATIC broad phase layer
 
  for(u32 i = PHYSICS_OBJECT_LAYER_6; i <= PHYSICS_OBJECT_LAYER_7; i++) {
    s_world->bp_layer_table->MapObjectToBroadPhaseLayer((JPH::ObjectLayer)i, 
                                                        (JPH::BroadPhaseLayer)PHYSICS_BROAD_PHASE_LAYER_STATIC);
  }

  // Setting fiters that are available for only the DYNAMIC broad phase layer
 
  for(u32 i = PHYSICS_OBJECT_LAYER_8; i <= PHYSICS_OBJECT_LAYER_9; i++) {
    s_world->bp_layer_table->MapObjectToBroadPhaseLayer((JPH::ObjectLayer)i, 
                                                        (JPH::BroadPhaseLayer)PHYSICS_BROAD_PHASE_LAYER_DYNAMIC);
  }

  // Object layers init
  
  s_world->obj_vs_obj_layer_table = new JPH::ObjectLayerPairFilterTable(PHYSICS_OBJECT_LAYERS_MAX);
  
  for(u32 i = 1; i < PHYSICS_OBJECT_LAYERS_MAX; i++) {
    for(u32 j = 0; j < PHYSICS_OBJECT_LAYERS_MAX; j++) {
      PhysicsObjectLayer inner_layer = desc.layers_matrix[i][j];
      if(inner_layer == PHYSICS_OBJECT_LAYER_NONE) {
        continue;
      }

      s_world->obj_vs_obj_layer_table->EnableCollision((JPH::ObjectLayer)i, 
                                                       (JPH::ObjectLayer)inner_layer);
    }
  }

  // Object/Broad phase layers init
  s_world->obj_vs_bp_layer_table = new JPH::ObjectVsBroadPhaseLayerFilterTable(*s_world->bp_layer_table, 
                                                                               PHYSICS_BROAD_PHASE_LAYERS_MAX,   
                                                                               *s_world->obj_vs_obj_layer_table, 
                                                                               PHYSICS_OBJECT_LAYERS_MAX);

  // Physics system init
  
  s_world->physics_system.Init(desc.max_bodies, 
                              desc.max_mutexes,
                              desc.max_body_pairs, 
                              desc.max_contact_constraints, 
                              *s_world->bp_layer_table, 
                              *s_world->obj_vs_bp_layer_table, 
                              *s_world->obj_vs_obj_layer_table);  
  s_world->physics_system.SetGravity(vec3_to_jph_vec3(desc.gravity));

  // Body interface init
  s_world->body_interface = &s_world->physics_system.GetBodyInterface();

  // Listeners init

  s_world->physics_system.SetBodyActivationListener(&s_world->activation_listener);
  s_world->physics_system.SetContactListener(&s_world->contact_listener);
}

void physics_world_shutdown() {
  // De-initialize Jolt

  JPH::UnregisterTypes();

  delete s_world->bp_layer_table;
  delete s_world->obj_vs_obj_layer_table;
  delete s_world->obj_vs_bp_layer_table;

  delete JPH::Factory::sInstance;
  delete s_world->job_system;
  delete s_world->temp_allocater;
  delete s_world;
}
 
void physics_world_step(i32 collision_steps) {
  FREYA_PROFILE_FUNCTION();

  if(s_world->is_paused) {
    return;
  }
  
  // Step the physics world, using an accurate delta time
  //
  // @NOTE: This is taken from the amazing gafferongames: 
  // https://gafferongames.com/post/fix_your_timestep/
  //
  
  s_world->timestep = (f32)clock_get_delta_time();
  while(s_world->timestep > 0.0) {
    f32 dt = freya::min_float(s_world->timestep, PHYSICS_FIXED_DELTA_TIME);
    s_world->physics_system.Update(s_world->speed * dt, collision_steps, s_world->temp_allocater, s_world->job_system);

    s_world->timestep -= dt;
  }
}

void physics_world_optimize_broadphase() {
  s_world->physics_system.OptimizeBroadPhase();
}

PhysicsBodyID physics_world_create_body(const PhysicsBodyDesc& desc) {
  // Setup the body's settings

  JPH::BodyCreationSettings body_settings(desc.collider, 
                                          vec3_to_jph_vec3(desc.position), 
                                          quat_to_jph_quat(desc.rotation), 
                                          body_type_to_jph_body_type(desc.type), 
                                          (JPH::ObjectLayer)desc.layers);

  body_settings.mRestitution   = desc.restitution;
  body_settings.mFriction      = desc.friction;
  body_settings.mGravityFactor = desc.gravity_factor;

  body_settings.mIsSensor                    = desc.is_sensor;  
  body_settings.mEnhancedInternalEdgeRemoval = desc.internal_edge_removal;

  body_settings.mUserData = desc.user_data;

  // Create the body
 
  JPH::Body* body = s_world->body_interface->CreateBody(body_settings); 
  return body->GetID();
}

void physics_world_add_body(const PhysicsBodyID& body, bool is_active) {
  JPH::EActivation active = is_active ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
  s_world->body_interface->AddBody(body, active);
}

void physics_world_add_character(CharacterRef character, bool is_active) {
  JPH::EActivation activate = is_active ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
  character->AddToPhysicsSystem(activate);
}

PhysicsBodyID physics_world_create_and_add_body(const PhysicsBodyDesc& desc, bool is_active) {
  PhysicsBodyID body = physics_world_create_body(desc);
  physics_world_add_body(body, is_active);

  return body;
}

PhysicsBatchHandle physics_world_prepare_bodies(const DynamicArray<PhysicsBodyID>& bodies) {
  // Initiate the prepare process
  return (PhysicsBatchHandle)s_world->body_interface->AddBodiesPrepare((JPH::BodyID*)bodies.data(), (i32)bodies.size());
}

void physics_world_finalize_bodies(const DynamicArray<PhysicsBodyID>& bodies, 
                                   PhysicsBatchHandle batch_handle, 
                                   bool is_active) {
  JPH::EActivation active = is_active ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
  
  // Initiate the prepare process
  return s_world->body_interface->AddBodiesFinalize((JPH::BodyID*)bodies.data(), 
                                                    (i32)bodies.size(), 
                                                    (JPH::BodyInterface::AddState)batch_handle, 
                                                    active);
}

void physics_world_abort_bodies(const DynamicArray<PhysicsBodyID>& bodies, PhysicsBatchHandle batch_handle) {
  // Initiate the prepare process
  return s_world->body_interface->AddBodiesAbort((JPH::BodyID*)bodies.data(), 
                                                 (i32)bodies.size(), 
                                                 (JPH::BodyInterface::AddState)batch_handle);
}

void physics_world_remove_body(PhysicsBodyID& body) {
  s_world->body_interface->RemoveBody(body);
}

void physics_world_destroy_body(PhysicsBodyID& body) {
  s_world->body_interface->DestroyBody(body);
}

void physics_world_remove_and_destroy_body(PhysicsBodyID& body) {
  physics_world_remove_body(body);
  physics_world_destroy_body(body);
}

void physics_world_remove_character(CharacterRef character) {
  character->RemoveFromPhysicsSystem();
}

bool physics_world_broad_phase_cast_ray(const RayCastDesc& cast_desc, DynamicArray<RayCastResult>& out_results) {
  const JPH::BroadPhaseQuery& broad_phase = s_world->physics_system.GetBroadPhaseQuery();
  
  // Cast the ray into the Jolt world

  JPH::AllHitCollisionCollector<JPH::RayCastBodyCollector> collector; 
  JPH::RayCast ray(vec3_to_jph_vec3(cast_desc.origin), vec3_to_jph_vec3(cast_desc.direction * cast_desc.distance));

  broad_phase.CastRay(ray, 
                      collector, 
                      JPH::SpecifiedBroadPhaseLayerFilter((JPH::BroadPhaseLayer)cast_desc.broad_phase_layer), 
                      JPH::SpecifiedObjectLayerFilter((JPH::ObjectLayer)cast_desc.object_layer));
  
  // Complete our ray cast and send out events for all the successful hits

  out_results.reserve(collector.mHits.size());
  for(sizei i = 0; i < collector.mHits.size(); i++) {
    // Make sense of the ray cast data
    
    JPH::BroadPhaseCastResult* result = &collector.mHits[i];
    
    JPH::Vec3 hit_point = ray.mOrigin + result->mFraction * 
                          (s_world->body_interface->GetCenterOfMassPosition(result->mBodyID) - ray.mOrigin);

    // Write back the result
    out_results.emplace_back(result->mBodyID, jph_vec3_to_vec3(hit_point), cast_desc.direction); 
  }

  // Done!
  return (collector.mHits.size() > 0);
}

bool physics_world_narrow_phase_cast_ray(const RayCastDesc& cast_desc, RayCastResult& out_result) {
  const JPH::NarrowPhaseQuery& narrow_phase = s_world->physics_system.GetNarrowPhaseQuery();
 
  // Setup the ray

  JPH::RayCastResult result;
  JPH::RRayCast ray(vec3_to_jph_vec3(cast_desc.origin), vec3_to_jph_vec3(cast_desc.direction * cast_desc.distance));

  // Cast thy ray!
  
  bool has_hit = narrow_phase.CastRay(ray, 
                                      result, 
                                      JPH::SpecifiedBroadPhaseLayerFilter((JPH::BroadPhaseLayer)cast_desc.broad_phase_layer), 
                                      JPH::SpecifiedObjectLayerFilter((JPH::ObjectLayer)cast_desc.object_layer));

  // Write back the result

  JPH::Vec3 hit_point = ray.mOrigin + result.mFraction * 
                        (s_world->body_interface->GetCenterOfMassPosition(result.mBodyID) - ray.mOrigin);

  out_result.body          = result.mBodyID;
  out_result.point         = jph_vec3_to_vec3(hit_point);
  out_result.ray_direction = cast_desc.direction; 

  // Done!
  return has_hit;
}

void physics_world_set_safe_mode(const bool safe) {
  if(safe) {
    s_world->body_interface = &s_world->physics_system.GetBodyInterface();
  }
  else {
    s_world->body_interface = &s_world->physics_system.GetBodyInterfaceNoLock();
  }
}

void physics_world_set_layers_matrix(PhysicsLayersMatrix matrix) {
  for(u32 i = 1; i < PHYSICS_OBJECT_LAYERS_MAX; i++) {
    for(u32 j = 0; j < PHYSICS_OBJECT_LAYERS_MAX; j++) {
      PhysicsObjectLayer inner_layer = matrix[i][j];
      if(inner_layer == PHYSICS_OBJECT_LAYER_NONE) {
        continue;
      }

      s_world->obj_vs_obj_layer_table->EnableCollision((JPH::ObjectLayer)i, 
                                                       (JPH::ObjectLayer)inner_layer);
    }
  }
}

void physics_world_set_gravity(const Vec3& gravity) {
  s_world->physics_system.SetGravity(vec3_to_jph_vec3(gravity));
}

void physics_world_set_fixed_timestep(f32 timestep) {
  s_world->speed = timestep;
}

Vec3 physics_world_get_gravity() {
  return jph_vec3_to_vec3(s_world->physics_system.GetGravity());
}

f32 physics_world_get_fixed_timestep() {
  return s_world->speed;
}

void physics_world_toggle_paused() {
  s_world->is_paused = !s_world->is_paused;
}

bool physics_world_is_paused() {
  return s_world->is_paused;
}

/// Physics world functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Physics body functions

void physics_body_set_position(PhysicsBodyID& body, const Vec3& position, bool activate) {
  JPH::EActivation active = activate ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
  s_world->body_interface->SetPosition(body, vec3_to_jph_vec3(position), active);
}

void physics_body_set_rotation(PhysicsBodyID& body, const Quat& rotation, bool activate) {
  JPH::EActivation active = activate ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
  s_world->body_interface->SetRotation(body, quat_to_jph_quat(rotation), active);
}

void physics_body_set_rotation(PhysicsBodyID& body, const Vec3& axis, f32 angle, bool activate) {
  JPH::EActivation active = activate ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
  JPH::Quat rotation      = quat_to_jph_quat(quat_angle_axis(axis, angle));
  
  s_world->body_interface->SetRotation(body, rotation, active);
}

void physics_body_set_transform(PhysicsBodyID& body, const Transform& transform, bool activate) {
  JPH::EActivation active = activate ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
  JPH::Vec3 position      = vec3_to_jph_vec3(transform._position);
  JPH::Quat rotation      = quat_to_jph_quat(transform._rotation);

  s_world->body_interface->SetPositionAndRotation(body, position, rotation, active);
}

void physics_body_set_linear_velocity(PhysicsBodyID& body, const Vec3& velocity) {
  s_world->body_interface->SetLinearVelocity(body, vec3_to_jph_vec3(velocity));
}

void physics_body_set_angular_velocity(PhysicsBodyID& body, const Vec3& velocity) {
  s_world->body_interface->SetAngularVelocity(body, vec3_to_jph_vec3(velocity));
}

void physics_body_set_active(PhysicsBodyID& body, bool active) {
  if(active) {
    s_world->body_interface->ActivateBody(body);
  }
  else {
    s_world->body_interface->DeactivateBody(body);
  }
}

void physics_body_set_user_data(PhysicsBodyID& body, u64 user_data) {
  s_world->body_interface->SetUserData(body, (JPH::uint64)user_data);
}

void physics_body_set_layer(PhysicsBodyID& body, PhysicsObjectLayer layer) {
  s_world->body_interface->SetObjectLayer(body, (JPH::ObjectLayer)layer);
}

void physics_body_set_restitution(PhysicsBodyID& body, f32 restitution) {
  s_world->body_interface->SetRestitution(body, restitution);
}

void physics_body_set_friction(PhysicsBodyID& body, f32 friction) {
  s_world->body_interface->SetFriction(body, friction);
}

void physics_body_set_gravity_factor(PhysicsBodyID& body, f32 factor) {
  s_world->body_interface->SetGravityFactor(body, factor);
}

void physics_body_set_type(PhysicsBodyID& body, PhysicsBodyType type, bool activate) {
  JPH::EActivation active = activate ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
  s_world->body_interface->SetMotionType(body, body_type_to_jph_body_type(type), active);
}

void physics_body_set_collider(PhysicsBodyID& body, ColliderRef collider, bool activate) {
  JPH::EActivation active = activate ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
  s_world->body_interface->SetShape(body, collider, true, active);
}

void physics_body_apply_linear_velocity(PhysicsBodyID& body, const Vec3& velocity) {
  s_world->body_interface->AddLinearVelocity(body, vec3_to_jph_vec3(velocity));
}

void physics_body_apply_force(PhysicsBodyID& body, const Vec3& force) {
  s_world->body_interface->AddForce(body, vec3_to_jph_vec3(force));
}

void physics_body_apply_force_at(PhysicsBodyID& body, const Vec3& force, const Vec3& point) {
  s_world->body_interface->AddForce(body, vec3_to_jph_vec3(force), vec3_to_jph_vec3(point));
}

void physics_body_apply_torque(PhysicsBodyID& body, const Vec3& torque) {
  s_world->body_interface->AddTorque(body, vec3_to_jph_vec3(torque));
}

void physics_body_apply_impulse(PhysicsBodyID& body, const Vec3& impulse) {
  s_world->body_interface->AddImpulse(body, vec3_to_jph_vec3(impulse));
}

void physics_body_apply_impulse_at(PhysicsBodyID& body, const Vec3& impulse, const Vec3& point) {
  s_world->body_interface->AddImpulse(body, vec3_to_jph_vec3(impulse), vec3_to_jph_vec3(point));
}

void physics_body_apply_angular_impulse(PhysicsBodyID& body, const Vec3& impulse) {
  s_world->body_interface->AddAngularImpulse(body, vec3_to_jph_vec3(impulse));
}

Vec3 physics_body_get_position(const PhysicsBodyID& body) {
  return jph_vec3_to_vec3(s_world->body_interface->GetPosition(body));
}

Vec3 physics_body_get_com_position(const PhysicsBodyID& body) {
  return jph_vec3_to_vec3(s_world->body_interface->GetCenterOfMassPosition(body));
}

Quat physics_body_get_rotation(const PhysicsBodyID& body) {
  return jph_quat_to_quat(s_world->body_interface->GetRotation(body));
}

Vec3 physics_body_get_linear_velocity(const PhysicsBodyID& body) {
  return jph_vec3_to_vec3(s_world->body_interface->GetLinearVelocity(body));
}

Vec3 physics_body_get_angular_velocity(const PhysicsBodyID& body) {
  return jph_vec3_to_vec3(s_world->body_interface->GetAngularVelocity(body));
}

bool physics_body_is_active(const PhysicsBodyID& body) {
  return s_world->body_interface->IsActive(body);
}

bool physics_body_is_sensor(const PhysicsBodyID& body) {
  return s_world->body_interface->IsSensor(body);
}

bool physics_body_is_valid(const PhysicsBodyID& body) {
  return !body.IsInvalid();
}

u64 physics_body_get_user_data(const PhysicsBodyID& body) {
  return s_world->body_interface->GetUserData(body);
}

PhysicsObjectLayer physics_body_get_layer(const PhysicsBodyID& body) {
  return (PhysicsObjectLayer)s_world->body_interface->GetObjectLayer(body);
}

f32 physics_body_get_restitution(const PhysicsBodyID& body) {
  return s_world->body_interface->GetRestitution(body);
}

f32 physics_body_get_friction(const PhysicsBodyID& body) {
  return s_world->body_interface->GetFriction(body);
}

f32 physics_body_get_gravity_factor(const PhysicsBodyID& body) {
  return s_world->body_interface->GetGravityFactor(body);
}

PhysicsBodyType physics_body_get_type(const PhysicsBodyID& body) {
  return jph_body_type_to_body_type(s_world->body_interface->GetMotionType(body));
}

void physics_body_get_transform(const PhysicsBodyID& body, Transform& out_trans) {
  Vec3 position = physics_body_get_position(body);
  Quat rotation = physics_body_get_rotation(body);

  transform_translate(out_trans, position);
  transform_rotate(out_trans, rotation);

  transform_apply(out_trans);
}

ColliderRefConst physics_body_get_collider(const PhysicsBodyID& body) {
  return s_world->body_interface->GetShape(body);
}

/// Physics body functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Collider functions

ColliderRef collider_create(const Vec3& half_size) {
  // Create the Jolt shape

  JPH::BoxShapeSettings shape_settings(vec3_to_jph_vec3(half_size));
  JPH::Shape::ShapeResult result = shape_settings.Create();

  if(!result.IsValid()) {
    FREYA_LOG_ERROR("Failed to create a box collider - %s", result.GetError().c_str());
    return nullptr;
  }

  // Done!
  return result.Get();
}

ColliderRef collider_create(f32 radius) {
  // Create the Jolt shape

  JPH::SphereShapeSettings shape_settings(radius);
  JPH::Shape::ShapeResult result = shape_settings.Create();

  if(!result.IsValid()) {
    FREYA_LOG_ERROR("Failed to create a sphere collider - %s", result.GetError().c_str());
    return nullptr;
  }

  // Done!
  return result.Get();
}

ColliderRef collider_create(f32 half_height, f32 radius) {
  // Create the Jolt shape

  JPH::CapsuleShapeSettings shape_settings(half_height, radius);
  JPH::Shape::ShapeResult result = shape_settings.Create();

  if(!result.IsValid()) {
    FREYA_LOG_ERROR("Failed to create a capsule collider - %s", result.GetError().c_str());
    return nullptr;
  }

  // Done!
  return result.Get();
}

ColliderRef collider_create(const DynamicArray<Vec3>& points) {
  // Convert our points into Jolt vectors

  DynamicArray<JPH::Vec3> jolt_points;
  jolt_points.resize(points.size());

  for(sizei i = 0; i < points.size(); i++) {
    jolt_points[i] = vec3_to_jph_vec3(points[i]);
  }

  // Create the Jolt shape

  JPH::ConvexHullShapeSettings shape_settings((JPH::Vec3*)jolt_points.data(), jolt_points.size());
  JPH::Shape::ShapeResult result = shape_settings.Create();

  if(!result.IsValid()) {
    FREYA_LOG_ERROR("Failed to create a convex hull collider - %s", result.GetError().c_str());
    return nullptr;
  }

  // Done!
  return result.Get();
}

ColliderRef collider_create(const DynamicArray<Triangle>& triangles) {
  // Convert our triangles into Jolt triangles

  JPH::TriangleList jolt_triangles;
  jolt_triangles.resize(triangles.size());

  for(sizei i = 0; i < triangles.size(); i++) {
    const Triangle& tri = triangles[i];

    jolt_triangles[i].mV[0] = JPH::Float3(tri.points[0].x, tri.points[0].y, tri.points[0].z);
    jolt_triangles[i].mV[1] = JPH::Float3(tri.points[1].x, tri.points[1].y, tri.points[1].z);
    jolt_triangles[i].mV[2] = JPH::Float3(tri.points[2].x, tri.points[2].y, tri.points[2].z);
  }

  // Create the Jolt shape

  JPH::MeshShapeSettings shape_settings(jolt_triangles);
  shape_settings.Sanitize();
  
  JPH::Shape::ShapeResult result = shape_settings.Create();
  if(!result.IsValid()) {
    FREYA_LOG_ERROR("Failed to create a mesh shape collider - %s", result.GetError().c_str());
    return nullptr;
  }

  // Done!
  return result.Get();
}

ColliderRef collider_create(const DynamicArray<ColliderCompoundDesc>& colliders, 
                            const DynamicArray<BoxColliderDesc>& box_descs) {
  // Add all of the given colliders to the compound collider 

  JPH::StaticCompoundShapeSettings settings; 
  
  for(sizei i = 0; i < colliders.size(); i++) {
    JPH::BoxShapeSettings* shape_settings = new JPH::BoxShapeSettings(vec3_to_jph_vec3(box_descs[i].half_size));
    settings.AddShape(vec3_to_jph_vec3(colliders[i].position), quat_to_jph_quat(colliders[i].rotation), shape_settings);
  }

  // Create the shape 
  JPH::Shape::ShapeResult result = settings.Create();
  
  // Check for errors

  if(!result.IsValid()) {
    FREYA_LOG_ERROR("Failed to create a compound box collider - %s", result.GetError().c_str());
    return nullptr;
  }

  // Done!  
  return result.Get();
}

ColliderRef collider_create(const DynamicArray<ColliderCompoundDesc>& colliders, 
                            const DynamicArray<SphereColliderDesc>& sphere_descs) {
  // Add all of the given colliders to the compound collider 

  JPH::StaticCompoundShapeSettings settings; 
  
  for(sizei i = 0; i < colliders.size(); i++) {
    JPH::SphereShapeSettings* shape_settings = new JPH::SphereShapeSettings(sphere_descs[i].radius);
    settings.AddShape(vec3_to_jph_vec3(colliders[i].position), quat_to_jph_quat(colliders[i].rotation), shape_settings);
  }

  // Create the shape 
  JPH::Shape::ShapeResult result = settings.Create();
  
  // Check for errors

  if(!result.IsValid()) {
    FREYA_LOG_ERROR("Failed to create a compound sphere collider - %s", result.GetError().c_str());
    return nullptr;
  }

  // Done!  
  return result.Get();
}

ColliderRef collider_create(const DynamicArray<ColliderCompoundDesc>& colliders, 
                            const DynamicArray<CapsuleColliderDesc>& capsule_descs) {
  // Add all of the given colliders to the compound collider 

  JPH::StaticCompoundShapeSettings settings; 

  for(sizei i = 0; i < colliders.size(); i++) {
    JPH::CapsuleShapeSettings* shape_settings = new JPH::CapsuleShapeSettings(capsule_descs[i].half_height, capsule_descs[i].radius);
    settings.AddShape(vec3_to_jph_vec3(colliders[i].position), quat_to_jph_quat(colliders[i].rotation), shape_settings);
  }

  // Create the shape 
  JPH::Shape::ShapeResult result = settings.Create();
  
  // Check for errors

  if(!result.IsValid()) {
    FREYA_LOG_ERROR("Failed to create a compound sphere collider - %s", result.GetError().c_str());
    return nullptr;
  }

  // Done!  
  return result.Get();
}

ColliderRef collider_create(const DynamicArray<ColliderCompoundDesc>& colliders, 
                            const DynamicArray<ConvexHullColliderDesc>& convex_descs) {
  // Add all of the given colliders to the compound collider 

  JPH::StaticCompoundShapeSettings settings; 

  for(sizei i = 0; i < colliders.size(); i++) {
    // Convert our vectors to Jolt vectors

    JPH::ConvexHullShapeSettings* shape_settings = new JPH::ConvexHullShapeSettings();
    shape_settings->mPoints.resize(convex_descs[i].points.size());

    for(sizei j = 0; j < convex_descs[i].points.size(); j++) {
      shape_settings->mPoints[j] = vec3_to_jph_vec3(convex_descs[i].points[j]);
    }

    // Add the shape
    settings.AddShape(vec3_to_jph_vec3(colliders[i].position), quat_to_jph_quat(colliders[i].rotation), shape_settings);
  }

  // Create the Jolt shape
  JPH::Shape::ShapeResult result = settings.Create();
  
  // Check for errors

  if(!result.IsValid()) {
    FREYA_LOG_ERROR("Failed to create a compound convex hull collider - %s", result.GetError().c_str());
    return nullptr;
  }

  // Done!
  return result.Get();
}

AABox collider_get_local_aabb(const ColliderRef collider) {
  JPH::AABox aabb = collider->GetLocalBounds();
  return AABox {
    .min = jph_vec3_to_vec3(aabb.mMin), 
    .max = jph_vec3_to_vec3(aabb.mMax), 
  };
}

/// Collider functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Character body functions

CharacterRef character_body_create(const CharacterBodyDesc& desc) {
  // Setup the character's settings

  JPH::Ref<JPH::CharacterSettings> settings = new JPH::CharacterSettings();

  settings->mLayer         = (JPH::ObjectLayer)desc.layer; 
  settings->mMaxSlopeAngle = desc.max_slope_angle; 
  settings->mMass          = desc.mass; 
  settings->mFriction      = desc.friction; 
  settings->mGravityFactor = desc.gravity_factor;

  settings->mUp    = vec3_to_jph_vec3(desc.up_axis);
  settings->mShape = desc.collider;

  // Create the character

  JPH::Ref<JPH::Character> character = new JPH::Character(settings, 
                                                          vec3_to_jph_vec3(desc.position), 
                                                          quat_to_jph_quat(desc.rotation), 
                                                          (JPH::uint64)desc.user_data,
                                                          &s_world->physics_system);

  // Done!
  return character;
}

void character_body_update(CharacterRef character, f32 collision_tolerance) {
  character->PostSimulation(collision_tolerance);
}

void character_body_set_position(CharacterRef character, const Vec3& position) {
  character->SetPosition(vec3_to_jph_vec3(position));
}

void character_body_set_rotation(CharacterRef character, const Quat& rotation) {
  character->SetRotation(quat_to_jph_quat(rotation));
}

void character_body_set_rotation(CharacterRef character, const Vec3& axis, f32 angle) {
  character->SetRotation(quat_to_jph_quat(quat_angle_axis(axis, angle)));
}

void character_body_set_linear_velocity(CharacterRef character, const Vec3& velocity) {
  character->SetLinearVelocity(vec3_to_jph_vec3(velocity));
}

void character_body_set_layer(CharacterRef character, PhysicsObjectLayer layer) {
  character->SetLayer((JPH::ObjectLayer)layer);
}

void character_body_set_slope_angle(CharacterRef character, f32 max_slope_angle) {
  character->SetMaxSlopeAngle(max_slope_angle);
}

void character_body_set_collider(CharacterRef character, const ColliderRef collider, f32 max_penetration_depth) {
  character->SetShape(collider, max_penetration_depth);
}

void character_body_activate(CharacterRef character) {
  character->Activate();
}

void character_body_apply_linear_velocity(CharacterRef character, const Vec3& velocity) {
  character->AddLinearVelocity(vec3_to_jph_vec3(velocity));
}

void character_body_apply_impulse(CharacterRef character, const Vec3& impulse) {
  character->AddImpulse(vec3_to_jph_vec3(impulse));
}

Vec3 character_body_get_position(const CharacterRef character) {
  return jph_vec3_to_vec3(character->GetPosition());
}

Vec3 character_body_get_com_position(const CharacterRef character) {
  return jph_vec3_to_vec3(character->GetCenterOfMassPosition());
}

Quat character_body_get_rotation(const CharacterRef character) {
  return jph_quat_to_quat(character->GetRotation());
}

Vec3 character_body_get_linear_velocity(const CharacterRef character) {
  return jph_vec3_to_vec3(character->GetLinearVelocity());
}

PhysicsObjectLayer character_body_get_layer(const CharacterRef character) {
  return (PhysicsObjectLayer)character->GetLayer();
}

f32 character_body_get_slope_angle(const CharacterRef character) {
  return character->GetCosMaxSlopeAngle();
}

void character_body_get_transform(const CharacterRef character, Transform& out_trans) {
  transform_translate(out_trans, jph_vec3_to_vec3(character->GetCenterOfMassPosition()));
  transform_rotate(out_trans, jph_quat_to_quat(character->GetRotation()));

  transform_apply(out_trans);
}

GroundState character_body_query_ground_state(const CharacterRef character) {
  return jph_ground_state_top_ground_state(character->GetGroundState());
}

bool character_body_is_supported(const CharacterRef character) {
  return character->IsSupported();
}

bool character_body_is_slope_too_steep(const CharacterRef character, const Vec3& surface_normal) {
  return character->IsSlopeTooSteep(vec3_to_jph_vec3(surface_normal));
}

Vec3 character_body_get_ground_position(const CharacterRef character) {
  return jph_vec3_to_vec3(character->GetGroundPosition());
}

Vec3 character_body_get_ground_normal(const CharacterRef character) {
  return jph_vec3_to_vec3(character->GetGroundNormal());
}

Vec3 character_body_get_ground_velocity(const CharacterRef character) {
  return jph_vec3_to_vec3(character->GetGroundVelocity());
}

PhysicsBodyID character_body_get_ground_body(const CharacterRef character) {
  return character->GetGroundBodyID();
}

bool character_body_cast_ray(const CharacterRef character, const RayCastDesc& cast_desc) {
  JPH::TransformedShape trans_shape = character->GetTransformedShape();
 
  JPH::RayCast ray(vec3_to_jph_vec3(cast_desc.origin), vec3_to_jph_vec3(cast_desc.direction * cast_desc.distance));
  JPH::RayCastResult ray_result; 

  return trans_shape.CastRay(JPH::RRayCast(ray), ray_result);
}

/// Character body functions
///---------------------------------------------------------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
