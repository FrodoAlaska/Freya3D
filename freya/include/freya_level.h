#pragma once

#include "freya_entity.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

/// ----------------------------------------------------------------------
/// Forward declarations

struct Level;

/// Forward declarations
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// Callbacks

/// A callback that is initiated when a level is loaded, returning back whether the 
/// loading process was sucessful or not, and writing the results to `out_level`.
using OnLevelLoadFn   = std::function<bool(Level* out_level)>;

/// A callback that is initiated when the given `level` is unloaded from memory
using OnLevelUnloadFn = std::function<void(Level* level)>;

/// A callback that is initiated every frame using the given `level` and `dt`
using OnLevelUpdateFn = std::function<void(Level* level, f32 dt)>;

/// A callback that is initiated every GUI frame using the given `level`
using OnGUIFn         = std::function<void(Level* level)>;

/// Callbacks
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// LevelDesc 
struct LevelDesc {
  /// The name given to the level
  String name;

  /// The load function that will be used on loading the level
  OnLevelLoadFn load_func     = nullptr; 

  /// The unload function that will be used upon unloading a level
  OnLevelUnloadFn unload_func = nullptr; 

  /// The update function that will be called every frame
  OnLevelUpdateFn update_func = nullptr;

  /// The GUI function that will be called every GUI frame 
  OnGUIFn gui_func            = nullptr;
};
/// LevelDesc 
/// ----------------------------------------------------------------------

/// ----------------------------------------------------------------------
/// Level
struct Level {
  /// Main variables

  Window* window;
  String name = "invalid_level";
  
  AssetGroupID group_id;
  HashMap<String, AssetID> assets;

  /// World state
 
  DynamicArray<EntityID> free_queue;
  HashMap<String, EntityID> entities;

  EntityWorld world;

  /// Extra state

  f32 speed = 1.0f;

  bool is_paused  = false;
  bool has_loaded = false;

  /// Callbacks
 
  OnLevelLoadFn load_func     = nullptr; 
  OnLevelUnloadFn unload_func = nullptr; 

  OnLevelUpdateFn update_func = nullptr;
  OnGUIFn gui_func            = nullptr;
};
/// Level
/// ----------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
