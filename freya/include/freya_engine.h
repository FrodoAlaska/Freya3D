#pragma once

#include "freya_level.h"

#if FREYA_PLATFORM_WINDOWS == 1 
  ///
  /// @NOTE: 
  /// Since Windows likes to bloat the application 
  /// with unnecessary crap, this define should disable 
  /// that completely.
  ///

  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
#endif

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

///---------------------------------------------------------------------------------------------------------------------
/// Macros 

#if FREYA_PLATFORM_WINDOWS == 1
 
  #define FREYA_MAIN(engine_main)                                                         \
  int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev_inst, LPSTR cmd_line, int cmd_show) { \
    return engine_main(0, &cmd_line);                                                     \
  }                                                                                       \

#elif FREYA_PLATFORM_WEB == 1

  #define FREYA_MAIN(engine_main) \
  int main() {                    \
    engine_main(0, nullptr);      \
    return 0;                     \
  }                               \

#elif FREYA_PLATFORM_LINUX == 1

  #define FREYA_MAIN(engine_main)   \
  int main(int argc, char** argv) { \
    return engine_main(argc, argv); \
  }                                 \

#endif

/// Macros 
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// EngineDesc
struct EngineDesc {
  /// The main window's title
  String window_title;

  /// The main window's size
  IVec2 window_size;

  /// The window flags that can be combined from `WindowFlags`
  ///
  /// @NOTE: By default, this is `0`.
  i32 window_flags  = 0;

  /// The number of samples in the window
  ///
  /// @NOTE: By default, this is `1`.
  i32 samples_count = 1;

  /// Whether to enable or disable VSYNC (vertical synchronization)
  ///
  /// @NOTE: By default, this is `false`.
  bool has_vsync = false;
};
/// EngineDesc 
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Engine functions

/// Initialize the main engine and its sub-systems using the information given in `desc`.
FREYA_API void engine_init(const EngineDesc& desc);

/// Initiate the main run loop of the engine.
///
/// @NOTE: This function will also run an infinite loop until the user requests to exit. 
/// The value returned from the function will determine the application's success or failure at running.
FREYA_API i32 engine_run();

/// Push a new level with the information given in `desc`.
FREYA_API void engine_push_level(const LevelDesc& desc);

/// Set the current level to the level with the given `name`.
FREYA_API void engine_set_current_level(const String& name);

/// Retrieve the currently active level.
FREYA_API Level* engine_get_current_level();

/// Engine functions
///---------------------------------------------------------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
