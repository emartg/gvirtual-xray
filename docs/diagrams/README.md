# Diagrams

Each diagram is kept twice, side by side, in a subfolder named after its topic:

```
docs/diagrams/<subfolder>/<name>.mmd   the Mermaid source (the file to edit)
docs/diagrams/<subfolder>/<name>.png   the rendered image (generated from the source)
```

The images are regenerated and reviewed whenever a release is about to come out, so that every `.png` matches its `.mmd`.

## Index

| Diagram | Source | Image | What it shows |
|---|---|---|---|
| The computation of an X-ray image | [sequence/compute_image.mmd](sequence/compute_image.mmd) | [sequence/compute_image.png](sequence/compute_image.png) | The calls of an application and the work of the GPU, in three steps: set up, compute, and read the result ([details](#the-computation-of-an-x-ray-image)) |
| From the scene to the image | [data_flow/scene_to_image.mmd](data_flow/scene_to_image.mmd) | [data_flow/scene_to_image.png](data_flow/scene_to_image.png) | What an application sets, the three stages on the GPU, and the image ([details](#from-the-scene-to-the-image)) |
| Dependencies of the core library | [dependencies/dependencies_and_packages.mmd](dependencies/dependencies_and_packages.mmd) | [dependencies/dependencies_and_packages.png](dependencies/dependencies_and_packages.png) | The libraries that the core library uses, where each one comes from, and what uses the core library ([details](#the-dependencies)) |
| Overview of the classes (the top of the UML set) | [uml/architecture_overview.mmd](uml/architecture_overview.mmd) | [uml/architecture_overview.png](uml/architecture_overview.png) | The five parts of the core library as blocks, SimpleGVXR, and an application that uses them |
| Simulation | [uml/simulation_module.mmd](uml/simulation_module.mmd) | [uml/simulation_module.png](uml/simulation_module.png) | `XRayRenderer` and what it reads and owns, `XRayDetector`, `XRayBeam`, and their data |
| Scene and geometry | [uml/scene_module.mmd](uml/scene_module.mmd) | [uml/scene_module.png](uml/scene_module.png) | The scene graph, the classes that load it from files, `PolygonMesh`, and its shapes |
| Anatomical meshes | [uml/anatomical_meshes.mmd](uml/anatomical_meshes.mmd) | [uml/anatomical_meshes.png](uml/anatomical_meshes.png) | The classes of the anatomical meshes, all derived from `PolygonMesh`, with the bones apart from the soft tissue |
| Materials | [uml/materials_module.mmd](uml/materials_module.mmd) | [uml/materials_module.png](uml/materials_module.png) | How the attenuation of a mesh is described: cross sections, mixtures, elements, and tissues |
| OpenGL layer | [uml/opengl_module.mmd](uml/opengl_module.mmd) | [uml/opengl_module.png](uml/opengl_module.png) | The context, the register of the OpenGL objects, shaders, vertex buffers, framebuffers, and the drawing helpers |
| Utilities and exceptions | [uml/utilities_and_exceptions.mmd](uml/utilities_and_exceptions.mmd) | [uml/utilities_and_exceptions.png](uml/utilities_and_exceptions.png) | The images, the vectors and matrices, the logger, and the helpers, with what each one owns, and the exceptions |
| The jobs of the continuous integration | [ci/jobs.mmd](ci/jobs.mmd) | [ci/jobs.png](ci/jobs.png) | At a glance, what the workflows `ci.yml` and `diagrams.yml` run: the two builds with their tests, the consumer test on Linux and Windows, and the check of the diagrams ([details](#the-continuous-integration)) |
| The release flow | [releasing/release_flow.mmd](releasing/release_flow.mmd) | [releasing/release_flow.png](releasing/release_flow.png) | The four steps of a release and who does them, from the documents to the GitHub release ([details](#the-release-flow)) |
| Timeline | [chronology/gvxr_timeline.mmd](chronology/gvxr_timeline.mmd) | [chronology/gvxr_timeline.png](chronology/gvxr_timeline.png) | The development of this repository by periods ([details](#the-chronograms)) |
| From the import to the use from an application | [chronology/gvxr_gantt_integration.mmd](chronology/gvxr_gantt_integration.mmd) | [chronology/gvxr_gantt_integration.png](chronology/gvxr_gantt_integration.png) | The work from 14 September to 28 October 2026, by topic |
| Towards the first release | [chronology/gvxr_gantt_release.mmd](chronology/gvxr_gantt_release.mmd) | [chronology/gvxr_gantt_release.png](chronology/gvxr_gantt_release.png) | The work from 17 November to 3 December 2026, by topic |
| The fixes after the first release | [chronology/gvxr_gantt_fixes.mmd](chronology/gvxr_gantt_fixes.mmd) | [chronology/gvxr_gantt_fixes.png](chronology/gvxr_gantt_fixes.png) | The work from 29 December 2026 to 1 January 2027, by topic |

## Style

The diagrams of a process (the computation of an image, the data from the scene to the image, the continuous
integration, and the release flow) are read at a glance: one reading
direction, boxes of one or two short lines, one color for each kind of step, a group only where its title says something,
and no boxes of notes. What a reader needs beyond that is in the text, here or in the document that the diagram belongs to.
The class diagrams keep UML notation in one style. A class is detailed in one diagram only; where another diagram refers
to it, it has a dashed border, the name of its module, and one to three members. Members are selected: each block shows
what explains its diagram, not the whole class, with the names of the code (`+` public, `#` protected, `-` private,
underlined for static, italics for pure virtual).

### The colors of the class diagrams

The stereotype of a block names its module, and its color says what kind of class it is, the same in every diagram:

| Color | Fill | Border | Kind of class |
|---|---|---|---|
| Blue | `#dbe9f6` | `#4a7ab0` | Simulation: `XRayRenderer`, `XRayDetector`, `XRayBeam`, `Scintillator`, `Sinogram` |
| Yellow | `#fff2cc` | `#c9a227` | Scene and geometry: the nodes, the classes that load a scene, `PolygonMesh`, the shapes, the anatomical meshes |
| Sand | `#efe6d8` | `#9c7f4f` | Bone: `BoneMesh`, the only anatomical mesh whose `isSoftTissue()` returns false |
| Green | `#e2f0d9` | `#5e9c3a` | Materials: `PhotonCrossSection`, `Mixture`, `AtomicElement`, `TissueMaterial` |
| Purple | `#ece4f7` | `#8a6cc0` | Registries and tables, each with one instance: `ResourceManager`, `ElementSet`, `MaterialSet` |
| Orange | `#fbe5d6` | `#d07a3a` | OpenGL layer: the context, and the classes that hold objects of the GPU or draw with them |
| Teal | `#dcf0f0` | `#3d9a9a` | Utilities: the images, the vectors and matrices, the logger, the helpers |
| Grey | `#f2f2f2` | `#8c8c8c` | Plain data (`SpectrumRecord`, `AttenuationCoefficient`, `Material`) and the exceptions |
| Pink | `#fbe4ef` | `#c2557f` | Outside the core library: an application, SimpleGVXR, `std::exception` |

A dashed border marks a class that another diagram details, and a border of 2 px the central class of a diagram. The blocks
of the overview are modules and not classes, so they have the color of their module and no dashed border.

Each class has a line `style <Class> fill:...,stroke:...` (with `stroke-width:2px` or `stroke-dasharray:6 4`), because
Mermaid 11.17 ignores `classDef` in a class diagram.

### The legend of the class diagrams

Every class diagram has a legend: a `note` with two lists, "Colors of the blocks" and "Arrows", which has the colors, the
dashed border, and the arrows that the diagram uses, and no others. It is white with a grey border (`noteBkgColor` and
`noteBorderColor` in the `init` line). A color is a swatch of three full-block characters whose text color is the fill,
inside a `span` with the border, because Mermaid removes the backgrounds of a note.

| Arrow | In Mermaid | In the code |
|---|---|---|
| Hollow triangle: derives from | `<\|--` | A public base class |
| Filled diamond: owns | `*--` | A member by value or in a smart pointer, a container of them, or objects that the class creates and deletes |
| Hollow diamond: holds, does not own | `o--` | A container of pointers to objects that others own |
| Plain arrow: refers to | `-->` | A pointer to an object that another owns |
| Dashed arrow: uses | `..>` | Calls to it, without a member |

An arrow can be written from either end (`A *-- B` or `B --* A`): the class on the left is placed first, so turning one
around shortens a long chain, as in `uml/materials_module`.

## The Class Diagrams

`uml/architecture_overview` is the top of the set. Each of its blocks of the core library has a diagram of its own
(`simulation_module`, `scene_module`, `materials_module`, `opengl_module`, and `utilities_and_exceptions`);
`anatomical_meshes` is a part of the scene module, apart to keep both readable. The internal structures of `Context` and of
`Image`, the nested class of `ImplicitSurface`, and the free functions are not drawn. The classes of OpenSceneGraph
(`OpenSceneGraphBinder` and `GeodeFinder`) are compiled only with it.

Two behaviours that the class diagrams do not show: `ResourceManager::releaseResources()` frees the shaders, framebuffer
objects, and vertex buffers while the context is current, and a context taken with `Context::adoptCurrentContext()` is
external, so releasing it destroys no window, display, or context ([integration.md](../integration.md)).

## Behind the Diagrams

### The computation of an X-ray image

- The costs below were measured warm, in Release (Debug in brackets), on a GeForce GTX 1660 SUPER, with 256x128 pixels, one
  energy channel, and four meshes.
- Creating an `XRayDetector` takes 0.04 ms (0.2 ms). It took 1.1 s (4 s) while its two widget spheres had 10 subdivisions
  instead of 3.
- `initialise()` takes 4.3 ms (8.3 ms): `release()` and keeping the two pointers 0.1 ms, the table of mu of water 0.5 ms, the
  seven shader programs 1.3 ms, the five framebuffer objects and their textures 1.6 ms, and the images in main memory, the
  quad of the detector, and the random generators 0.9 ms. The framebuffer objects (the L-buffer before and after cleaning,
  the cumulated L-buffers, the energy fluence, and the 3D sum of mu x dx) have the size of the detector: at 512x512 pixels
  they cost about 20 ms.
- `computeImage()` takes 3.3 ms, and reading the image back 0.15 ms (Debug: medians of 9 ms and 0.5 ms).
- A material of the diagram is a group of meshes that attenuate in the same way. The groups are made again only when
  something changed. In the L-buffer, each fragment adds or subtracts its distance to the detector along the ray, in cm, so
  that the sum is the length of the path through the group. With a point source, the GPU cuts away what is behind the
  source before it makes the fragments; the distance of a fragment behind the detector counts as 0. So only what is between
  the source and the detector adds to the path. By default, a shader then removes the artifacts of the L-buffer.
- With an outer surface, its path length is the one that is left after the inner ones, and it is added with its own
  material. With Poisson noise turned on in the beam, noise is added to the energy fluence.
- Read at every `computeImage()`, so that changing them needs no `initialise()` (the images are identical to those of a new
  renderer in 14 cases): the positions of the source and of the detector, the up vector, the pixel size, a parallel or a
  point beam, the number of samples of the source, the spectrum of the beam, the transformations of the nodes, and the
  materials (after `needUpdateSurfacePerMaterial()`).
- Sized by `initialise()`: the number of pixels of the detector, so changing it needs another `initialise()`. The number of
  energy channels is handled by the renderer itself the first time that it sees a different one.

### From the scene to the image

For each sample of the source, the first two stages run once for each material, and the third once. The third stage also
uses the energy response of the detector, which the diagram leaves out to keep its lines apart. The image holds the energy
that reaches each pixel; the application reads it with `getEnergyFluence()`.

### The dependencies

The diagram shows the core library. "Built or system": the build downloads and builds the library, unless its option
`USE_SYSTEM_...` takes the one of the system. FreeType is the other way round: the system's is used when it is found.
Besides the libraries of the diagram, the build links libpng and bzip2 for FreeType, and GBM, when it finds them, and the
window system libraries of the platform. Versions, authors, and licenses are in [sources.md](../sources.md).

### The continuous integration

Blue boxes build the library, green boxes run tests, purple boxes use the library from another project, and the orange box
checks the diagrams. The jobs are described in the build instructions
([Continuous Integration](../build_instructions.md#continuous-integration)). Also:

- Both workflows run on a push to `main`, on a pull request, and by hand. A new run cancels the earlier run of the same
  workflow and branch or pull request.
- The two builds with the bundled dependencies cache the build folder (with the archive of the test data) and the install
  prefix. The key holds the system, the compiler version, and a hash of `ci.yml`, `cmake/Build*.cmake`,
  `gvxr/cmake/Build*.cmake`, and `gvxr/cmake/dependencies.cmake`. Every run restores the cache; only a run on `main`
  saves it, after a miss.
- The OpenGL tests run on a virtual display with Mesa's software renderer, without `TestOpenGLContext` and
  `TestCubeSource`.
- The three setups of the consumer test on Linux are the CMake of the runner with a static GLEW, CMake 3.26.4 with a static
  GLEW, and the CMake of the runner with a shared GLEW. The Windows one uses a shared GLEW.
- Job times of the ten successful runs of `CI` from 2026-11-25 to 2026-11-29: the Linux build took 168 and 197 s with a
  restored cache (two runs) and 234 to 441 s without one; the Windows build, 234 and 311 s (two runs) and 398 to 764 s; the
  consumer jobs, 49 to 295 s on Linux and 167 to 244 s on Windows.

### The release flow

Blue steps are pull requests, merged with Rebase and merge; the orange check needs the workflows `CI` and `Diagrams` to pass;
purple steps are the maintainer's.

1. **Prepare:** pull requests of their own, before the release commit, redraw the diagrams that the release makes obsolete
   and take again the captures whose content changed.
2. **Release:** the Unreleased changes of `CHANGELOG.md` become the section of the version, the badges of the README are
   checked, and the release notes are written. They open with the notice of a downstream copy and name its base,
   gVirtualXRay 2.1.0. The builds and the tests are also run on Windows and Linux.
3. **Tag:** a lightweight tag `vX.Y.Z` on the merged commit, once the workflows pass on `main`.
4. **Publish:** a GitHub release made by hand with the notes, a normal release (not a pre-release), marked as the latest. A
   project that uses the library moves to the tag by a change of its own.

The releases of this repository are numbered from 0.1.0. The library keeps reporting 2.1.0, the version of its upstream base
(`gvxr/cmake/version.cmake`). The releases `test-data-1` (the reference data of `TestSinogramFromMesh`, checked by its
SHA-256) and `third-party-1` (the source archive of LibTIFF 4.4.0, checked by its MD5) are not versions of the library: they
hold files that the build downloads. A published file is never replaced or deleted; new content is a new release, which the
build files then name.

### The chronograms

The timeline and the three Gantt charts show what was done, from the commits of `main` since September 2026. A bar of a chart
is a group of related commits, from the day of the first to the day of the last one, by commit date, and each commit of that
time is in one bar. The charts split at the weeks without commits, between 28 October and 17 November and between 3 and 29
December, and give each topic the same color. The first Windows build with MinGW was made before this repository existed, so its days are an estimate,
marked "est.". Nothing planned has a date. They are kept by hand: before a release, the work merged since the last update is
added, and the release gets its bar and its row once it is made.

## Rendering

The images are made by the Mermaid command-line tool, **`@mermaid-js/mermaid-cli` version 11.17.0** (Mermaid 11.17), which needs Node.js and a Chromium-based browser (the tool downloads one the first time it runs). One command renders every diagram:

```
python docs/diagrams/diagrams.py render
```

It runs this command for each `.mmd` (the version is written in the script, `MERMAID_CLI_VERSION`):

```
npx --yes @mermaid-js/mermaid-cli@11.17.0 -i docs/diagrams/<subfolder>/<name>.mmd -o docs/diagrams/<subfolder>/<name>.png -b white -s 2
```

The environment variable `DIAGRAMS_PUPPETEER_CONFIG` names a Puppeteer configuration file (to choose another browser or to pass flags), and `DIAGRAMS_MMDC` names an installed `mmdc` program to use instead of `npx`. The images are not reproducible to the byte: the text depends on the fonts of the browser, and two renders of the same source can place a box a few pixels apart. Commit the images that the review of a release approved, and keep the old image of a diagram whose source did not change.

## Checking

```
python docs/diagrams/diagrams.py check
```

stops with an error when a `.png` has no `.mmd` (a source was deleted or renamed), when a `.mmd` has no `.png` (the image was not rendered), when an image is not a PNG file, when a source is empty, or when a file is ignored by git (a rule of `.gitignore` matches its path, so `git add` would skip it). When git is missing or fails, for example outside a repository, the check prints a warning with the reason, because that last part was not checked. It needs only Python and runs in the workflow `diagrams.yml` on every pull request and push to `main`, in a few seconds. It does not check that an image is up to date with its source: that is what rendering and reviewing before a release is for.

## Adding a diagram

1. Write `docs/diagrams/<subfolder>/<name>.mmd` (names in lowercase with underscores) from the code, not from memory, and keep the line of the index above. Do not name a subfolder like a build folder (`release`, `debug`, `build`, `out`): the rules of `.gitignore` match those names at any depth, and the files would never be committed (this is why the release flow is in `releasing/`).
2. Render it with `python docs/diagrams/diagrams.py render` and look at the image.
3. Run `python docs/diagrams/diagrams.py check`, and check that `git status` lists both files before committing them together.
