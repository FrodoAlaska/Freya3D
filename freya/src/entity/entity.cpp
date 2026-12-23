#include "freya_entity.h"
#include "freya_event.h"
#include "freya_logger.h"
#include "freya_render.h"
#include "freya_input.h"
#include "freya_math.h"
#include "freya_gui.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

/// ----------------------------------------------------------------------
/// EntityWorld functions

void entity_world_clear(EntityWorld& world) {
  // Destroy each entity

  auto view = world.view<EntityID>();
  for(auto entt : view) {
    entity_destroy(world, entt);
  }

  // Goodbye, cruel world!
  world.clear();
}

void entity_world_update(EntityWorld& world, const f32 delta_time) {
  FREYA_PROFILE_FUNCTION();
  
  // DynamicBodyComponent
  {
    FREYA_PROFILE_FUNCTION_NAMED("entity_world_update(DynamicBodyComponent)");
    
    auto view = world.view<DynamicBodyComponent, Transform>();
    for(auto entt : view) {
      DynamicBodyComponent& body = view.get<DynamicBodyComponent>(entt);
      Transform& transform       = view.get<Transform>(entt);
      
      // Only change the position if there is a mismatch 
       
      Vec3 body_pos = physics_body_get_position(body.body);
      if(!vec3_is_equal(transform._position, body_pos)) {
        transform_translate(transform, body_pos);
      }
      
      // Only change the position if there is a mismatch 
       
      Quat body_rot = physics_body_get_rotation(body.body);
      if(!quat_is_equal(transform._rotation, body_pos)) {
        transform_rotate(transform, body_rot);
      }
    }
  }
  
  // CharacterComponent
  {
    FREYA_PROFILE_FUNCTION_NAMED("entity_world_update(CharacterComponent)");
    
    auto view = world.view<CharacterComponent, Transform>();
    for(auto entt : view) {
      CharacterComponent& body = view.get<CharacterComponent>(entt);
      Transform& transform     = view.get<Transform>(entt);
     
      // Update the character
      character_body_update(body.character, body.collision_tolerance);
      
      // Only change the position if there is a mismatch 
       
      Vec3 body_pos = character_body_get_position(body.character);
      if(!vec3_is_equal(transform._position, body_pos)) {
        transform_translate(transform, body_pos);
      }
      
      // Only change the position if there is a mismatch 
       
      Quat body_rot = character_body_get_rotation(body.character);
      if(!quat_is_equal(transform._rotation, body_pos)) {
        transform_rotate(transform, body_rot);
      }
    }
  }
  
  // CameraControllerComponent
  {
    FREYA_PROFILE_FUNCTION_NAMED("entity_world_update(CameraControllerComponent)");
    
    auto view = world.view<Transform, Camera, CameraControllerComponent>();
    for(auto entt : view) {
      // Gather the important components

      Camera& camera                        = view.get<Camera>(entt);
      CameraControllerComponent& controller = view.get<CameraControllerComponent>(entt);

      Transform& transform = view.get<Transform>(entt);

      // Update the controller 

      if(controller.move_func && controller.can_update) {
        controller.move_func(world, entt, delta_time);
      }
    }
  }

  // SceneComponent
  {
    FREYA_PROFILE_FUNCTION_NAMED("entity_world_update(SceneComponent)");

    // Get the main camera

    Camera* main_cam = nullptr;
    auto cam_view    = world.view<Camera>();

    for(auto entt : cam_view) {
      main_cam = &cam_view.get<Camera>(entt);
      break;
    }

    // Go through each scene component to calculate the transform hierarchy

    auto view = world.view<SceneComponent, Transform>();
    for(auto entt : view) {
      // 
      // Calculat the transform 
      //

      // Get the required components

      SceneComponent& scene = view.get<SceneComponent>(entt); 
      Transform& transform  = view.get<Transform>(entt);
      
      bool can_update = false;
      bool has_parent = false;

      // Decide when exactly to update the transform and how to update it 
      // depending if the entity has a parent or not

      if(scene.parent != ENTITY_NULL) {
        Transform& parent_transform = view.get<Transform>(scene.parent);

        can_update = (parent_transform._is_dirty || transform._is_dirty);
        has_parent = true;
      }
      else {
        can_update = transform._is_dirty;
      }

      // Update the transform if it's needed

      if(!can_update) {
        continue;
      }

      scene.local_transform = transform_apply(transform);
      scene.world_transform = scene.local_transform;

      if(has_parent) {
        scene.world_transform = world.get<SceneComponent>(scene.parent).world_transform * scene.world_transform;
      }

      // 
      // Frustum culling 
      //
       
      // We have a valid camera? 

      if(!main_cam) {
        continue;
      }

      // Check against the entity's bounds
      // @TODO (Camera/frustum culling) 
      // if(camera_check_bounds(*main_cam, scene.bounds)) {
      //   entity_add_or_replace_component<OcclusionFlag>(world, entt); 
      // }
      // else {
      //   world.remove<OcclusionFlag>(entt);
      // }
    }
  } 
  
  // Timers
  {
    FREYA_PROFILE_FUNCTION_NAMED("entity_world_update(TimerComponent)");

    auto view = world.view<TimerComponent>();
    for(auto entt : view) {
      TimerComponent& comp = view.get<TimerComponent>(entt);
      timer_update(comp.timer, delta_time);

      if(comp.timer.has_runout && comp.runout_func) {
        comp.runout_func(world, entt, comp.user_data);
      }
    }
  }
  
  // Camera
  {
    FREYA_PROFILE_FUNCTION_NAMED("entity_world_update(Camera)");

    auto view = world.view<Camera, SceneComponent, Transform>();
    for(auto entt : view) {
      // Gather the important components
      
      Camera& camera       = view.get<Camera>(entt);
      Transform& transform = view.get<Transform>(entt);

      SceneComponent& scene = view.get<SceneComponent>(entt);
     
      // Update the matrices

      camera.transform = scene.local_transform; 
      camera.aspect    = renderer_get_aspect_ratio();

      camera.view       = mat4_inverse(camera.transform);
      camera.projection = mat4_perspective(FREYA_TO_RADIANS(camera.fov),
                                           camera.aspect,
                                           camera.near_plane, 
                                           camera.far_plane);

      camera.view_projection = (camera.projection * camera.view);
       
      // Update the camera's internals
      camera_update_internals(camera, transform);
    }
  }
  
  // Animator
  {
    FREYA_PROFILE_FUNCTION_NAMED("entity_world_update(Animator)");

    auto view = world.view<Animator, BillboardComponent>();
    for(auto entt : view) {
      Animator& anim = view.get<Animator>(entt);
      animator_update(anim, delta_time);
      
      BillboardComponent& bill = view.get<BillboardComponent>(entt);
      bill.texture             = *anim.current;
    }
  }
  
  // Point lights
  {
    FREYA_PROFILE_FUNCTION_NAMED("entity_world_update(PointLightComponent)");

    auto view = world.view<PointLightComponent, Transform>();
    for(auto entt : view) {
      PointLightComponent& light = view.get<PointLightComponent>(entt);
      Transform& transform       = view.get<Transform>(entt); 

      light.position = transform._position;
    }
  }
}

