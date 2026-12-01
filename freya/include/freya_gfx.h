#pragma once

#include "freya_window.h"
#include "freya_memory.h"
#include "freya_assets.h"

#include "sokol/sokol_gfx.h"

//////////////////////////////////////////////////////////////////////////

namespace freya { // Start of freya

///---------------------------------------------------------------------------------------------------------------------
/// DEFS

/// Use OpenGL on Windows and Linux builds

#if (FREYA_PLATFORM_WINDOWS == 1 || FREYA_PLATFORM_LINUX == 1) 
  #define FREYA_GFX_GL   1

/// Use OpenGL-ES on Web builds

#elif (FREYA_PLATFORM_WEB == 1)
  #define FREYA_GFX_GLES 1

/// Invalid platform 

#else 
  #error "[FREYA-FATAL]: Unsupported graphics API detected!"
#endif

/// Only supported OpenGL version

#define FREYA_GL_MIN_VERSION 4
#define FREYA_GL_MAX_VERSION 3

/// Only supported OpenGL-ES version

#define FREYA_GLES_MIN_VERSION 3
#define FREYA_GLES_MAX_VERSION 0

/// DEFS
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Color
using Color = Vec4;
/// Color
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Color consts

/// Predefined colors for ease-of-use.

const Color COLOR_WHITE  = Color(1.0f);
const Color COLOR_BLACK  = Color(0.0f, 0.0f, 0.0f, 1.0f);
const Color COLOR_RED    = Color(1.0f, 0.0f, 0.0f, 1.0f);
const Color COLOR_GREEN  = Color(0.0f, 1.0f, 0.0f, 1.0f);
const Color COLOR_BLUE   = Color(0.0f, 0.0f, 1.0f, 1.0f);
const Color COLOR_YELLOW = Color(1.0f, 1.0f, 0.0f, 1.0f);
const Color COLOR_CYAN   = Color(0.0f, 1.0f, 1.0f, 1.0f);
const Color COLOR_PURPLE = Color(1.0f, 0.0f, 1.0f, 1.0f);

/// Color consts
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Consts

/// The number of faces a cubemap should have. 
const u32 CUBEMAP_FACES_MAX = 6;

/// Consts
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Texture
struct Texture {
  sg_image image;
  sg_sampler sampler;
  sg_view view;

  i32 id     = -1;
  IVec2 size = IVec2(-1);
};
/// Texture
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Cubemap
struct Cubemap {
  sg_image image;
  sg_sampler sampler;
  sg_view view;
  
  IVec2 face_size = IVec2(-1);
  u32 faces_count = 0;

  i32 id = -1;
};
/// Cubemap
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Mesh 
struct Mesh {
  /// The given name of the mesh
  String name = "name"; 

  /// The required buffers for rendering

  sg_buffer vertex_buffer;
  sg_buffer index_buffer;
  
  /// The number of elements to render in this mesh
  u32 elements_count = 0;

  /// The bounding box of the mesh 
  BoundingBox bounds;
};
/// Mesh 
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// MaterialDesc
struct MaterialDesc {
  String name = "default";
  
  AssetID albedo_id    = {};
  AssetID roughness_id = {};
  AssetID metallic_id  = {};
  AssetID normal_id    = {};
  AssetID emissive_id  = {};

  Vec4 color = Vec4(1.0f);

  f32 roughness = 1.0f; 
  f32 metallic  = 0.0f;
  f32 emissive  = 0.0f;

  bool shadows_enabled = true;
};
/// MaterialDesc
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Material 
struct Material {
  /// The name of the material to show for debug purposes
  String name = "default";

  /// The texture maps

  Texture albedo_map;
  Texture roughness_map; 
  Texture metallic_map; 
  Texture normal_map;
  Texture emissive_map;

  /// The misc. variables the material controls

  Vec4 color;

  f32 roughness; 
  f32 metallic; 
  f32 emissive;

  bool shadows_enabled;
};
/// Material 
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Model
struct Model {
  /// The given name of the model 
  String name;

  /// All of the raw meshes of the model.
  DynamicArray<Mesh> meshes;

  /// An array of indices that remaps the mesh 
  /// to a material in their respective arrays. 
  DynamicArray<i8> material_remaps;
  
  /// All of the materials of the model.
  DynamicArray<Material> materials;
};
/// Model
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Font
struct Font {
  /// @NOTE:
  ///
  /// The library we currently use for UI uses FreeType to load 
  /// the fonts and deal with all that logic. All it needs from us, however, 
  /// is the byte data loaded from a truetype font. And `font_data` is just that. 
  ///
  /// This is clearly not a good approach. But, in the future, we will make RmlUi 
  /// rely on _our_ font data. For now, though, this is how it works.
  ///

  String name;
  DynamicArray<u8> font_data;

  /// The internal ID that will be used to retrieve the font 
  /// in the renderer.
  ///
  /// @NOTE: This MUST NOT BE TOUCHED!!
  i32 _id = -1;
};
/// Font
///---------------------------------------------------------------------------------------------------------------------

///---------------------------------------------------------------------------------------------------------------------
/// Color functions

/// Return a new RGB `Color` from the given `hex_color`. 
///
/// @NOTE: The given hex color should be arranged as follows: `0xRRGGBBAA`.
FREYA_API Color color_hex_to_rgb(const u32 hex_color);

/// Return a new HEX value from the given `rgb` color.
///
/// @NOTE: The returned hex color will be arranged as follows: `0xRRGGBBAA`.
FREYA_API u32 color_rgb_to_hex(const Color& rgb);

/// Lerp the given `color` towards `other` by `delta`.
FREYA_API void color_lerp(Color& color, const Color& other, const f32 delta);

/// Use smoothstep to interpolate the given `color` towards `other` by `amount`.
FREYA_API void color_slerp(Color& color, const Color& other, const Color& amount);

/// Color functions
///---------------------------------------------------------------------------------------------------------------------

} // End of freya

//////////////////////////////////////////////////////////////////////////
