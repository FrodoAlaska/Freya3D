#include <freya.h>

#include <imgui.h>
#include <imgui_stdlib.h>

///---------------------------------------------------------------------------------------------------------------------
/// MainState
struct MainState {
  freya::String current_entt = "NONE"; 
};

static MainState s_state;
/// MainState
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Callbacks

static bool on_raycast_hit(const freya::Event& event, const void* dispatcher, const void* listener) {
  freya::Level* level = (freya::Level*)listener;

  // Get the entity ID
  freya::EntityID entt = (freya::EntityID)freya::physics_body_get_user_data(event.cast_result.body);

  // Change the name of the current entity 

  freya::SceneComponent& scene = freya::entity_get_component<freya::SceneComponent>(level->world, entt);
  s_state.current_entt         = scene.tag;

  // Done!
  return true;
}

/// Callbacks
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Main level functions

bool main_level_load(freya::Level* level) {
  // Cursor init 
  freya::input_cursor_show(false);
  
  // Assets init
  
  level->group_id = freya::asset_group_create("level_assets");
  
  freya::asset_group_build(level->group_id, "../../assets/assets_list.lua", "assets.frpkg");
  freya::asset_group_load_package(level->group_id, "assets.frpkg");

  // 
  // Assets init 
  //
  {
    // Cube mesh init
    level->assets["cube_mesh"] = freya::asset_group_push_mesh(level->group_id, freya::MESH_CUBE);

    // Cube material init 
    
    freya::MaterialDesc mat_desc = {
      .name = "Cube material", 

      .albedo_id    = freya::asset_group_get_id(level->group_id, "PaintedMetal_BaseColor"),
      .roughness_id = freya::asset_group_get_id(level->group_id, "PaintedMetal_Roughness"),
      .metallic_id  = freya::asset_group_get_id(level->group_id, "PaintedMetal_Metallic"),
      .normal_id    = freya::asset_group_get_id(level->group_id, "PaintedMetal_Normal"),
    };
    level->assets["cube_material"] = freya::asset_group_push_material(level->group_id, mat_desc);

    // Ground material init
   
    mat_desc = {
      .name = "Ground material", 

      .albedo_id = freya::asset_group_get_id(level->group_id, "brickwall"),
      .normal_id = freya::asset_group_get_id(level->group_id, "brickwall_normal"),
    };
    level->assets["ground_material"] = freya::asset_group_push_material(level->group_id, mat_desc);

    // Cubemap init 
    level->assets["corona"] = freya::asset_group_get_id(level->group_id, "corona");
  }

  // 
  // Entities init 
  //
  
  // Camera init
  {
    freya::EntityDesc entt_desc = {
      .position = freya::Vec3(10.0f, 0.0f, 10.0f),
      .tag      = "Camera",
    };
    freya::EntityID entt = freya::entity_create(level->world, entt_desc);

    freya::entity_add_camera(level->world, entt, freya::CameraDesc{});
    freya::entity_add_camera_controller(level->world, 
                                        entt, 
                                        20.0f, 
                                        0.1f, 
                                        freya::Vec3(0.0f), 
                                        freya::entity_free_camera_controller_func);

    freya::entity_add_directional_light(level->world, entt, freya::Vec3(1.0f, -1.0f, 0.0f));
    freya::entity_add_skybox(level->world, 
                             entt, 
                             level->assets["corona"],
                             freya::Vec3(0.025f));

    level->entities["camera"] = entt;
  }

  // Cube init 
  {
    freya::EntityDesc entt_desc = {
      .position = freya::Vec3(10.0f, 5.0f, 10.0f),
      .scale    = freya::Vec3(1.0f),

      .tag = "Cube",
    };

    freya::EntityID entt = freya::entity_create(level->world, entt_desc); 
    freya::entity_add_mesh(level->world, entt, level->assets["cube_mesh"], level->assets["cube_material"]);

    // 
    // Character init 
    //

    // Body init

    freya::PhysicsBodyDesc body_desc = {
      .type   = freya::PHYSICS_BODY_DYNAMIC,
      .layers = freya::PHYSICS_OBJECT_LAYER_0,
      
      .collider = freya::collider_create(entt_desc.scale / 2.0f),
    };
    freya::entity_add_dynamic_body(level->world, entt, body_desc);
    
    level->entities["cube"] = entt;
  }
  
  // Ground init
  {
    freya::EntityDesc entt_desc = {
      .position = freya::Vec3(10.0f, -1.0f, 10.0f),
      .scale    = freya::Vec3(12.0f),

      .tag = "Ground",
    };

    freya::EntityID entt = freya::entity_create(level->world, entt_desc); 
    freya::entity_add_mesh(level->world, entt, level->assets["cube_mesh"], level->assets["ground_material"]);
    
    // 
    // Physics init 
    //

    // Body init

    freya::PhysicsBodyDesc body_desc = {
      .layers   = freya::PHYSICS_OBJECT_LAYER_0,
      .collider = freya::collider_create(entt_desc.scale / 2.0f),
    };
    freya::StaticBodyComponent& body = freya::entity_add_static_body(level->world, entt, body_desc);
  }
  
  // Listen to events
  freya::event_register(freya::EVENT_PHYSICS_RAYCAST_HIT, on_raycast_hit, level);

  // Done!
  return true;
}

