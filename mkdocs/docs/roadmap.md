# PhezuEngine Roadmap to 1.0 Alpha

Here is a list of planned features. The major features and their breakdowns are listed in order of priority from highest to lowest. Note that all of this is subject to change...

## Editor Application

- Backend Features
    - Mesh Editor for 2D custom polygon
    - Pixel Art Sprite Editor
    - Script/Shader file editing
    - Prefab/Scene file editing
- ImGUI based GUI application
    - Render ImGUI using engine renderer
    - Inspector Tab
    - Scene Hierarchy Tab
    - Console Tab
    - Project/Directory Tab
    - Scene View
    - Game View

## 2D Physics Engine

A custom 2D physics engine with collision detection and resolution for primitive 2D shapes and polygons.

## 2D Graphics

- Font Rendering
- Primitive Shapes Rendering

## Scripting

I am considering to remove Mono as an external dependency and implement a custom scripting language. This is to stick to the manifesto of having minimal external dependencies. Mono is a huge third party library and adds to the installation and build process. It adds a lot of unwanted files in the editor installation and the final build of the game increasing the storage footprint.

## Platform

- Android
- Linux (Maybe)
- Mac (Maybe)

## Rendering

- Vulkan (Maybe)
- DirectX (Maybe)