Seraph - ReadMe

Seraph is a 3D Game Engine, that is being developed by me, using C++, Vulkan and other online resources such as videos from TheCherno, Javidx9 and 3Blue1Brown.

Seraph currently has:
- A Memory Arena (free list allocater that manages a block of memeory stored in one large array, managed by linked lists).
- A basic 3D renderer (Takes data in form of Vertices and indexes, and uses shaders + Vulkan to simulate a 3D view onto a 2D screen. The renderer requires all data to be in triangle format. It can currently handle shaders and has basic phong lighting and stance based athmosphere.)
- Basic Mesh + object structure to store/manipulate grouped vertices and indexes more easily.

Seraph Eventually needs:
- Scripting (For when the game engine can be used to create games.)
- Entity component system (To better manage and control entity data).
- Physics (To simulate better object interactions.)
- Better/more sophisticated shading (Looks nicer).
- Scenes (management of grouped entities, and the ability to save/load scenes.)
- the ability to edit while running the engine (will greatly assist in debugging).

Currently I am:
- creating an entity based system (ECS) so i can better manage hierarchy and objects.

Renderer/Shading Sample: 
![Renderer/Shading Sample]([https://github.com/Kmedria/Seraph/blob/main/Rungholt_AsRenderedBySeraph.png "Seraph Engine rendered Rungholt"])

- The image above shows a sample of the renderer showing my rendering of Rungholt with the renderer as it currently is.

Assets presented in the image are obtained from: 
   Morgan McGuire, Computer Graphics Archive, July 2017 (https://casual-effects.com/data)
