#include "app.h"

#include <freya.h>
#include <imgui.h>

/// ----------------------------------------------------------------------
/// App
struct App {
  freya::Window* window;
  freya::AssetGroupID group_id;

  freya::EntityWorld world; 
  freya::EntityID camera_entt, cube_entt;

  freya::String current_entt = "NONE";
};

static App s_app;
/// App
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// Callbacks

static bool on_raycast_hit(const freya::Event& event, const void* dispatcher, const void* listener) {
  // Get the entity ID
  freya::EntityID entt = (freya::EntityID)freya::physics_body_get_user_data(event.cast_result.body);

  // Change the name of the current entity 

  freya::SceneComponent& scene = freya::entity_get_component<freya::SceneComponent>(s_app.world, entt);
  s_app.current_entt           = scene.tag;

  // Done!
  return true;
}

/// Callbacks
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// App functions 

bool app_init(const freya::Args& args, freya::Window* window) {
  // Renderer init
  
  freya::renderer_set_clear_color(freya::Vec4(0.1f, 0.1f, 0.1f, 1.0f));
  freya::renderer_submit_world(&s_app.world);

  // Window init
  
  s_app.window = window;
  freya::input_cursor_show(false);

  // Editor init
  freya::gui_init(window);

  // Assets init
  
  s_app.group_id = freya::asset_group_create("app_assets");
  
  freya::asset_group_build(s_app.group_id, "../../assets/assets_list.lua", "assets.frpkg");
  freya::asset_group_load_package(s_app.group_id, "assets.frpkg");

  // Camera entity init
  {
    freya::EntityDesc entt_desc = {
      .position = freya::Vec3(10.0f, 0.0f, 10.0f),
      .tag      = "Camera",
    };
    s_app.camera_entt = freya::entity_create(s_app.world, entt_desc);

    freya::entity_add_camera(s_app.world, s_app.camera_entt, freya::CameraDesc{});
    freya::entity_add_camera_controller(s_app.world, s_app.camera_entt, 20.0f, 0.1f, freya::Vec3(0.0f), freya::entity_free_camera_controller_func);

    freya::entity_add_directional_light(s_app.world, s_app.camera_entt, freya::Vec3(1.0f, -1.0f, 0.0f));
    freya::entity_add_skybox(s_app.world, 
                             s_app.camera_entt, 
                             freya::asset_group_get_id(s_app.group_id, "corona"), 
                             freya::Vec3(0.025f));
  }

  // Cube init
  {
    // 
    // Assets init
    //

    freya::AssetID mesh_id = freya::asset_group_push_mesh(s_app.group_id, freya::MESH_CUBE);

    freya::MaterialDesc mat_desc = {
      .name = "cube_material", 

      .albedo_id    = freya::asset_group_get_id(s_app.group_id, "PaintedMetal_BaseColor"),
      .roughness_id = freya::asset_group_get_id(s_app.group_id, "PaintedMetal_Roughness"),
      .metallic_id  = freya::asset_group_get_id(s_app.group_id, "PaintedMetal_Metallic"),
      .normal_id    = freya::asset_group_get_id(s_app.group_id, "PaintedMetal_Normal"),
    };
    freya::AssetID material_id = freya::asset_group_push_material(s_app.group_id, mat_desc);

    freya::EntityDesc entt_desc = {
      .position = freya::Vec3(10.0f, 5.0f, 10.0f),
      .scale    = freya::Vec3(1.0f),

      .tag = "Cube",
    };

    s_app.cube_entt = freya::entity_create(s_app.world, entt_desc); 
    freya::entity_add_mesh(s_app.world, s_app.cube_entt, mesh_id, material_id);

    // 
    // Character init 
    //

    // Body init

    freya::PhysicsBodyDesc body_desc = {
      .type   = freya::PHYSICS_BODY_DYNAMIC,
      .layers = freya::PHYSICS_OBJECT_LAYER_0,
      
      .collider = freya::collider_create(entt_desc.scale / 2.0f),
    };
    freya::entity_add_dynamic_body(s_app.world, s_app.cube_entt, body_desc);
  }

  // Ground init
  {
    freya::AssetID mesh_id = freya::asset_group_push_mesh(s_app.group_id, freya::MESH_CUBE);

    freya::MaterialDesc mat_desc = {
      .name = "ground_material", 

      .albedo_id = freya::asset_group_get_id(s_app.group_id, "brickwall"),
      .normal_id = freya::asset_group_get_id(s_app.group_id, "brickwall_normal"),
    };
    freya::AssetID material_id = freya::asset_group_push_material(s_app.group_id, mat_desc);

    freya::EntityDesc entt_desc = {
      .position = freya::Vec3(10.0f, -1.0f, 10.0f),
      .scale    = freya::Vec3(12.0f),

      .tag = "Ground",
    };

    freya::EntityID entt = freya::entity_create(s_app.world, entt_desc); 
    freya::entity_add_mesh(s_app.world, entt, mesh_id, material_id);
    
    // 
    // Physics init 
    //

    // Body init

    freya::PhysicsBodyDesc body_desc = {
      .layers   = freya::PHYSICS_OBJECT_LAYER_0,
      .collider = freya::collider_create(entt_desc.scale / 2.0f),
    };
    freya::StaticBodyComponent& body = freya::entity_add_static_body(s_app.world, entt, body_desc);
  }

  // Listen to events
  freya::event_register(freya::EVENT_PHYSICS_RAYCAST_HIT, on_raycast_hit);

  // Done!
  return true;
}

