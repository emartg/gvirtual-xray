# Notice

This repository is a downstream copy of gVirtualXRay, by Franck P. Vidal and the gVirtualXRay contributors. It is not the
upstream project and is not endorsed by its authors. This file states what it is based on and how it differs.

## The Upstream Base

| | |
|---|---|
| Project | gVirtualXRay (gVXR), [https://sourceforge.net/projects/gvirtualxray/](https://sourceforge.net/projects/gvirtualxray/) |
| Version | 2.1.0, upstream's tag `v2.1.0` (commit `53e5d7b`, 2026-06-09) |
| Imported as | `cee4003` (2026-09-23), the files of `v2.1.0` with Windows line endings |
| Copyright | Copyright (c) 2019, Dr Franck P. Vidal, as stated in [LICENSE](LICENSE); the changes of this repository are Copyright (c) 2026-present, Eric Martínez Gamero, Universidad Rey Juan Carlos; the authors are listed in [CONTRIBUTORS](CONTRIBUTORS) |
| License | BSD 3-Clause License ([LICENSE](LICENSE)), unchanged; this repository's own changes are under the same license |

The copyright notices of the upstream authors in the source files are kept as they are. The files that this repository
changed add the maintainer's copyright line after them, the files that it created carry the maintainer's own header, and a
file with lines of another contributor of gVirtualXRay 2.1.0 names that contributor. Upstream gVirtualXRay has moved on
since 2.1.0; this repository does not follow it, and none of its later changes are included.

The releases of this repository have their own numbers, from 0.1.0 ([CHANGELOG.md](CHANGELOG.md)). The library keeps the
version of its code base, 2.1.0: it is the version that it reports (the macros `gVirtualXRay_VERSION_*` of its generated
configuration header, and `getVersionOfCoreGVXR()` of SimpleGVXR).

## The Differences

The physics are those of 2.1.0, and so is the X-ray computation but for the correction of the L-buffer described below. The
differences are listed by area; [CHANGELOG.md](CHANGELOG.md) gives the details of each change.

### Build

- The build works with MinGW-w64 GCC on Windows: Windows is detected with `_WIN32` in the generated configuration header,
  the libraries are selected by their MinGW names (`libX.a`), circular static dependencies are linked in a group, the
  resource headers are written in one operation, the bundled Assimp does not treat its warnings as errors, and the xraylib
  DLL is copied beside the programs and installed. A small header, `mingw_fix.h`, is force-included with MinGW only.
- The core library can be used from another CMake project with `add_subdirectory`: the target `gVirtualXRay::gVirtualXRay`
  carries its include directories, preprocessor definitions, and C++ standard, and the tests and the installation rules
  are left out when the repository is not the top-level project (the option `gVXR_INSTALL`).
- The minimum version of CMake is 3.26; the library is compiled as C++23.
- The coverage flags of the Debug configuration are an option, `gVXR_COVERAGE`, off by default.
- Boost is found without its header-only component; zlib is downloaded from addresses that keep its version.
- On Windows without a gzip, the download of one is checked: the configuration stops with a message when it fails, and
  never records a gzip that does not exist.
- LibTIFF is downloaded from a copy of its source archive in the release `third-party-1` of this repository, then from its
  own server, with upstream's checksum. It is built without the optional codecs LERC and libdeflate, as upstream does
  with the other optional ones, so that the build does not depend on what is installed.
- A project can choose a shared GLEW (`GLEW_USE_STATIC_LIBS` off); the static GLEW stays the default.
- GLFW is configured whenever `USE_GLFW` is on, not only for the tests and SimpleGVXR, so that the library alone can be
  configured with it.
- Vulkan is looked for only when GLFW is used, because its types come from the GLFW header.
- Git LFS is not needed: the two large reference files of `TestSinogramFromMesh` are downloaded from the release
  `test-data-1` of this repository, and the other test data are plain files.

### The Computation of the Image

With a point source, the length of the path of each ray through the objects (the L-buffer) is now the exact one of the mesh, up
to the precision of the graphics card. In 2.1.0, the position inside a triangle was interpolated without perspective, which
gives wrong lengths in triangles that are large and not parallel to the detector; an object behind the source was projected
through it; and what is behind the detector counted, with a parallel beam too. The images change where these errors were.

The largest error of the length of the path, in mm, on a GeForce GTX 1660 SUPER (water, 80 keV, the source at 100 cm from the
centre of the scene and at 150 cm from the detector):

| Case | 2.1.0 | This repository |
|---|---|---|
| A cube of 6 cm turned 25 degrees (12 triangles) | 1.42 | 0.018 |
| A cube of 20 cm turned 25 degrees (12 triangles) | 16.4 | 0.016 |
| A cube of 10 cm, and another of the same material behind the source | 100 (the one in front disappears) | 0.016 |
| The same cube, and a long box beside the source that crosses its plane | 129 | 0.019 |
| A cube of 10 cm behind the detector | 100 (it counts) | 0 |
| A cube of 10 cm across the detector | 67.6 (all of it counts) | 0.067 |

A model of many small triangles barely changes: the X-ray image of the Welsh dragon (457,345 triangles) changes by at most
0.04 grey levels of 255 with 32 bits. With 16 bits, 11 of its 204,800 pixels change by more than 1, up to 1.36: the
rounding of that precision moves them, and its error is 3.03 before and after. The images before and after, with their
differences and their errors:
[simple shapes](docs/images/l_buffer/before_and_after_simple_shapes.png),
[the Welsh dragon](docs/images/l_buffer/before_and_after_welsh_dragon.png), and
[objects behind the source or the detector](docs/images/l_buffer/before_and_after_objects_out_of_the_beam.png). A source inside
the material of a mesh is still not supported ([docs/limitations.md](docs/limitations.md#the-source-cannot-be-inside-a-mesh)).

### Library

- `Context::adoptCurrentContext()` and `Context::isExternal()` let an application that owns its OpenGL context use the
  library on it; `release()` and the destructor of such a context free the objects of the library but destroy no window,
  display, or context. Without a call to them, nothing changes.
- The widget spheres of `XRayDetector` are built with 3 subdivisions instead of 10, so that creating a detector takes
  under a millisecond instead of more than a second.
- `initialiseGLEW()` and `initializeGLEW()` take a verbose level, 0 by default, so that the line `Initialise GLEW` is no
  longer printed at each context.
- The logger writes to the console as well as to its file.
- The header of a MetaImage file is written as binary: gVirtualXRay 2.1.0 wrote it as text, so that on Windows the
  data of a `.mha` file, which follow the header in the same file, were damaged.
- Compressed MetaImage files (`.mha`, and `.mhd` with its `.raw.gz`) can be loaded; gVirtualXRay 2.1.0 only wrote them. An
  image whose data do not shrink, such as noise of 8 bits, is written whole, where 2.1.0 wrote a compressed `.mha` file
  without data and without an error. A header that says that plain data are compressed is now an error; 2.1.0 ignored it
  (one of its reference images, corrected here, had such a header).
- A file that holds only data (the `.raw` file of a `.mhd` image, or one given to `loadRAW()`) is read from its first byte,
  whatever its value: 2.1.0 skipped a first byte 0x0A.
- A MetaImage file whose pixels are not of the type of the image (a file of `short` loaded in an `Image<float>`, for example)
  is converted value by value, and one with the most significant byte first is read in the right order. 2.1.0 gave wrong
  values in both cases, without an error, and wrote out of the memory of the image when the type of the file was larger.
- `Image::save()` with a file name in a `std::string` compresses when it is asked to: 2.1.0 ignored the request. The save
  functions of SimpleGVXR, such as `saveLastXRayImage()`, ask for it by default (`useCompression = true`), so **their
  MetaImage files are now compressed**, and a `.mhd` file comes with a `.raw.gz` file instead of a `.raw` one; `false` as
  their second argument gives the files of 2.1.0.
- On Windows, a context is requested from GLFW and OpenGL only; GLX and EGL stay the fallbacks on the other platforms.

### SimpleGVXR and Its Demos

- A window title can be set (`setWindowTitle`); `DemoDragon` names its three windows after their precision.
- Closing a window stops the render loop instead of opening the window again.
- `DemoConvolutionKernel` reports where it writes its results and returns a non-zero exit code when it fails.

### Tests and Continuous Integration

- The tests are labelled `cpu` (no OpenGL context needed) and `opengl`.
- New tests: `TestAdoptCurrentContext` (an application's context), `TestDetectorResize` (a renderer initialised again for
  a new number of pixels), `TestPathLength` (the length of the path of each ray, against the exact one), `TestMetaImage`
  (the MetaImage files, saved and loaded, plain and compressed), and the consumer project (`gvxr/tests/consumer`, the library used with
  `add_subdirectory`).
- A continuous integration on GitHub Actions builds and tests the library on Linux (GCC, with the OpenGL tests on a virtual
  display) and Windows (MinGW GCC, the tests that need no OpenGL context), and builds the consumer project with the system packages of Linux and of MSYS2.

### Documentation

- The documentation of upstream gVirtualXRay is replaced by this repository's own: this file, the [README](README.md), and
  the documents of [docs/](docs/), with the credits in [docs/sources.md](docs/sources.md) and the diagrams in
  `docs/diagrams/`.

### What Was Removed

This repository keeps the C++ core library, SimpleGVXR, their tests and demos, and the Welsh dragon example. It does not
provide:

- the wrappers of SimpleGVXR (Python, R, Ruby, Tcl, C#, Java, Perl, and GNU Octave) and the Python package;
- the Python scripts and the wxPython interface (`gvxrGUI`);
- the Conan, Docker, Read the Docs, and CDash files;
- the prebuilt xraylib for macOS and for Linux on 64-bit ARM (the platforms of this repository are Windows and Linux on
  x86_64);
- the second copy of the test data in `SimpleGVXR/tests/data/`;
- the documentation of upstream gVirtualXRay (its documents, tutorials, posters, screenshots, and Doxygen
  configuration), its logos, and its code of conduct;
- the packaging with CPack.

## Reporting Problems

Problems of this repository go to its [issues](https://github.com/emartg/gvirtual-xray/issues); problems that are also in
upstream gVirtualXRay go to the [upstream project](https://sourceforge.net/projects/gvirtualxray/).
