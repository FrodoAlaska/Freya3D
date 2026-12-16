# TODO 

## Features

- [] v2026.4 
    - [] Renderer
        - [x] Shadows 
        - [x] Post-process effects (bloom, blur, etc...)
        - [] Particles (CPU, but GPU-based is going to be better) 
        - [] IBL (Image-Based Lighting)
        - [] Frustrum culling (and maybe look into acceleration spatial structures)
    - [x] Physics 
        - [x] Replace the stupid `PhysicsBody` pointers with IDs instead 
        - [x] Add the `StaticCompoundShape` and `MutableCompoundShape` to the physics layer 
    - [] UI 
        - [] Think about how to implement a 2D UI system...
        - [] Maybe have a completely seperate renderer to handle the 2D stuff 
    - [] Entities/Level 
        - [x] Start working on a level system
        - [] Add instancing 

- [] v2026.5 
    - [] Renderer
        - [] Animations
        - [] Decals
        - [] Heightmaps

## Issues To Fix 

- Transforms 
    - Maybe we need to represent transforms differently. 
        - Instead of quats on the front end, we just use simple euler angles, and then calculate quats on the backend.

- Asset file watchers
    - They are shit. Fix 'em 

- Renderer
    - Maybe we can have different mesh types for different reasons? 
        - Like a `AnimatedMesh` for animations and `StaticMesh` for regular mesh stuff?
    - Meshes, perhaps, should have faces, and those faces should probably have the vertices and indices
        - Each face, then, can have its own material which will work great with things like trenchbroom, and what not.

- Billboard sprites
    - The rotations of the billboard on the X-axis are flipped for some reason, and I cannot fix them
    - Mabye have a better system for animated billboards that we can use on the GPU side

## Future Plans

- Renderer 
    - [PRIORITY: HIGH] - Ambient occlusion textures
    - [PRIORITY: HIGH] - Animated skyboxes

    - [PRIORITY: MEDIUM] - Global illumination
    
    - [PRIORITY: LOW] - Add cascaded shadow maps
    - [PRIORITY: LOW] - Point light shadows      

- Multi-threading
    - ???

## Projects 

- A walking simulator where your traversing a heightmap with snow particles falling around you and some kind of PS1-style post-process effect
