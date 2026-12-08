#include "freya.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

/// ----------------------------------------------------------------------
/// Engine
struct Engine {
  /// Engine state

  EngineDesc engine_desc;
  Window* window;

  i32 exit_code = 0;

  /// Levels state 

  DynamicArray<Level*> levels;
  HashMap<String, i32> level_remaps;
  
  i32 current_level = -1;
  i32 next_level    = -1;
};

static Engine s_engine;
/// Engine
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// Macros

#define CHECK_VALID_CALLBACK(func, ...) if(func) func(__VA_ARGS__); 

/// Macros
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// Callbacks

static bool on_engine_quit(const Event& event, const void* dispatcher, const void* listener) {
  window_set_should_close(s_engine.window, true);
  return false;
}

/// Callbacks
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// Private functions

static void check_level_change() {
  // Everything is up to speed... no need to change anything

  if(s_engine.current_level == s_engine.next_level) {
    return; 
  }

  // Unload the current level (if there is one)

  if(s_engine.current_level != -1) {
    Level* current = s_engine.levels[s_engine.current_level];
    if(current->unload_func && !current->has_loaded) {
      current->unload_func(current);
      current->has_loaded = false;
    }
  }

  // Load the next level

  Level* next = s_engine.levels[s_engine.next_level];
  bool result = next->load_func(next);

  if(!result) {
    FREYA_LOG_ERROR("Failed to load level \'%s\'", next->name.c_str());
    return;
  }

  next->has_loaded = true;

  // Bring everything up to speed
  
  FREYA_LOG_TRACE("Successfully loaded level \'%s\'", next->name.c_str());

  s_engine.current_level = s_engine.next_level;

  // Change the engine's state to the current level 
  renderer_submit_world(&next->world);
}

/// Private functions
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// Engine functions

void engine_init(const EngineDesc& desc) {
  //
  // Init 
  //

  // Engine init
  s_engine.engine_desc = desc; 

  // Events init
  event_init();

  // Input init
  input_init();

  // Window init 
 
  WindowDesc window_desc = {
    .title         = desc.window_title, 
    .size          = desc.window_size,
    .flags         = desc.window_flags, 
    .samples_count = desc.samples_count,
  };

  s_engine.window = window_open(window_desc);
  FREYA_ASSERT(s_engine.window);

  // Useful input actions init
  
  InputAction action_desc = {
    .key_bind     = KEY_ENTER, 
    .mouse_bind   = MOUSE_BUTTON_LEFT, 
    .gamepad_bind = GAMEPAD_BUTTON_CROSS,
  };
  input_action_bind("ui-click", action_desc);
  
  action_desc = {
    .key_bind     = KEY_DOWN, 
    .gamepad_bind = GAMEPAD_BUTTON_DPAD_DOWN,
  };
  input_action_bind("ui-nav-down", action_desc);
  
  action_desc = {
    .key_bind     = KEY_UP, 
    .gamepad_bind = GAMEPAD_BUTTON_DPAD_UP,
  };
  input_action_bind("ui-nav-up", action_desc);
  
  // Asset manager init
  asset_manager_init();

  // Renderer init 
  renderer_init(s_engine.window);

  // Audio init
  audio_device_init(nullptr);
  
  // Physics world init

  PhysicsWorldDesc world_desc{};
  world_desc.layers_matrix[PHYSICS_OBJECT_LAYER_0][0] = PHYSICS_OBJECT_LAYER_0;
  world_desc.layers_matrix[PHYSICS_OBJECT_LAYER_0][1] = PHYSICS_OBJECT_LAYER_1;
  world_desc.layers_matrix[PHYSICS_OBJECT_LAYER_1][0] = PHYSICS_OBJECT_LAYER_1;
  world_desc.layers_matrix[PHYSICS_OBJECT_LAYER_1][1] = PHYSICS_OBJECT_LAYER_0;

  physics_world_init(world_desc);

  // GUI init 
  gui_init(s_engine.window);
  
  // Listen to events
  event_register(EVENT_APP_QUIT, on_engine_quit);

  // Some useful info
  FREYA_LOG_INFO("Successfully initialized the engine");
}

i32 engine_run() {
  FREYA_ASSERT(s_engine.current_level >= 0 || s_engine.next_level >= 0, "Invalid level index");
  
  // 
  // Main loop 
  //

  check_level_change();
  while(window_is_open(s_engine.window)) {
    Level* current_level = s_engine.levels[s_engine.current_level];
    f32 delta_time       = clock_get_delta_time();

    FREYA_ASSERT(current_level, "No current level is set!");

    // Poll for input events
    window_poll_events(s_engine.window);

    // Physics step
    physics_world_step();

    // Level update
   
    check_level_change();
    if(current_level->update_func) {
      current_level->update_func(current_level, delta_time);
    } 

    // Entity world update

    if(!current_level->is_paused) {
      physics_world_set_fixed_timestep(current_level->speed);
      entity_world_update(current_level->world, delta_time * current_level->speed);
    }

    // Render 

    renderer_prepare();
    renderer_commit();

    // Render GUI
     
    if(gui_is_active() && current_level->gui_func) {
      gui_begin();
      current_level->gui_func(current_level);
      gui_end();
    }

    // Update the internal systems

    input_update();
    clock_update();

    // Present
    window_swap_buffers(s_engine.window, s_engine.engine_desc.has_vsync);
  }

  //
  // Shutdown process 
  //

  // Unload all of the levels
  
  for(auto& level : s_engine.levels) {
    if(level->unload_func) {
      level->unload_func(level);
    }

    delete level;
  }

  s_engine.levels.clear();
  s_engine.level_remaps.clear();

  // Shutdown the sub-systems

  gui_shutdown();
  physics_world_shutdown();
  audio_device_shutdown();
  asset_manager_shutdown();
  
  renderer_shutdown();

  window_close(s_engine.window);
  event_shutdown();

  // Done! 
  return s_engine.exit_code;
}

void engine_push_level(const LevelDesc& desc) {
  FREYA_DEBUG_ASSERT(desc.load_func, "A level must have a load function");

  // Level init

  Level* level = new Level{};

  level->name   = desc.name;
  level->window = s_engine.window;

  level->load_func   = desc.load_func; 
  level->unload_func = desc.unload_func; 
  
  level->update_func = desc.update_func;
  level->gui_func    = desc.gui_func;

  // Done!
  
  s_engine.levels.push_back(level);
  s_engine.level_remaps[level->name] = (i32)(s_engine.levels.size() - 1);
}

void engine_set_current_level(const String& name) {
  // Check if the level exists in the first place 

  if(s_engine.level_remaps.find(name) == s_engine.level_remaps.end()) {
    FREYA_LOG_ERROR("Could not find level with name \'%s\'. Ignoring transition...", name.c_str());
  }
 
  // Prepare to transition the next frame
  s_engine.next_level = s_engine.level_remaps[name];
}

Level* engine_get_current_level() {
  return s_engine.levels[s_engine.current_level];
}

/// Engine functions
/// ----------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