void app_shutdown() {
  freya::entity_world_clear(s_app.world);
  freya::asset_group_destroy(s_app.group_id);
  
  freya::gui_shutdown();
}

void app_update(freya::f32 dt) {
  // Quit the application when the specified exit key is pressed
  
  if(freya::input_key_pressed(freya::KEY_ESCAPE)) {
    freya::event_dispatch(freya::Event{.type = freya::EVENT_APP_QUIT});
    return;
  }

  // Enable/disable debug mode

  if(freya::input_key_pressed(freya::KEY_F1)) {
    freya::gui_toggle_active();
    freya::input_cursor_show(freya::gui_is_active());

    freya::entity_camera_controller_toggle_active(s_app.world, s_app.camera_entt);
  }

  //
  // Moving the cube entity 
  //
    
  if(freya::input_key_pressed(freya::KEY_SPACE)) {
    freya::DynamicBodyComponent& body = freya::entity_get_component<freya::DynamicBodyComponent>(s_app.world, s_app.cube_entt);
    freya::physics_body_apply_linear_velocity(body.body, freya::Vec3(0.0f, 10.0f, 0.0)); 
  }

  // 
  // Pick an entity 
  //
  
  if(freya::input_button_pressed(freya::MOUSE_BUTTON_LEFT)) {
    freya::Camera& camera = freya::entity_get_component<freya::Camera>(s_app.world, s_app.camera_entt);
    freya::Vec2 mouse_pos = freya::input_mouse_position();

    freya::RayCastDesc ray_desc = freya::camera_screen_to_world_space(camera, mouse_pos);
    if(!freya::physics_world_cast_ray(ray_desc)) {
      s_app.current_entt = "NONE";
    }
  }

  // Update
  freya::entity_world_update(s_app.world, dt);
}

void app_render_gui() {
  if(!freya::gui_is_active()) {
    return;
  }

  freya::gui_begin(); 
 
  // Debug
  freya::gui_debug_info();

  // Editor
   
  freya::gui_begin_panel("Editor");
  freya::gui_edit_entity_world("Main", s_app.world);
  ImGui::Text("%s", s_app.current_entt.c_str());
  freya::gui_end_panel();

  freya::gui_end();
}

/// App functions 
/// ----------------------------------------------------------------------
