#include "render_passes.h"
#include "../shaders/screen_space_shader.h"

#include "freya_timer.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

///---------------------------------------------------------------------------------------------------------------------
/// Default pass functions

void default_pass_commit(RenderPass& pass, RenderQueue& queue, Window* window, const FrameData_t& data) {
  FREYA_PROFILE_FUNCTION();
  
  // Set up the swapchain 

  pass.pass.action.colors[0].load_action = SG_LOADACTION_CLEAR;
  pass.pass.action.colors[0].clear_value = { 1.0f, 1.0f, 1.0f, 1.0f };

  pass.pass.swapchain = renderer_get_default_swapchain();

  // Begin the pass 

  pass.frame_size = window_get_size(window);

  sg_begin_pass(&pass.pass);
  sg_apply_viewport(0, 0, pass.frame_size.x, pass.frame_size.y, true);
  
  //
  // Draw the final image
  //

  // Flush the default queue  
  sg_apply_pipeline(queue.pipeline); 

  // Apply the global uniforms 
  sg_apply_uniforms(SHADER_BINDING_FRAME_DATA, SG_RANGE(data));

  // Render the first entry (most likely the final default texture)

  RenderQueueEntry& entry = queue.entries[0];
  
  sg_apply_bindings(entry.bindings);
  sg_draw(0, 3, 1);

  // Done!
  sg_end_pass();  
}

/// Default pass functions
///---------------------------------------------------------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