/// EntityWorld functions
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// EntityID functions

EntityID entity_create(EntityWorld& world, const EntityDesc& desc) {
  // Generate an entity ID
  EntityID entt_id = world.create();

  // Add a transform component  

  Transform& transform = entity_add_component<Transform>(world, entt_id); 
  transform_translate(transform, desc.position); 
  transform_rotate(transform, desc.rotation); 
  transform_scale(transform, desc.scale);

  // Add the main scene component 
  
  SceneComponent& scene = entity_add_component<SceneComponent>(world, entt_id);
  scene.tag             = desc.tag; 
  scene.parent          = desc.parent;
  scene.local_transform = transform_apply(transform);
  scene.world_transform = scene.local_transform;

  if(scene.parent != ENTITY_NULL) {
    scene.world_transform = world.get<SceneComponent>(scene.parent).world_transform * scene.world_transform;
  }

  // Dispatch an event

  Event event = {
    .type = EVENT_ENTITY_ADDED, 
    .entt = entt_id,
  };
  event_dispatch(event);

  // Done!
  return entt_id;
}

void entity_destroy(EntityWorld& world, EntityID& entt) {
  // Dispatch an event

  Event event = {
    .type = EVENT_ENTITY_DESTROYED, 
    .entt = entt,
  };
  event_dispatch(event);

  // Destroy any components that require it 

  if(entity_has_component<NoiseGenerator*>(world, entt)) {
    NoiseGenerator* gen = entity_get_component<NoiseGenerator*>(world, entt);
    noise_generator_destroy(gen);
  }
  
  if(entity_has_component<StaticBodyComponent>(world, entt)) {
    StaticBodyComponent& body = entity_get_component<StaticBodyComponent>(world, entt);
    physics_world_remove_and_destroy_body(body.body);
  }
  
  if(entity_has_component<DynamicBodyComponent>(world, entt)) {
    DynamicBodyComponent& body = entity_get_component<DynamicBodyComponent>(world, entt);
    physics_world_remove_and_destroy_body(body.body);
  }
  
  if(entity_has_component<CharacterComponent>(world, entt)) {
    CharacterComponent& body = entity_get_component<CharacterComponent>(world, entt);
    physics_world_remove_character(body.character);
  }

  // Destroy the entity in the world
  world.destroy(entt); 
}

