# Documentation for Learners

This section explains the codebase and architectural decisions made in the project. It is aimed at beginners who want to understand how game engines work.

## High Level Project Structure

The project is divided into 4 sub projects.

### Phezu

This is the core of the engine containing the platform layer, graphics api layer, asset management and scene management. This sub project outputs a static library because the editor side of this project will end up reusing most of this functionality.

### Runtime

This is the runtime executable which links to the Phezu static library. It is a thin layer around it and is only responsible for launching it. This will be shipped to the end user consuming the game.

### ScriptCore (Deprecated)

This contains the engine C# code which bridges the gap between the engine and user scripts in C#. Mono scripting is no longer being maintained and will be removed when I add my own scripting language. This is because mono is an extremely complex and bloated piece of software that goes against the manifesto of this project.

### Editor

This is the editor application that creates and edits project files. There will be a CLI and a GUI app. This part of the project is currently being worked on and is subject to change so the learner docs will focus on the rest of the sub projects for now.

## Engine Architecture

### Engine

The `Engine` class is composed of five main subsystems, initialized in this order:

1. `AssetManager`
2. `ResourceManager`
3. `Renderer`
4. `ScriptEngine`
5. `SceneManager`

#### Update loop

Before the loop starts, the engine instantiates the **master scene** through the
`SceneManager`. It then performs these steps every frame:

| Step | Call | What it does |
| :--: | ---- | ------------ |
| 1 | `ScriptEngine.OnUpdate(dt)` | Calls the update methods on user scripts |
| 2 | `SceneManager.Update(dt)` | Updates the scene hierarchy |
| 3 | `Renderer.DrawScene(entities, camera)` | Draws the renderable entities, which the engine queries from the `SceneManager` |
| 4 | `Platform.Update()` | Presents the rendered output to the window |
| 5 | `SceneManager.OnEndOfFrame()` | Loads or unloads any pending scenes |

### Assets and Resources

An **asset** is read-only source data, such as a prefab, a texture or a material. A
**resource** is an instance created from an asset that is used for rendering. There are four
kinds of resources: materials, meshes, textures and shaders.

The engine refers to both of them through handles.

#### AssetHandle

An `AssetHandle` uniquely identifies an asset, which is either a file in the project or one
of the assets built into the engine. Only one copy of each asset is ever kept in RAM, so the
same handle identifies both the file and its loaded copy in RAM.

#### ResourceHandle

A `ResourceHandle` uniquely identifies one **instance** of a resource at runtime. Resource
handles are globally unique, so a material and a mesh will never share the same handle.

#### Resolving a reference

Assets refer to each other by `AssetHandle`. For example, a material file references other texture
and shader files. At runtime, when those assets are instantiated they will have to refer to each
other via their instance identifiers instead of their asset identifiers. This is why each instance of
an asset must have its own unique identifier at runtime.

**Resolving** a reference means mapping the asset identifier to the runtime instance identifier.

### Asset Manager

The `AssetManager` loads asset files from disk into RAM.

```mermaid
graph TD
  File["<b>Asset file</b><br/>on disk<br/><br/>Read-only<br/>Identified by an AssetHandle"]
  Asset["<b>Asset</b><br/>in RAM<br/><br/>Read-only<br/>Identified by the same AssetHandle"]
  File -->|"load (one to one mapping)"| Asset

  FileNote[" "]:::note
  AssetNote["This is not an instance of the asset. It is the asset itself, in RAM."]:::note
  FileNote ~~~|" "| AssetNote
  classDef note fill:none,stroke:none,text-align:left
```

Each file maps to exactly one asset in RAM, and the `AssetManager` is responsible for making
sure this mapping never breaks. A file is only loaded the first time its asset is requested.
Every request after that returns the copy already in RAM.

Built-in assets have no file. The `AssetManager` creates them in RAM when the engine starts.

### Resource Manager

The `ResourceManager` does something similar, one step later. It takes the read-only asset in
RAM and instantiates a resource from it. For example, this is how a mesh asset containing only a
positions buffer becomes a mesh resource:

