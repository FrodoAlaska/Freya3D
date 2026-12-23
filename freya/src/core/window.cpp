#include "freya_window.h"
#include "freya_event.h"
#include "freya_input.h"
#include "freya_logger.h"
#include "freya_memory.h"

#include <GLFW/glfw3.h>

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

///---------------------------------------------------------------------------------------------------------------------
/// Window
struct Window {
  String title;

  GLFWwindow* handle  = nullptr;
  GLFWcursor* cursor  = nullptr;

  IVec2 size, frame_size, old_size; 
  WindowFlags flags;
  i32 samples;

  f32 refresh_rate = 0.0f;

  bool is_fullscreen   = false;
  bool is_focused      = false;
  bool is_cursor_shown = true;

  IVec2 position, old_position; 

  Vec2 mouse_position      = Vec2(0.0f); 
  Vec2 last_mouse_position = Vec2(0.0f); 
};

static Window s_window;
/// Window
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Callbacks

static void error_callback(int err_code, const char* desc) {
  FREYA_LOG_FATAL("%s", desc);
}

static void window_pos_callback(GLFWwindow* handle, int xpos, int ypos) {
  s_window.position.x = xpos;
  s_window.position.y = ypos;
  
  event_dispatch(Event {
    .type            = EVENT_WINDOW_MOVED, 
    .window_position = s_window.position,
  });
}

static void window_maxmize_callback(GLFWwindow* handle, int maximized) {
  // Dispatch an event

  event_dispatch(Event {
    .type = maximized ? EVENT_WINDOW_MAXIMIZED : EVENT_WINDOW_MINIMIZED,
  });
}

static void window_focus_callback(GLFWwindow* handle, int focused) {
  s_window.is_focused = focused;

  event_dispatch(Event {
    .type             = EVENT_WINDOW_FOCUSED, 
    .window_has_focus = s_window.is_focused,
  });
}

static void window_framebuffer_resize_callback(GLFWwindow* handle, int width, int height) {
  s_window.frame_size.x = width;
  s_window.frame_size.y = height;
  
  event_dispatch(Event {
    .type                    = EVENT_WINDOW_FRAMEBUFFER_RESIZED, 
    .window_framebuffer_size = s_window.frame_size,
  });
}

static void window_resize_callback(GLFWwindow* handle, int width, int height) {
  // Set the client size

  s_window.size.x = width;
  s_window.size.y = height;

  // Set the frame size
  glfwGetFramebufferSize(s_window.handle, &s_window.frame_size.x, &s_window.frame_size.y);

  // Fire the event

  event_dispatch(Event {
    .type        = EVENT_WINDOW_RESIZED, 
    .window_size = s_window.size,
  });
}

static void window_close_callback(GLFWwindow* window) {
  event_dispatch(Event{.type = EVENT_WINDOW_CLOSED});
}

static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
  if(action == GLFW_PRESS) {
    event_dispatch(Event {
      .type = EVENT_KEY_PRESSED, 

      .key_pressed  = key,
      .key_modifier = mods,
    });
  }
  else if(action == GLFW_RELEASE) {
    event_dispatch(Event {
      .type = EVENT_KEY_RELEASED, 
      
      .key_released = key,
      .key_modifier = mods,
    });
  }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
  if(action == GLFW_PRESS) {
    event_dispatch(Event {
      .type = EVENT_MOUSE_BUTTON_PRESSED, 

      .key_modifier         = mods,
      .mouse_button_pressed = button,
    });
  }
  else if(action == GLFW_RELEASE) {
    event_dispatch(Event {
      .type = EVENT_MOUSE_BUTTON_RELEASED, 

      .key_modifier          = mods,
      .mouse_button_released = button,
    });
  }
}

void cursor_pos_callback(GLFWwindow* handle, double xpos, double ypos) {
  // Update the current mouse position
  s_window.mouse_position = Vec2(xpos, ypos);

  // Send an event

  event_dispatch(Event {
    .type = EVENT_MOUSE_MOVED, 

    .mouse_position      = s_window.mouse_position, 
    .last_mouse_position = s_window.last_mouse_position,
  });
  
  // Update the last mouse position
  s_window.last_mouse_position = s_window.mouse_position; 
}

void cursor_enter_callback(GLFWwindow* window, int entered) {
  event_dispatch(Event {
    .type = entered == GLFW_TRUE ? EVENT_MOUSE_ENTER : EVENT_MOUSE_LEAVE,
  });
}

void scroll_wheel_callback(GLFWwindow* window, double xoffset, double yoffset) {
  event_dispatch(Event {
    .type               = EVENT_MOUSE_SCROLL_WHEEL, 
    .mouse_scroll_value = Vec2((f32)xoffset, (f32)yoffset),
  });
}

void joystick_callback(int jid, int event) {
  EventType type = (event == GLFW_CONNECTED ? EVENT_JOYSTICK_CONNECTED : EVENT_JOYSTICK_DISCONNECTED); 

  event_dispatch(Event {
    .type        = type, 
    .joystick_id = jid,
  });
}