Camera& entity_add_camera(EntityWorld& world, EntityID& entt, const CameraDesc& desc) {
  // Get the required components

  Transform& transform = world.get<Transform>(entt);
  Camera& camera       = world.emplace<Camera>(entt); 
 
  // Fill the camera's information

  camera.fov      = desc.fov;
  camera.exposure = desc.exposure;

  camera.near_plane = desc.near_plane;
  camera.far_plane  = desc.far_plane;

  camera.near_width  = 0.0f; 
  camera.near_height = 0.0f;

  camera.aspect = renderer_get_aspect_ratio();

  camera.transform  = Mat4(1.0f);
  camera.view       = Mat4(1.0f);
  camera.projection = Mat4(1.0f);

  // Update the camera's internals
  camera_update_internals(camera, transform);

  // Done!
  return camera;
}

CameraControllerComponent& entity_add_camera_controller(EntityWorld& world, 
                                                        EntityID& entt, 
                                                        f32 speed, 
                                                        f32 sensitivity, 
                                                        const Vec3& offset,
                                                        const OnCameraControllerMoveFn& move_func) {
  CameraControllerComponent controller = {};
  
  controller.yaw   = -90.0f;
  controller.pitch = 0.0f;

  controller.speed       = speed;
  controller.sensitivity = sensitivity; 

  controller.offset = offset;

  controller.can_update = true;
  controller.move_func  = move_func;

  return world.emplace<CameraControllerComponent>(entt, controller);
}

AudioSourceID& entity_add_audio_source(EntityWorld& world, 
                                       EntityID& entt, 
                                       AudioSourceDesc& desc, 
                                       const AssetID& audio_buffer_id) {
  Transform& transform = world.get<Transform>(entt);

  desc.position      = transform._position; 
  desc.buffers[0]    = asset_group_get_audio_buffer(audio_buffer_id);
  desc.buffers_count = 1;

  return world.emplace<AudioSourceID>(entt, audio_source_create(desc));
}

NoiseGenerator* entity_add_noise_generator(EntityWorld& world, EntityID& entt, const NoiseGeneratorDesc& desc) {
  NoiseGenerator* gen = noise_generator_create(desc);
  return world.emplace<NoiseGenerator*>(entt, gen);
}

TimerComponent& entity_add_timer(EntityWorld& world, 
                                 EntityID& entt, 
                                 const TimerDesc& desc, 
                                 const OnTimerRunoutFn& runout_func, 
                                 void* user_data) {
  Timer timer; 
  timer_create(timer, desc);

  return world.emplace<TimerComponent>(entt, timer, runout_func, user_data);
}

Animator& entity_add_animator(EntityWorld& world, EntityID& entt, const AnimatorDesc& desc) {
  Animator anim;
  animator_create(anim, desc);

  return world.emplace<Animator>(entt, anim);
}