```mermaid
graph TD
  Asset["<b>Mesh asset</b><br/>in RAM, read-only<br/><br/>Positions buffer<br/>(-0.5, -0.5)<br/>(0.0, 0.5)<br/>(0.5, -0.5)"]
  Prepared["<b>Prepared data</b><br/>in RAM, temporary<br/><br/>Vertices packed into<br/>raw bytes, ready for the<br/>backend (e.g. OpenGL)"]
  VRAM["<b>Vertex buffer</b><br/>in VRAM<br/><br/>Owned by the mesh resource"]
  Asset -->|"prepare"| Prepared
  Prepared -->|"upload"| VRAM

  AssetNote["The ResourceManager requests this data from the AssetManager."]:::note
  PreparedNote["The ResourceManager prepares it for upload."]:::note
  VRAMNote["VRAM is where a resource's data primarily lives. A part of it also lives in RAM, such as the references to VRAM memory, and the properties in the case of materials."]:::note
  AssetNote ~~~|" "| PreparedNote
  PreparedNote ~~~|" "| VRAMNote
  classDef note fill:none,stroke:none,text-align:left
```

#### Resources created from assets

Each resource asset is mapped **one to one** with its resource instance. The resource is created
the first time it is requested, and every request after that returns the same instance.

This mapping is what makes references resolvable. Assets like materials reference other assets like
textures and shaders by `AssetHandle`. When a material is instantiated, each of those asset handles
must lead to exactly one resource. If a texture asset had several instances, there would be no way
to tell which one the material is referring to.

This is different from prefabs, where one asset can create many entity instances.

#### Resources created by scripts

Users can also create their own resources through scripting. This is useful when two objects start
from the same material but one of them needs a different color, for example. Changing the material
that came from the asset would affect every object using it, so a script can create a copy and change
that instead.

The `ResourceManager` keeps track of these resources separately. They have a `ResourceHandle` like
any other resource, but no association with an `AssetHandle`, even if they were copied from a resource
that has one.

```mermaid
graph LR
  subgraph FromAssets["Created from assets (one to one)"]
    direction LR
    A1["Shader asset<br/><b>AssetHandle A</b>"] --> R1["Shader<br/><b>ResourceHandle 1</b>"]
    A2["Texture asset<br/><b>AssetHandle B</b>"] --> R2["Texture<br/><b>ResourceHandle 2</b>"]
    A3["Material asset<br/><b>AssetHandle C</b>"] --> R3["Material<br/><b>ResourceHandle 3</b>"]
  end
  subgraph FromScripts["Created by scripts (no AssetHandle)"]
    direction LR
    R4["Material<br/><b>ResourceHandle 4</b>"]
    R5["Material<br/><b>ResourceHandle 5</b>"]
  end
  FromAssets ~~~ FromScripts
```

Resource handles are unique across both groups. This means the rest of the engine can use any
resource through its `ResourceHandle` without knowing where it came from.

!!! note "Work in progress"
    Scripts can only create materials right now, by copying an existing one.

### Platform

The platform layer provides the basic functionality you expect from an operating system, such as
windowing, input, logging and time. It consists of an abstract layer that the rest of the engine
uses, and a platform specific implementation for each supported platform.

This layer has no dependency on engine or game related concepts.

### Rendering and Graphics

Rendering is split into two layers:

- The **graphics layer** is an abstract, backend agnostic layer that provides the primitive
  functionality used by the renderer. OpenGL is one implementation of it. Like the platform layer,
  it has no dependency on engine or game related concepts.
- The **renderer** is engine specific. It uses the primitive functionality of the graphics layer to
  render game scenes.

#### Graphics primitives

The primitive functionality is divided into two parts: global functions and resource objects.

!!! note
    This page does not explain the concepts behind low level rendering and its primitives.

**Global functions** interact with the graphics driver without the context of an object or a
resource in GPU memory. Most of them set global configuration, while `ClearFrame` and
`RenderTriangles` are rendering commands.

- `SetPipelineState`
- `SetViewport`
- `ClearFrame`
- `SetRenderTarget`
- `RenderTriangles`

**Resource objects** represent resources in GPU memory, which the engine creates and then uses.

- `VertexBuffer`
- `IndexBuffer`
- `VertexArray`
- `Shader`
- `Texture`
- `FrameBuffer`

#### Renderer

Every frame, the `Renderer` receives a list of all the entities to render and the camera component.

!!! note "Work in progress"
    There is no object layering or batching for now. Everything is rendered immediately instead of being queued
    for later.

##### Scaling the output