void main_level_unload(freya::Level* level) {
  freya::entity_world_clear(level->world);
  freya::asset_group_destroy(level->group_id);
}

void main_level_update(freya::Level* level, freya::f32 dt) {
  // Quit the application when the specified exit key is pressed
  
  if(freya::input_key_pressed(freya::KEY_ESCAPE)) {
    freya::event_dispatch(freya::Event{.type = freya::EVENT_APP_QUIT});
    return;
  }
  
  // Enable/disable debug mode

  if(freya::input_key_pressed(freya::KEY_F1)) {
    freya::gui_toggle_active();
    freya::input_cursor_show(freya::gui_is_active());

    freya::entity_camera_controller_toggle_active(level->world, level->entities["camera"]);
  }
  
  //
  // Moving the cube entity 
  //
    
  if(freya::input_key_pressed(freya::KEY_SPACE)) {
    freya::DynamicBodyComponent& body = freya::entity_get_component<freya::DynamicBodyComponent>(level->world, level->entities["cube"]);
    freya::physics_body_apply_linear_velocity(body.body, freya::Vec3(0.0f, 10.0f, 0.0)); 
  }

  // 
  // Pick an entity 
  //
  
  if(freya::input_button_pressed(freya::MOUSE_BUTTON_LEFT)) {
    freya::Camera& camera = freya::entity_get_component<freya::Camera>(level->world, level->entities["camera"]);
    freya::Vec2 mouse_pos = freya::input_mouse_position();

    freya::RayCastDesc ray_desc = freya::camera_screen_to_world_space(camera, mouse_pos);
    if(!freya::physics_world_cast_ray(ray_desc)) {
      s_state.current_entt = "NONE";
    }
  }
}

void main_level_gui(freya::Level* level) {
  freya::gui_begin_panel(level->name.c_str());
  
  freya::gui_edit_entity_world("Main", level->world);
  ImGui::Text("%s", s_state.current_entt.c_str());
  
  freya::gui_end_panel();
}

/// Main level functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Main function

int main(int argc, char* argv[]) {
  // Engine init

  freya::EngineDesc engine_desc {
    .window_title = "Physics Testbed", 
    .window_size  = freya::IVec2(1600, 900),
    .window_flags = (freya::i32)(freya::WINDOW_FLAGS_CENTER_MOUSE),
  };
  freya::engine_init(engine_desc);

  // Main level init

  freya::LevelDesc level_desc = {
    .name = "Main level", 

    .load_func   = main_level_load, 
    .unload_func = main_level_unload,

    .update_func = main_level_update, 
    .gui_func    = main_level_gui,
  };

  freya::engine_push_level(level_desc);
  freya::engine_set_current_level("Main level");

  // Run! 
  return freya::engine_run();
}

// FREYA_MAIN(engine_main);

/// Main function
///---------------------------------------------------------------------------------------------------------------------