DirectionalLightComponent& entity_add_directional_light(EntityWorld& world, 
                                                        EntityID& entt, 
                                                        const Vec3& direction, 
                                                        const Vec3& color, 
                                                        bool active) {
  return world.emplace<DirectionalLightComponent>(entt, direction, color, active); 
}

PointLightComponent& entity_add_point_light(EntityWorld& world, 
                                            EntityID& entt, 
                                            const Vec3& color, 
                                            f32 radius, 
                                            f32 fall_off) {
  Transform& transform = world.get<Transform>(entt);
  return world.emplace<PointLightComponent>(entt, transform._position, color, radius, fall_off); 
}

SkyboxComponent& entity_add_skybox(EntityWorld& world, 
                                   EntityID& entt, 
                                   const AssetID& cubemap_id, 
                                   const Vec3& ambient_color) {
  return world.emplace<SkyboxComponent>(entt, asset_group_get_cubemap(cubemap_id), ambient_color);
}

MeshComponent& entity_add_mesh(EntityWorld& world, 
                               EntityID& entt, 
                               const AssetID& mesh_id, 
                               const AssetID& material_id) {
  // Get the required assets

  const Material& default_mat = renderer_get_defaults().material; 
  Mesh& mesh                  = asset_group_get_mesh(mesh_id);

  // Update the scene's bounds 

  SceneComponent& scene = entity_get_component<SceneComponent>(world, entt);
  scene.bounds          = mesh.bounds;

  // Done!
  return world.emplace<MeshComponent>(entt, 
                                      mesh, 
                                      (material_id.is_valid() ? asset_group_get_material(material_id) : default_mat));
}

ModelComponent& entity_add_model(EntityWorld& world, EntityID& entt, const AssetID& model_id) {
  // Queue each mesh entity

  Model* model         = asset_group_get_model(model_id);
  Transform& transform = entity_get_component<Transform>(world, entt); 

  DynamicArray<EntityID> meshes;
  meshes.reserve(model->meshes.size());

  for(sizei i = 0; i < model->meshes.size(); i++) {
    // Get the required material index
    i8 mat_index = model->material_remaps[i];

    // Create the entity 

    EntityDesc entt_desc = {
      .tag    = model->meshes[i].name, 
      .parent = entt, 
    };
    EntityID mesh_entt = entity_create(world, entt_desc);

    // Add the mesh component
    world.emplace<MeshComponent>(mesh_entt, model->meshes[i], model->materials[mat_index]); 

    // Add the mesh entity to the model 
    meshes.emplace_back(mesh_entt); 
  }

  // Done!
  return world.emplace<ModelComponent>(entt, model, meshes);
}

BillboardComponent& entity_add_billboard(EntityWorld& world, 
                                         EntityID& entt, 
                                         const AssetID& texture_id) {
  // Get the correct texture

  Texture texture = {};
  if(texture_id.get_id() != ASSET_ID_INVALID) {
    texture = asset_group_get_texture(texture_id);
  }

  // Update the scene's bounds 

  SceneComponent& scene = entity_get_component<SceneComponent>(world, entt);
  scene.bounds          = renderer_get_defaults().billboard_mesh.bounds;
  
  // Done!
  return world.emplace<BillboardComponent>(entt, texture);
}

StaticBodyComponent& entity_add_static_body(EntityWorld& world, 
                                            EntityID& entt, 
                                            PhysicsBodyDesc& desc, 
                                            const OnCollisionFn& enter_func, 
                                            const OnCollisionFn& exit_func, 
                                            const OnRayCastHitFn& ray_func) {
  Transform& transform = world.get<Transform>(entt);

  desc.position  = transform._position;
  desc.rotation  = transform._rotation;
  desc.type      = PHYSICS_BODY_STATIC;
  desc.user_data = (u64)entt;

  PhysicsBodyID body = physics_world_create_and_add_body(desc);
  return world.emplace<StaticBodyComponent>(entt, body, enter_func, exit_func, ray_func);
}

