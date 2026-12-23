#pragma once

#include "freya_math.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

///---------------------------------------------------------------------------------------------------------------------
/// Window
struct Window;
/// Window
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// WindowFlags
enum WindowFlags {
  /// No flags will be set when the window gets created
  WINDOW_FLAGS_NONE                = 1 << 0,

  /// Set the window to be resizable.
  WINDOW_FLAGS_RESIZABLE           = 1 << 1,

  /// The window will gain focus on creation.
  WINDOW_FLAGS_FOCUS_ON_CREATE     = 1 << 2, 

  /// The window will always gain focus when shown.
  WINDOW_FLAGS_FOCUS_ON_SHOW       = 1 << 3, 

  /// Minimize the window on creation.
  WINDOW_FLAGS_MINIMIZE            = 1 << 4, 
  
  /// Maximize the window on creation.
  WINDOW_FLAGS_MAXIMIZE             = 1 << 5, 
  
  /// Disable window decoration such as borders, widgets, etc. 
  /// Decorations will be enabled by default.
  WINDOW_FLAGS_DISABLE_DECORATIONS = 1 << 6,
  
  /// Center the mouse position relative to the screen on startup. 
  WINDOW_FLAGS_CENTER_MOUSE        = 1 << 7,
  
  /// Hide the cursor at creation. 
  /// The cursos will be shown by default.
  WINDOW_FLAGS_HIDE_CURSOR         = 1 << 8,

  /// Set the window to be fullscreen on creation. 
  WINDOW_FLAGS_FULLSCREEN          = 1 << 9,
};
/// WindowFlags
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// WindowDesc
struct WindowDesc {
  /// The title of the window.
  String title;

  /// The complete size of the window.
  IVec2 size;

  /// The flags for window configuration that can be OR'd together.
  ///
  /// @NOTE: Consult the `WindowFlags` enum for more information about 
  /// individual flags.
  i32 flags         = WINDOW_FLAGS_NONE;

  /// The amount of samples the window will have.
  ///
  /// @NOTE: By default, this is set to `4`.
  i32 samples_count = 4;
};
/// WindowDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Window functions

/// Creates a new window context and return the result using the information given in `desc`. 
/// Returns `false` if the window was failed to be opened, and `true` otherwise. 
FREYA_API bool window_open(const WindowDesc& desc);

/// Closes the `window` context and clears up any memory.
FREYA_API void window_close();

/// Poll events from the `window` context.
FREYA_API void window_poll_events();

/// Swap the internal buffer of the window context every `interval` count. 
/// 
/// @NOTE: The `interval` parametar can be set as `0` if VSYNC is not needed.
/// Otherwise, `interval` can be set as `1` (which waits exactly `1` screen update) 
/// to disable VSYNC.
///
/// @NOTE: This might have no effect on some platforms.
FREYA_API void window_swap_buffers(i32 interval);

/// Returns `true` if the `window` context is still actively open. 
FREYA_API bool window_is_open();

/// Returns `true` if the window context is currently in fullscreen mode.
FREYA_API bool window_is_fullscreen();

/// Returns `true` if the window context is currently focused.
FREYA_API bool window_is_focused();

/// Returns `true` if the window context is currently shown.
FREYA_API bool window_is_shown();

/// Retrieve the current size of the window context.
FREYA_API IVec2 window_get_size();

/// Retrieve the current framebuffer size of the window context.
FREYA_API IVec2 window_get_framebuffer_size();

/// Retrieve the internal native handle of window.
FREYA_API void* window_get_handle();

/// Retrieve the current title of the window context.
FREYA_API const String& window_get_title();

/// Retrieve the number of samples count of the given window.
FREYA_API i32 window_get_samples_count();

/// Retrieve the current size of the monitor.
FREYA_API IVec2 window_get_monitor_size();

/// Retrieve the aspect ratio of the window context.
FREYA_API f32 window_get_aspect_ratio();

/// Retrieve the refresh rate of the monitor.
FREYA_API f32 window_get_refresh_rate();

/// Retrieve the set window flags of window.
FREYA_API const WindowFlags& window_get_flags();

/// Retrieve the current position of the window context relative to the monitor.
FREYA_API IVec2 window_get_position();

/// Set the given `window` as the current active context.
FREYA_API void window_set_current_context();

/// Either disable or enable fullscreen mode on the window context.
FREYA_API void window_set_fullscreen(bool fullscreen);

/// Either show or hide the window context.
FREYA_API void window_set_show(bool show);

/// Set the size of the window to `size`.
FREYA_API void window_set_size(const IVec2& size);

/// Set the title of the window to `title`.
FREYA_API void window_set_title(const String& title);

/// Set the position of the window to `position`.
FREYA_API void window_set_position(const IVec2& position);

/// Inform the window that it might or might not need to be closed, 
/// depending on the given `close` flag.
FREYA_API void window_set_should_close(bool close);

/// Window functions
///---------------------------------------------------------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
