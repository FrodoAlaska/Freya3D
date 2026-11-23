@module sk
@vs vs

// Outputs
out vec3 o_tex_coords;

// Uniforms

layout(binding = 0) uniform FrameData {
  mat4 u_view;
  mat4 u_projection;
  mat4 u_light_space;
  
  vec3 u_camera_pos;
  vec3 u_ambient_color;

  float u_gamma; 
  float u_exposure;
  float u_bloom_intensity;
};

// Consts 

const vec3 corners[8] = vec3[](
  vec3(-1.0, -1.0, -1.0), vec3(1.0, -1.0, -1.0), vec3(1.0, 1.0, -1.0), vec3(-1.0, 1.0, -1.0),
  vec3(-1.0, -1.0,  1.0), vec3(1.0, -1.0,  1.0), vec3(1.0, 1.0,  1.0), vec3(-1.0, 1.0,  1.0)
);

const int indices[36] = int[](
  0, 2, 1,  0, 3, 2, // -Z face
  4, 5, 6,  4, 6, 7, // +Z face
  0, 4, 7,  0, 7, 3, // -X face
  1, 2, 6,  1, 6, 5, // +X face
  0, 1, 5,  0, 5, 4, // -Y face
  3, 7, 6,  3, 6, 2  // +Y face
);

void main() {
  o_tex_coords = corners[indices[gl_VertexIndex]];

  mat4 model  = u_projection * mat4(mat3(u_view));
  gl_Position = vec4(model * vec4(o_tex_coords, 1.0)).xyww;
}
@end

@fs fs

// Inputs
in vec3 o_tex_coords;

// Uniforms 

layout(binding = 0) uniform textureCube u_texture; 
layout(binding = 0) uniform sampler u_sampler; 

// Outputs 

out vec4 frag_color;

void main() {
  frag_color = texture(samplerCube(u_texture, u_sampler), normalize(o_tex_coords));
}
@end

@program skybox vs fs