DynamicBodyComponent& entity_add_dynamic_body(EntityWorld& world, 
                                              EntityID& entt, 
                                              PhysicsBodyDesc& desc, 
                                              const OnCollisionFn& enter_func, 
                                              const OnCollisionFn& exit_func, 
                                              const OnRayCastHitFn& ray_func) {
  Transform& transform = world.get<Transform>(entt);

  desc.position  = transform._position;
  desc.rotation  = transform._rotation;
  desc.user_data = (u64)entt;

  PhysicsBodyID body = physics_world_create_and_add_body(desc);
  return world.emplace<DynamicBodyComponent>(entt, body, enter_func, exit_func, ray_func);
}

CharacterComponent& entity_add_character_body(EntityWorld& world, 
                                              EntityID& entt, 
                                              CharacterBodyDesc& desc, 
                                              const OnCollisionFn& enter_func,
                                              const OnCollisionFn& exit_func,
                                              const OnRayCastHitFn& ray_func,
                                              f32 collision_tolerance) {
  Transform& transform = world.get<Transform>(entt);

  desc.position  = transform._position;
  desc.rotation  = transform._rotation;
  desc.user_data = (u64)entt;

  CharacterRef character = character_body_create(desc);
  physics_world_add_character(character);

  return world.emplace<CharacterComponent>(entt, character, enter_func, exit_func, ray_func, collision_tolerance);
}

GUIComponent& entity_add_gui(EntityWorld& world, 
                             EntityID& entt, 
                             const String& name,
                             const OnGuiFn& gui_func,
                             void* user_data) {
  return world.emplace<GUIComponent>(entt, name, gui_func, user_data);
}

bool entity_on_collision_enter(EntityWorld& world, EntityID& entt, EntityID& other, const Vec3& normal, void* user_data) {
  OnCollisionFn coll_func = nullptr;

  // Retrieve the function from the correct component

  if(entity_has_component<StaticBodyComponent>(world, entt)) {
    coll_func = entity_get_component<StaticBodyComponent>(world, entt).enter_func;
  }
  else if(entity_has_component<DynamicBodyComponent>(world, entt)) {
    coll_func = entity_get_component<DynamicBodyComponent>(world, entt).enter_func;
  }
  else if(entity_has_component<CharacterComponent>(world, entt)) {
    coll_func = entity_get_component<CharacterComponent>(world, entt).enter_func;
  }

  // Call the function

  if(!coll_func) {
    return false;
  }

  // Done!
  
  coll_func(world, entt, other, normal, user_data);
  return true;
}

bool entity_on_collision_exit(EntityWorld& world, EntityID& entt, EntityID& other, const Vec3 normal, void* user_data) {
  OnCollisionFn coll_func = nullptr;

  // Retrieve the function from the correct component

  if(entity_has_component<StaticBodyComponent>(world, entt)) {
    coll_func = entity_get_component<StaticBodyComponent>(world, entt).exit_func;
  }
  else if(entity_has_component<DynamicBodyComponent>(world, entt)) {
    coll_func = entity_get_component<DynamicBodyComponent>(world, entt).exit_func;
  }
  else if(entity_has_component<CharacterComponent>(world, entt)) {
    coll_func = entity_get_component<CharacterComponent>(world, entt).exit_func;
  }

  // Call the function

  if(!coll_func) {
    return false;
  }

  // Done!
  
  coll_func(world, entt, other, normal, user_data);
  return true;
}

bool entity_on_raycast_hit(EntityWorld& world, 
                           EntityID& entt, 
                           const Vec3& point, 
                           const Vec3& direction, 
                           void* user_data) {
  OnRayCastHitFn hit_func = nullptr;

  // Retrieve the function from the correct component

  if(entity_has_component<StaticBodyComponent>(world, entt)) {
    hit_func = entity_get_component<StaticBodyComponent>(world, entt).ray_func;
  }
  else if(entity_has_component<DynamicBodyComponent>(world, entt)) {
    hit_func = entity_get_component<DynamicBodyComponent>(world, entt).ray_func;
  }
  else if(entity_has_component<CharacterComponent>(world, entt)) {
    hit_func = entity_get_component<CharacterComponent>(world, entt).ray_func;
  }

  // Call the function

  if(!hit_func) {
    return false;
  }

  // Done!
  
  hit_func(world, entt, point, direction, user_data);
  return true;
}