The entire output of the renderer can be scaled, which makes it possible to see individual pixels
clearly when debugging. To do this, the renderer first draws the scene to an intermediate texture
whose size in pixels is scaled. That texture is then projected to the screen.

##### Drawing an entity

Rendering an entity is simple at this level of abstraction. The renderer gets the entity's mesh and
material and binds them. It then gathers three matrices:

| Matrix | What it does |
| ------ | ------------ |
| Object to world | Places the object in the world. It comes directly from the entity's transform |
| View | Shows the world from the perspective of the camera. For a 2D top down camera, this only means translating by its position |
| Screen | Projects a box centered around the camera to the screen. The box has a height of `2 * cameraSize` and a width of `height * aspectRatio` |

## Serialization

This section describes how the engine expects assets to be written on disk. Scene and prefab assets
are not covered yet.

All project assets live in the `Assets` folder, in any folder structure you like. Most of them are
JSON files. The exceptions are images, which are regular image files, and shaders, which have their
own text format.

| Asset | Format | References |
| ----- | ------ | ---------- |
| Image | PNG or JPEG | None |
| Texture | JSON | One image |
| Shader | Custom text format | None |
| Material | JSON | One shader and any number of textures |
| Mesh | JSON | None |

Every key shown in the examples below is required unless stated otherwise. Keys and values are case
sensitive.

### Meta files

Every asset file needs a **meta file** next to it, which gives the asset its identity. It has the full
name of the asset file followed by `.meta`, so `player.png` needs a `player.png.meta`. An asset
without a meta file is invisible to the engine.

```json
{
  "Guid": 1001,
  "Type": "Image"
}
```

| Key | Value |
| --- | ----- |
| `Guid` | An unsigned 64 bit integer. It must be unique across the project and cannot be 0 |
| `Type` | `Image`, `Texture`, `Shader`, `Material`, `Mesh`, `Scene` or `Prefab` |

The engine identifies the type of an asset by its meta file and not by its file extension, so you are
free to choose the extensions of your asset files.

### Asset references

When an asset refers to another asset, it stores its `AssetHandle` as an object:

```json
{ "Source": "Project", "Guid": 1001 }
```

`Source` is `Project` for assets in the `Assets` folder, where `Guid` is the one in the meta file. It is
`Engine` for the assets built into the engine, which have the following guids:

| Guid | Built-in asset | Type |
| :--: | -------------- | ---- |
| 0 | `QuadMesh` | Mesh |
| 1 | `WhiteImage` | Image |
| 2 | `DefaultTexture` | Texture |
| 3 | `SpriteShader` | Shader |
| 4 | `BlitShader` | Shader |
| 5 | `SolidShader` | Shader |
| 6 | `SpriteMaterial` | Material |

### Image

An image is a regular PNG or JPEG file. Use PNG if the image needs transparency, since JPEG does not
support it.

An image only contains pixels. To use it for rendering, you need a texture that references it.

### Texture

A texture describes how an image is sampled.

```json
{
  "Image": { "Source": "Project", "Guid": 1001 },
  "FilteringMode": "Point",
  "WrapMode": "Repeat"
}
```

| Key | Value |
| --- | ----- |
| `Image` | A reference to an image asset |
| `FilteringMode` | `Point` or `Bilinear` |
| `WrapMode` | `Repeat`, `MirroredRepeat` or `ClampToEdge` |

### Shader

A shader is a single text file containing both the vertex and the fragment shader, written in GLSL ES
3.00. The vertex shader starts at the `##Vertex` tag and the fragment shader starts at the `##Fragment`
tag, in that order.

```glsl
##Vertex

VertexInput {
    vec2 pos : Position
    vec2 texCoord : TexCoord0
}

uniform mat3 objectToWorld;
uniform mat3 worldToView;
uniform mat3 viewToScreen;

out vec2 uv;

void main() {
    vec3 screenPos = viewToScreen * worldToView * objectToWorld * vec3(pos, 1.0);

    gl_Position = vec4(screenPos.xy, 0.0, 1.0);
    uv = texCoord;
}

##Fragment

in vec2 uv;

out vec4 FragColor;

uniform sampler2D mainTex;
uniform vec4 tint;

void main() {
    FragColor = texture(mainTex, uv) * tint;
}
```

Do not write the `#version` directive in either shader, or the default float precision in the fragment
shader. The engine adds them for you.

#### Vertex input