static bool freya_cursor_show_callback(const Event& event, const void* dispatcher, const void* listener) {
  i32 cursor_mode = event.cursor_shown ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED;
  glfwSetInputMode(s_window.handle, GLFW_CURSOR, cursor_mode);

  return true;
}

/// Callbacks
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Private functions

static void set_window_hints() {
  // Setting the this for the MSAA down the line
  glfwWindowHint(GLFW_SAMPLES, s_window.samples); 
 
  // Setting the graphics context configurations based on the currently used API
  
#if (FREYA_PLATFORM_WINDOWS == 1 || FREYA_PLATFORM_LINUX == 1) // OpenGL
  glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
#elif (FREYA_PLATFORM_WEB == 1)                               // OpenGl-ES
  glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
  glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);
  
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif

  // Error callback
  glfwSetErrorCallback(error_callback); 

  // Setting some defaults
  
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
  s_window.is_cursor_shown = true;

  // Setting the flags...

  if(IS_BIT_SET(s_window.flags, WINDOW_FLAGS_RESIZABLE)) {
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
  }
  
  if(IS_BIT_SET(s_window.flags, WINDOW_FLAGS_FOCUS_ON_CREATE)) {
    glfwWindowHint(GLFW_FOCUSED, GLFW_TRUE);
    s_window.is_focused = true;
  }
  
  if(IS_BIT_SET(s_window.flags, WINDOW_FLAGS_FOCUS_ON_SHOW)) {
    glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_TRUE);
    s_window.is_focused = true;
  }
  
  if(IS_BIT_SET(s_window.flags, WINDOW_FLAGS_MINIMIZE)) {
    glfwWindowHint(GLFW_MAXIMIZED, GLFW_FALSE);
  }
  
  if(IS_BIT_SET(s_window.flags, WINDOW_FLAGS_MAXIMIZE)) {
    glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);
  }
  
  if(IS_BIT_SET(s_window.flags, WINDOW_FLAGS_DISABLE_DECORATIONS)) {
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
  }
 
#if FREYA_PLATFORM_WEB != 1
  if(IS_BIT_SET(s_window.flags, WINDOW_FLAGS_CENTER_MOUSE)) {
    glfwWindowHint(GLFW_CENTER_CURSOR, GLFW_TRUE);
  }
#endif
  
  if(IS_BIT_SET(s_window.flags, WINDOW_FLAGS_HIDE_CURSOR)) {
    s_window.is_cursor_shown = false;
  }
  
  if(IS_BIT_SET(s_window.flags, WINDOW_FLAGS_FULLSCREEN)) {
    s_window.is_fullscreen = true; 
  }
}

static void set_window_callbacks() {
  // Window callbacks
  
  glfwSetWindowPosCallback(s_window.handle, window_pos_callback);
  glfwSetWindowFocusCallback(s_window.handle, window_focus_callback);
  glfwSetFramebufferSizeCallback(s_window.handle, window_framebuffer_resize_callback);
  glfwSetWindowSizeCallback(s_window.handle, window_resize_callback);
  
#if FREYA_PLATFORM_WEB != 1
  glfwSetWindowMaximizeCallback(s_window.handle, window_maxmize_callback);
  glfwSetWindowCloseCallback(s_window.handle, window_close_callback);
#endif

  // Key callbacks 
  glfwSetKeyCallback(s_window.handle, key_callback);
  
  // Mouse callbacks 
  
  glfwSetMouseButtonCallback(s_window.handle, mouse_button_callback);
  glfwSetCursorPosCallback(s_window.handle, cursor_pos_callback);
  glfwSetCursorEnterCallback(s_window.handle, cursor_enter_callback);
  glfwSetScrollCallback(s_window.handle, scroll_wheel_callback);

  // Joystick callbacks 
  glfwSetJoystickCallback(joystick_callback); 

  // Listen to events
  event_register(EVENT_MOUSE_CURSOR_SHOWN, freya_cursor_show_callback);
}
/// Private functions
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Window functions

