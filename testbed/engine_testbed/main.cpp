#include <freya.h>

#include <imgui.h>
#include <imgui_stdlib.h>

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
      .name = "Entity material", 

      .albedo_id    = freya::asset_group_get_id(level->group_id, "PaintedMetal_BaseColor"),
      .roughness_id = freya::asset_group_get_id(level->group_id, "PaintedMetal_Roughness"),
      .metallic_id  = freya::asset_group_get_id(level->group_id, "PaintedMetal_Metallic"),
      .normal_id    = freya::asset_group_get_id(level->group_id, "PaintedMetal_Normal"),
    };
    level->assets["entity_material"] = freya::asset_group_push_material(level->group_id, mat_desc);

    // Model init 
    level->assets["behelit"] = freya::asset_group_get_id(level->group_id, "behelit"); 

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

  // Model init 
  {
    freya::EntityDesc entt_desc = {
      .position = freya::Vec3(10.0f, 5.0f, 10.0f),
      .scale    = freya::Vec3(1.0f),

      .tag = "Behelit",
    };

    freya::EntityID entt = freya::entity_create(level->world, entt_desc); 
    freya::entity_add_model(level->world, entt, level->assets["behelit"]);
  }
  
  // Ground init
  {
    freya::EntityDesc entt_desc = {
      .position = freya::Vec3(10.0f, -1.0f, 10.0f),
      .scale    = freya::Vec3(12.0f),

      .tag = "Ground",
    };

    freya::EntityID entt = freya::entity_create(level->world, entt_desc); 
    freya::entity_add_mesh(level->world, entt, level->assets["cube_mesh"], level->assets["entity_material"]);
  }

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
}

void main_level_gui(freya::Level* level) {
  freya::gui_begin_panel(level->name.c_str());
  freya::gui_edit_entity_world("Main", level->world);
  freya::gui_end_panel();
}

/// Main level functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Main function

int main(int argc, char* argv[]) {
  // Engine init

  freya::EngineDesc engine_desc {
    .window_title = "Freya Testbed", 
    .window_size  = freya::IVec2(1600, 900), 
    .window_flags  = (freya::i32)(freya::WINDOW_FLAGS_CENTER_MOUSE),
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