The `VertexInput` block is required and replaces the `layout (location = 0) in` declarations of regular
GLSL. Each line declares one input as `type name : Semantic`, without a semicolon. The block cannot
contain empty lines between the inputs, or comments.

The **semantic** tells the engine which part of the mesh the input comes from. It can be one of:

- `Position`
- `Normal`
- `Color`
- `TexCoord0` to `TexCoord3`
- `Custom0` to `Custom3`

If the mesh does not have a semantic that the shader asks for, the input is filled with zeros.

#### Uniforms set by the engine

The renderer sets these uniforms for every entity it draws. You only need to declare the ones you use.

| Uniform | Type | Value |
| ------- | ---- | ----- |
| `objectToWorld` | `mat3` | The object to world matrix |
| `worldToView` | `mat3` | The view matrix |
| `viewToScreen` | `mat3` | The screen matrix |
| `time` | `float` | The current time in seconds |

All other uniforms get their values from the material.

### Material

A material references a shader and provides the values of its uniforms.

```json
{
  "Shader": { "Source": "Engine", "Guid": 3 },
  "Textures": {
    "mainTex": { "Source": "Project", "Guid": 1002 }
  },
  "Properties": {
    "tint": {
      "Type": "Color",
      "Value": { "r": 255, "g": 255, "b": 255, "a": 255 }
    }
  }
}
```

| Key | Value |
| --- | ----- |
| `Shader` | A reference to a shader asset |
| `Textures` | Maps the name of each `sampler2D` uniform to a texture asset |
| `Properties` | Maps the name of every other uniform to its type and value |

`Textures` and `Properties` must always be present, but they can be empty objects. The type of a property
is one of the following:

| Type | GLSL type | Value |
| ---- | --------- | ----- |
| `Float` | `float` | A number |
| `Int` | `int` | An integer |
| `Color` | `vec4` | An object with the channels `r`, `g`, `b` and `a`, from 0 to 255. The shader receives them from 0 to 1 |

!!! note "Work in progress"
    The engine can also read the types `Float2`, `Float3` and `Bool` from the file, but it cannot send
    them to the shader yet. Using them in a material will fail an assertion.

### Mesh

A mesh stores each vertex attribute in its own buffer, along with the indices that form the triangles.
This is a quad with positions and texture coordinates:

```json
{
  "VertexCount": 4,
  "VertexData": [
    {
      "Semantic": "Position",
      "Type": "Float",
      "Count": "Two",
      "Data": [-0.5, -0.5, -0.5, 0.5, 0.5, 0.5, 0.5, -0.5]
    },
    {
      "Semantic": "TexCoord0",
      "Type": "Float",
      "Count": "Two",
      "Data": [0, 0, 0, 1, 1, 1, 1, 0]
    }
  ],
  "IndexData": [0, 2, 1, 0, 3, 2]
}
```

| Key | Value |
| --- | ----- |
| `VertexCount` | The number of vertices in the mesh |
| `VertexData` | A list of buffers, one for each vertex attribute |
| `IndexData` | A list of vertex indices, where every three indices form a triangle |

Each buffer in `VertexData` has the following keys:

| Key | Value |
| --- | ----- |
| `Semantic` | What the buffer contains. These are the same semantics used by shaders |
| `Type` | The type of each component: `Float`, `Int`, `UInt`, `Byte` or `UByte` |
| `Count` | The number of components per vertex, written as a word: `One`, `Two`, `Three` or `Four` |
| `Normalize` | Optional, `false` by default. Whether `Byte` and `UByte` values are converted to the -1 to 1 and 0 to 1 ranges |
| `Data` | A flat list of numbers. Its length must be `VertexCount` multiplied by `Count` |

### Build scenes config

The `Assets` folder must also contain a file named `buildscenes.config` directly inside it. It tells the
engine which scenes are part of the game. It is not loaded like the other assets, so it does not need
a meta file.

```json
{
  "MasterScene": 2001,
  "BuildScenes": [
    { "Guid": 2002 },
    { "Guid": 2003 }
  ]
}
```

| Key | Value |
| --- | ----- |
| `MasterScene` | The guid of the master scene, which is instantiated when the engine starts |
| `BuildScenes` | A list of all the other scenes in the game. The position of a scene in this list, starting from 0, is its build index |

These are plain guids and not asset references, because the scenes always come from the project.
