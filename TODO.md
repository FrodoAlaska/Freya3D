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
    - [] Entities/Scene 
        - [] Add instancing 

- [] v2026.5 
    - [] Renderer
        - [] Animations
        - [] Decals
        - [] Heightmaps
    - [] Entities/Scene 
        - [] Maybe actually add a scene system?
        - [] Go full in-depth into the scene tree system with a root entity 

## Issues To Fix 

- Transforms 
    - Maybe we need to represent transforms differently. 
        - Instead of quats on the front end, we just use simple euler angles, and then calculate quats on the backend.

- Asset file watchers
    - They are shit. Fix 'em 

- Renderer
    - We should think about the vertex situation. Should we have one unifying vertex type or multiple???

- Billboard sprites
    - The rotations of the billboard on the X-axis are flipped for some reason, and I cannot fix them
    - Mabye have a better system for animated billboards that we can use on the GPU side

## Future Plans

- Renderer 
    - [PRIORITY: HIGH] - Ambient occlusion textures

    - [PRIORITY: MEDIUM] - Global illumination
    
    - [PRIORITY: LOW] - Add cascaded shadow maps
    - [PRIORITY: LOW] - Point light shadows      

- Multi-threading
    - ???

## Projects 

- Maybe make a landmass generator and slap it onto a sphere and call it a day? 
- A walking simulator where your traversing a heightmap with snow particles falling around you and some kind of PS1-style post-process effect