bool window_open(const WindowDesc& desc) {
  s_window.title    = desc.title;
  s_window.size     = desc.size;
  s_window.old_size = s_window.size;
  s_window.samples  = desc.samples_count;
  s_window.flags    = (WindowFlags)desc.flags;

  // GLFW init and setup 
 
  glfwInit();
  set_window_hints();

  // This will make it easier to make the window fullscreen initially
  
  GLFWmonitor* monitor = nullptr;
  if(s_window.is_fullscreen) {
    monitor                = glfwGetPrimaryMonitor();
    const GLFWvidmode* vid = glfwGetVideoMode(monitor);

    // Reset the size of the window to the monitor's size
    s_window.size = IVec2(vid->width, vid->height);

    // Just in case the user decides to go back to 
    // non-fullscreen mode.
    s_window.old_position = IVec2(100);
  }

  // Creating the window
  s_window.handle = glfwCreateWindow(s_window.size.x, s_window.size.y, s_window.title.c_str(), monitor, nullptr);

  // Setting the new refresh rate
  s_window.refresh_rate = glfwGetVideoMode(glfwGetPrimaryMonitor())->refreshRate;
  
  // Set some useful callbacks for later
  set_window_callbacks();
  
  // Something wrong...
  
  if(!s_window.handle) {
    return false;
  }
  
  // Querying data from the GLFW window
  
  glfwGetWindowPos(s_window.handle, &s_window.position.x, &s_window.position.y); 
  glfwGetFramebufferSize(s_window.handle, &s_window.frame_size.x, &s_window.frame_size.y); 

  f64 mouse_pos_x, mouse_pos_y;
  glfwGetCursorPos(s_window.handle, &mouse_pos_x, &mouse_pos_y);

  s_window.mouse_position      = Vec2(mouse_pos_x, mouse_pos_y);
  s_window.last_mouse_position = s_window.mouse_position;

  // Set the current context 
  glfwMakeContextCurrent(s_window.handle);

  // Set input mode
  
  i32 mode = (s_window.is_cursor_shown ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
  glfwSetInputMode(s_window.handle, GLFW_CURSOR, mode);
 
  // Done!
  
  FREYA_LOG_INFO("Window: {title = \"%s\", width = %i, height = %i} was successfully opened", 
                  s_window.title.c_str(), 
                  s_window.size.x, 
                  s_window.size.y);
  return true;
}

void window_close() {
  if(s_window.cursor) {
    glfwDestroyCursor(s_window.cursor);
  }

  glfwDestroyWindow(s_window.handle);
  glfwTerminate();
 
  FREYA_LOG_INFO("Window was successfully closed");
}

void window_poll_events() {
  glfwPollEvents();
}

void window_swap_buffers(i32 interval) {
#if FREYA_PLATFORM_WEB != 1
  glfwSwapInterval(interval);
  glfwSwapBuffers(s_window.handle);
#endif
}

bool window_is_open() {
  return !glfwWindowShouldClose(s_window.handle);
}

bool window_is_fullscreen() {
  return s_window.is_fullscreen;
}

bool window_is_focused() {
  return s_window.is_focused;
}

bool window_is_shown() {
  return glfwGetWindowAttrib(s_window.handle, GLFW_VISIBLE);
}

IVec2 window_get_size() {
  return s_window.size;
}

IVec2 window_get_framebuffer_size() {
  return s_window.frame_size;
}

void* window_get_handle() {
  return s_window.handle;
}

const String& window_get_title() {
  return s_window.title;
}

i32 window_get_samples_count() {
  return s_window.samples;
}

IVec2 window_get_monitor_size() {
  const GLFWvidmode* video_mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
  return IVec2(video_mode->width, video_mode->height);
}

f32 window_get_aspect_ratio() {
  return ((f32)s_window.size.x / (f32)s_window.size.y);
}

f32 window_get_refresh_rate() {
  return s_window.refresh_rate;
}

const WindowFlags& window_get_flags() {
  return s_window.flags;
}

IVec2 window_get_position() {
  return s_window.position;
}

void window_set_current_context() {
  glfwMakeContextCurrent(s_window.handle);
}

void window_set_fullscreen(bool fullscreen) {
  s_window.is_fullscreen         = fullscreen; 
  const GLFWvidmode* video_mode = glfwGetVideoMode(glfwGetPrimaryMonitor());

  // Enabling or disabling fullscreen

  if(fullscreen) {
    s_window.old_size     = s_window.size;
    s_window.old_position = s_window.position;

    glfwSetWindowMonitor(s_window.handle, 
                         glfwGetPrimaryMonitor(), 
                         0, 0, 
                         video_mode->width, video_mode->height, 
                         s_window.refresh_rate);
  }
  else {
    glfwSetWindowMonitor(s_window.handle, 
                         nullptr, 
                         s_window.old_position.x, s_window.old_position.y, 
                         s_window.old_size.x, s_window.old_size.y, 
                         s_window.refresh_rate);
  }
  
  // Firing an event for the internal systems
 
  glfwGetFramebufferSize(s_window.handle, &s_window.frame_size.x, &s_window.frame_size.y);

  Event event = {
    .type = EVENT_WINDOW_FULLSCREEN, 
    
    .window_size             = Vec2(video_mode->width, video_mode->height), 
    .window_framebuffer_size = s_window.frame_size,

    .window_is_fullscreen = fullscreen,
  };
  event_dispatch(event);
}

void window_set_show(bool show) {
  if(show) {
    glfwShowWindow(s_window.handle);
  }
  else {
    glfwHideWindow(s_window.handle);
  }
}

void window_set_size(const IVec2& size) {
  s_window.size = size; 
  glfwSetWindowSize(s_window.handle, size.x, size.y);
}

void window_set_title(const String& title) {
  s_window.title = title;
  glfwSetWindowTitle(s_window.handle, s_window.title.c_str());
}

void window_set_position(const IVec2& position) {
  s_window.position = position; 
  glfwSetWindowPos(s_window.handle, position.x, position.y);
}

void window_set_should_close(bool close) {
  glfwSetWindowShouldClose(s_window.handle, close);
}

/// Window functions
///---------------------------------------------------------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