void entity_free_camera_controller_func(EntityWorld& world, EntityID& entt, f32 dt) {
  // Gather the important components

  Camera& camera                        = world.get<Camera>(entt);
  CameraControllerComponent& controller = world.get<CameraControllerComponent>(entt);

  Transform& transform = world.get<Transform>(entt);

  // Update the yaw and pitch values 

  Vec2 mouse_offset = (input_mouse_position() - input_last_mouse_position());

  controller.yaw   += (mouse_offset.x * controller.sensitivity);
  controller.pitch += (mouse_offset.y * controller.sensitivity);

  controller.pitch = clamp_float(controller.pitch, -CAMERA_MAX_DEGREES, CAMERA_MAX_DEGREES);
  camera.fov       = clamp_float(camera.fov, 1.0f, CAMERA_MAX_ZOOM);

  // Update the rotation

  Quat yaw_quat   = quat_angle_axis(Vec3( 0.0f, -1.0f, 0.0f), controller.yaw   * DEG2RAD);
  Quat pitch_quat = quat_angle_axis(Vec3(-1.0f,  0.0f, 0.0f), controller.pitch * DEG2RAD);

  transform_rotate(transform, yaw_quat * pitch_quat);

  // Update the vectors 

  Vec3 front = mat4_forward(camera.transform);
  Vec3 up    = mat4_up(camera.transform);
 
  // Move the controller

  f32 speed = (controller.speed * dt);

  if(input_key_down(KEY_W)) {
    transform_translate(transform, transform._position + front * speed);
  }
  else if(input_key_down(KEY_S)) {
    transform_translate(transform, transform._position - front * speed);
  }
  
  if(input_key_down(KEY_A)) {
    transform_translate(transform, transform._position - vec3_normalize(vec3_cross(front, up)) * speed);
  }
  else if(input_key_down(KEY_D)) {
    transform_translate(transform, transform._position + vec3_normalize(vec3_cross(front, up)) * speed);
  }
}

void entity_fps_camera_controller_func(EntityWorld& world, EntityID& entt, f32 dt) {
  // Gather the important components

  Camera& camera                        = world.get<Camera>(entt);
  CameraControllerComponent& controller = world.get<CameraControllerComponent>(entt);

  Transform& transform = world.get<Transform>(entt);

  // Update the yaw and pitch values 

  Vec2 mouse_offset = (input_mouse_position() - input_last_mouse_position());

  controller.yaw   += (mouse_offset.x * controller.sensitivity);
  controller.pitch += (mouse_offset.y * controller.sensitivity);

  controller.pitch = clamp_float(controller.pitch, -CAMERA_MAX_DEGREES, CAMERA_MAX_DEGREES);
  camera.fov       = clamp_float(camera.fov, 1.0f, CAMERA_MAX_ZOOM);

  // Update the rotation

  Quat yaw_quat   = quat_angle_axis(Vec3( 0.0f, -1.0f, 0.0f), controller.yaw   * DEG2RAD);
  Quat pitch_quat = quat_angle_axis(Vec3(-1.0f,  0.0f, 0.0f), controller.pitch * DEG2RAD);

  transform_rotate(transform, yaw_quat * pitch_quat);

  // Update the vectors 

  Vec3 front = mat4_forward(camera.transform);
  Vec3 up    = mat4_up(camera.transform);
 
  // Move the controller

  f32 speed = (controller.speed * dt);

  if(input_key_down(KEY_W)) {
    transform_translate(transform, transform._position + Vec3(front.x, 0.0f, front.z) * speed);
  }
  else if(input_key_down(KEY_S)) {
    transform_translate(transform, transform._position - Vec3(front.x, 0.0f, front.z) * speed);
  }
  
  if(input_key_down(KEY_A)) {
    transform_translate(transform, transform._position - vec3_normalize(vec3_cross(front, up)) * speed);
  }
  else if(input_key_down(KEY_D)) {
    transform_translate(transform, transform._position + vec3_normalize(vec3_cross(front, up)) * speed);
  }
}

void entity_camera_controller_toggle_active(EntityWorld& world, EntityID& entt) {
  // Set the active status of the controller

  CameraControllerComponent& controller = world.get<CameraControllerComponent>(entt);
  controller.can_update                 = !controller.can_update;
}

/// EntityID functions
/// ----------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
