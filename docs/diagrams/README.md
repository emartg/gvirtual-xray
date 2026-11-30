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
| The computation of an X-ray image | [sequence/compute_image.mmd](sequence/compute_image.mmd) | [sequence/compute_image.png](sequence/compute_image.png) | The calls of `XRayRenderer::initialise()` and `computeImage()` in order: the shader programs, the five framebuffer objects, the L-buffer (path length through each group of meshes), the sum of mu x dx per energy channel, and the energy fluence. It gives the measured cost of each part (Release and Debug, GTX 1660 SUPER, 256x128 pixels, 4 meshes), what is read live at every call, and what is sized at `initialise()` |
| The classes of the core library | [uml/core_classes.mmd](uml/core_classes.mmd) | [uml/core_classes.png](uml/core_classes.png) | `XRayRenderer`, `XRayDetector`, `XRayBeam`, `SceneGraphNode`, `PolygonMesh` (and its subclasses), `VBO`, `Shader`, `FramebufferObject`, `Context`, and `ResourceManager`, with who owns whom and who only points to whom |
| The jobs of the continuous integration | [ci/jobs.mmd](ci/jobs.mmd) | [ci/jobs.png](ci/jobs.png) | At a glance, what the workflows `ci.yml` and `diagrams.yml` run: the two builds with their tests, the consumer test on Linux and Windows, and the check of the diagrams ([details](#the-continuous-integration)) |
| The release flow | [releasing/release_flow.mmd](releasing/release_flow.mmd) | [releasing/release_flow.png](releasing/release_flow.png) | The four steps of a release and who does them, from the documents to the GitHub release ([details](#the-release-flow)) |

Not drawn yet: the flow of data from the scene to the detector and the superbuild and its dependencies.

## Style

The two diagrams of a process (the continuous integration and the release flow) are read at a glance: one reading
direction, boxes of one or two short lines, one color for each kind of step, a group only where its title says something,
and no boxes of notes. What a reader needs beyond that is in the text, here or in the document that the diagram belongs to.
The two other diagrams predate this style.

## Behind the Process Diagrams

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

stops with an error when a `.png` has no `.mmd` (a source was deleted or renamed), when a `.mmd` has no `.png` (the image was not rendered), when an image is not a PNG file, when a source is empty, or when a file is ignored by git (a rule of `.gitignore` matches its path, so `git add` would skip it; the check needs `git` for this part). It needs only Python and runs in the workflow `diagrams.yml` on every pull request and push to `main`, in a few seconds. It does not check that an image is up to date with its source: that is what rendering and reviewing before a release is for.

## Adding a diagram

1. Write `docs/diagrams/<subfolder>/<name>.mmd` (names in lowercase with underscores) from the code, not from memory, and keep the line of the index above. Do not name a subfolder like a build folder (`release`, `debug`, `build`, `out`): the rules of `.gitignore` match those names at any depth, and the files would never be committed (this is why the release flow is in `releasing/`).
2. Render it with `python docs/diagrams/diagrams.py render` and look at the image.
3. Run `python docs/diagrams/diagrams.py check`, and check that `git status` lists both files before committing them together.
