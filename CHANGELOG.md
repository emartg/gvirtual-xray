# Changelog
All notable changes to this repository, a downstream copy of gVirtualXRay 2.1.0 ([NOTICE.md](NOTICE.md)), are documented in
this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres
to [Semantic Versioning](https://semver.org/). Its versions are its own; the sections from [2.1.0] down are the releases of
upstream gVirtualXRay that this repository is based on.

## [Unreleased]

### Changed
- The chronograms in `docs/diagrams/chronology/` date the release v0.1.1: the timeline has its row, and the Gantt chart of the fixes its bar.

## [0.1.1] - 2027-01-02

A release of corrections, all of errors that come from gVirtualXRay 2.1.0. With a point source, the length of the path of each
ray through the objects is now the exact one, so the X-ray images change where it was wrong; and MetaImage files are loaded
with their own values, whether they are compressed or not, and whatever their pixel type and the order of their bytes. The
save functions of SimpleGVXR now compress their MetaImage files unless they are told not to. The library still reports the
version 2.1.0, the version of its code base.

### Added
- The test `TestPathLength` (label `opengl`): the length of the path of each ray through boxes of large triangles, turned, behind the source, across its plane or with a face in it, across the detector, and behind it, against the exact length, with a point source, a source of several points, a parallel beam, and a turned detector; and what the image is with the source inside a box, which is not supported.

### Changed
- **The save functions of SimpleGVXR write compressed MetaImage files unless they are told not to.** Their argument `useCompression` has always been `true` by default, and it had no effect (see Fixed, `Image::save()`): `saveLastXRayImage("image.mhd")` now writes `image.mhd` and `image.raw.gz`, where it wrote `image.raw`, and the data of a `.mha` file are compressed. `false` as the second argument gives the files of before. TIFF files do not change, nor the projections that a CT acquisition saves, which are TIFF files.
- `Image::loadRAW()` has a last argument, `aCompressionFlag` (`false` by default), to load compressed data (gzip or zlib).
- The chronograms in `docs/diagrams/chronology/` have the release v0.1.0 and the work after it, with a Gantt chart of its own, `gvxr_gantt_fixes`.
- The seven class diagrams in `docs/diagrams/uml/` give each block the color of its kind of class, and have a legend of the colors and the arrows. Relations that did not match the code are corrected, and `utilities_and_exceptions` shows its classes with their members and relations. `docs/diagrams/README.md` describes the style.
- `docs/diagrams/diagrams.py check` warns, with the reason, when git cannot say which files it ignores (git is missing, or the folder is not a repository); it passed without having looked. It asks git once for all the files.
- `docs/limitations.md` says that the source cannot be inside the material of a mesh, and that it can be in the cavity of a closed hollow one. `docs/integration.md` says what a parallel beam counts: all that is in front of the detector, also behind the source.

### Fixed
- The length of the path of the rays through the objects (the L-buffer) with a point source. gVirtualXRay 2.1.0 interpolated the position inside a triangle without perspective, so the length was wrong in large triangles that are not parallel to the detector (up to 1.4 mm in a cube of 6 cm, and 16 mm in one of 20 cm), projected the objects behind the source through it, and counted what is behind the detector, with a parallel beam too. The three versions of the shaders `l_buffer_*.vert` and `l_buffer_*.frag` now interpolate with perspective, cut away what is behind the source, and count only what is in front of the detector: against the exact path, the largest error of these cases is 0.07 mm. **The images change** where these errors were; those of a model of many small triangles barely change. A source inside the material of a mesh is still not supported (`docs/limitations.md`). `NOTICE.md` has the measurements, and `docs/images/l_buffer/` the images before and after.
- MetaImage files with compressed data, which the library could write and not read, can be loaded: `.mha`, and `.mhd` with its `.raw.gz`. The field `CompressedDataSize`, which other programs write, is accepted, and data that are damaged, that have another size than the image, or that are not compressed although the header says so stop the loading with an error. The loader ignored that field before: the header of one reference image of `TestScintillator`, which had it wrong, is corrected.
- The first byte of a file that holds only data (the `.raw` file of a `.mhd` image, or a file given to `loadRAW()`) was skipped when its value was 0x0A, so all the values of the image were wrong, without an error. The end of the header is now skipped only in `.mha` files, also when its lines end with 0x0D and 0x0A.
- `Image::save()` with a file name in a `std::string` ignored the request to compress the data.
- A `.mha` file saved with compression had no data, without an error, when the data did not shrink (noise of 8 bits, for example): `deflate()` had no room for a result longer than its input.
- On a Linux system with the development packages of libdeflate and LERC, which `libtiff-dev` installs on Ubuntu, the LibTIFF that the build compiles used them, and no program linked: `undefined reference to libdeflate_...` and `lerc_...`. Both optional codecs are now off, like the others that the library does not use.
- A MetaImage file whose pixels are of another type than the image was copied without conversion: the values were wrong, without an error, and a larger type (a file of `double` loaded in an `Image<float>`) was written out of the memory of the image. Each value is now converted.
- A MetaImage file with the most significant byte first (`ElementByteOrderMSB = True` or `BinaryDataByteOrderMSB = True`), and `loadRAW()` when it is asked to change the order of the bytes, gave wrong values: the bytes were not turned around.

## [0.1.0] - 2026-12-03

The first release of this repository, compared with gVirtualXRay 2.1.0, its base: the build works with MinGW-w64 and from
another CMake project, an application can use the library on its own OpenGL context, a continuous integration builds and
tests it on Windows and Linux, the downloads of the dependencies and the MetaImage files of Windows are fixed, and the
documentation is this repository's own; the parts that it does not need are removed. The X-ray computation and the physics
are those of 2.1.0. The library still reports the version 2.1.0, the version of its code base (the macros
`gVirtualXRay_VERSION_*` of its generated configuration header, and `getVersionOfCoreGVXR()` of SimpleGVXR).

### Added
- `Context::adoptCurrentContext()` and `Context::isExternal()`: an application that owns an OpenGL context (3.2 or newer) can use the library on it. `release()` and the destructor of an adopted context free the objects of the library but destroy no window, display, or context. Without a call to them, nothing changes.
- The target `gVirtualXRay::gVirtualXRay` for a project that adds the repository with `add_subdirectory`, with the include directories, the preprocessor definitions, and the C++ standard of the library as usage requirements. The option `gVXR_INSTALL`, on when the repository is the top-level project, guards the installation rules, and the default build type is set only for the top-level project.
- The consumer project `gvxr/tests/consumer`: a standalone CMake project that builds the library with `add_subdirectory`, links the target, and uses it without an OpenGL context (a mixture of elements, and the version of the GLEW that the target links).
- Test labels: `cpu` for the tests that need no OpenGL context, `opengl` for the others, so that a machine without a graphics driver can run the first group (`ctest -L cpu`).
- The test `TestAdoptCurrentContext` (label `opengl`): adopting without a current context fails; an adopted context computes the energy transmitted through a cube of soft tissue with a cylinder of bone within 1 percent of the Beer-Lambert law; releasing it leaves the application's context ready and current.
- The test `TestDetectorResize` (label `opengl`): after `XRayDetector::setNumberOfPixels()`, a second `XRayRenderer::initialise()` on the same renderer gives the image of a new renderer, larger or smaller and square or not, with the inner surfaces, their transformations, and their materials kept, and the beam and the detector as they were set; the outer surface must be added again.
- The test `TestMetaImage` (label `cpu`): the data of an image saved as `.mha`, plain or compressed, and as `.mhd` reach the disk byte for byte, and the plain files load back unchanged.
- The option `gVXR_COVERAGE`, off by default: with it, the Debug configuration on Linux is compiled with the coverage flags, and the target adds `--coverage` to the link options of its consumers.
- SimpleGVXR: `setWindowTitle()` sets the title of the window; `DemoDragon` names its three windows after their precision (32-bit, 16-bit, and mixed).
- A continuous integration on GitHub Actions (`.github/workflows/ci.yml`), on every pull request and every push to `main`: on Linux, GCC builds the library and its tests and runs the `cpu` tests and the `opengl` tests on a virtual display with Mesa (all but `TestOpenGLContext` and `TestCubeSource`, which the software renderer cannot run); on Windows, MinGW-w64 GCC builds them and runs the `cpu` tests; the consumer project is built with the system packages of Linux (with the runner's CMake and with CMake 3.26.4, and with a shared GLEW) and of MSYS2 (with a shared GLEW). The build folder of the superbuild is cached.
- The documentation of this repository, written for it: a new `README.md` (with a notice that the repository is a downstream copy, badges, an X-ray image of the Welsh dragon written by the demo `DemoDragon`, and the index of the documents), `NOTICE.md` (the upstream base and every difference), and, in `docs/`, `build_instructions.md`, `integration.md` (using the library from an application), `limitations.md` (what is not supported, and the known issues), and `sources.md` (the authors, sources, versions, and licenses of the project, its bundled code, its dependencies, and its resources).
- A Troubleshooting section in the build instructions with the failures of a configuration or a build: a build folder with the tools of another compiler, the download of Boost with MinGW's CMake, the download of gzip on Windows, the download of the test data, a missing target after an update, and the tests that need an OpenGL context.
- Diagrams in `docs/diagrams/`: the computation of an X-ray image, the data from the scene to the image, the dependencies, a timeline and two Gantt charts of the development, the classes of the core library (a UML set: an overview and the diagrams of its parts), the jobs of the continuous integration, and the release flow, with the script `docs/diagrams/diagrams.py` that renders them with a pinned Mermaid command-line tool and checks that every image has its source. The workflow `diagrams.yml` runs that check on every pull request.

### Changed
- The minimum version of CMake is 3.26 instead of 4.2, declared as the range `3.26...4.2`: a version older than 4.2 uses the policies of its own version, and a newer one those of 4.2. The library is still compiled as C++23.
- `initialiseGLEW()` and `initializeGLEW()` take a verbose level (`aVerboseLevel`, default 0, like the other functions of the library that can print details): the line `Initialise GLEW` is no longer logged when a context is created or adopted, unless a level greater than 0 is given. Errors of GLEW are still logged.
- The logger writes to the console as well as to its log file.
- On Windows, a context is requested from GLFW and OpenGL only; GLX and EGL stay the fallbacks on the other platforms.
- `DemoConvolutionKernel` reports where it writes its results and returns a non-zero exit code when it fails.
- The reference data of `TestSinogramFromMesh` (`phantom_projections` and `phantom_sinogram`, two files of 68 MB and their headers) are no longer in the repository: they are the archive `gvxr-test-data-1.zip` (7.9 MB), the asset of the release `test-data-1` of this repository. The configuration with the tests downloads it once into the build folder, checks its SHA-256, and extracts it (`cmake/DownloadTestData.cmake`); `gVXR_TEST_DATA_ARCHIVE` gives the path of a copy downloaded by hand. `.gitattributes` marks the `.raw` test data as binary.
- The build instructions, moved from `BUILD.md` to `docs/build_instructions.md`, are rewritten for this repository (prerequisites, dependencies, Windows and Linux, the options, SimpleGVXR and its demos, the tests with their labels and expected results, the installation, the continuous integration); the instructions of upstream's release 1.1.5 that they kept are dropped.
- The changelog is `CHANGELOG.md` (it was `CHANGELOG`), with upstream's releases kept below this repository's.
- The attribution of the files, for every change since the import of gVirtualXRay 2.1.0: the files that this repository created carry the maintainer's copyright line and name; the upstream files that it changed keep their copyright lines and authors and add the maintainer's; `Image.inl`, `DemoDragon.cxx`, `SimpleGVXR/demos/CMakeLists.txt`, and `gvxr/cmake/dependencies.cmake` name the other contributors of 2.1.0 whose lines they still hold; `TestAdoptCurrentContext.cxx` and `consumer/TestConsumer.cxx` keep the copyright of the upstream tests that part of their code comes from; the copyright block that `TestXRayDetectorConstruction.cxx` carried by mistake is replaced by the maintainer's; `CONTRIBUTORS` lists the maintainer.

### Removed
- The SWIG wrappers of SimpleGVXR (`Wrappers/`: Python 3, Python 2, R, Ruby, Tcl, C#, Java, Perl, and GNU Octave) with `cmake/External_Wrappers.cmake` and the option `BUILD_WRAPPERS`, and the Doxygen and Sphinx documentation of SimpleGVXR (`SimpleGVXR/doc/`, the option `BUILD_SimpleGVXR_DOCUMENTATION`), which fed the Python wrapper and Read the Docs. The SimpleGVXR demos take the Welsh dragon mesh from `SimpleGVXR-examples/WelshDragon/` (the same file). The Python scripts that need the Python wrapper (`TestBeerLambertLawPolyChromatic.py` in `gvxr/tests/` and `SimpleGVXR/tests/`, and `SimpleGVXR-examples/WelshDragon/welsh-dragon.py`) are removed too; no test runs them.
- The upstream files that this repository does not build or use: the Python packaging (`pip/`, `setup.py`, `pyproject.toml`, `VERSION.txt`, `edit_version.sh`), the Read the Docs configuration (`.readthedocs.yaml`), the Conan files (`conanfile.txt`, `conanfile-amd-aac6.txt`, `conanfile-manylinux2014.txt`), the Docker files (`docker/`), the wxPython GUI (`gvxrGUI/`), `CMakeLists.old` and `gvxr/CMakeLists.old`, the CDash files (`CTestConfig.cmake`, `gvxr/CTestCustom.cmake`, `gvxr/Dashboard.cmake`, `SimpleGVXR/CTestConfig.cmake`), the former build documents (`BUILD.txt`, `BUILD.pdf`, `md2pdf.sh`), `amd_hackhathon.txt`, the diagrams `architecture.dia` and `architecture.png` and `dependency_graph.dia` and `dependency_graph.png`, and the one-off script `fix_win32_guards.ps1`.
- The second copy of the test data, `SimpleGVXR/tests/data/` (49 files, the same as in `gvxr/tests/data/`): SimpleGVXR's tests read the files of `gvxr/tests/data/`. Two files of `gvxr/tests/data/` that no test reads: `125kV.tsv` and `TestTubeSpectrum.pdf` (a plot written by `TestTubeVoltage.py`).
- The prebuilt xraylib for macOS (`gvxr/dependencies/xraylib/apple/`) and for GNU/Linux on 64-bit ARM (`gvxr/dependencies/xraylib/linux-arm64-v8/`), 86 MB. The platforms of this repository are Windows and GNU/Linux on x86_64; the configuration on another platform stops with a message that says so.
- The documentation of upstream gVirtualXRay: `doc/`, `gvxr/doc/` (with the Doxygen configuration and the option `BUILD_gVXR_DOCUMENTATION`), `screenshots/`, the HTML and Markdown documents of `gvxr/` (`README`, `BUILD`, `GettingStarted`, `ISSUE_TEMPLATE`) with the scripts that built documents (`gvxr/md2hdml.sh`, `gvxr/cmake/prepare_dist.sh`, `SimpleGVXR/run-doc.sh`), the logos (`Logo.png`, `Logo-transparent-large.png`, `Logo-transparent-small.png`, `logo-pack/`), and `CODE_OF_CONDUCT.md`. The license files and the copyright notices of the source files are unchanged.
- The README of upstream gVirtualXRay (its Python usage, packages, awards, and citations), replaced by this repository's, and upstream's `CONTRIBUTING.md` and `SECURITY.md`, replaced by the section "Contributing and Reporting Problems" of the README.
- The packaging with CPack (the sections of the CMake files that configured it, which named files that do not exist); the installation rules stay.

### Fixed
- The build with MinGW-w64 GCC on Windows: the generated configuration header detects Windows with `_WIN32`; the OpenGL functions that MinGW did not declare are declared by a small header, `mingw_fix.h`, force-included with MinGW only; the libraries of the project and of the dependencies are selected by their MinGW names (`libX.a`); the circular static dependencies of Assimp and zlib are linked in a group in the tests and demos, and the archive of SimpleGVXR is listed once; the resource headers of `Bin2C.cmake` are written in one operation; the bundled Assimp no longer treats its warnings as errors (`ASSIMP_WARNINGS_AS_ERRORS=OFF`); the xraylib DLL is copied beside the demos and installed; the SimpleGVXR tests link the libraries they use.
- Closing a window of SimpleGVXR stopped nothing: the window opened again. The render loop now stops.
- With `USE_SYSTEM_BOOST=ON`, the configuration failed with Boost 1.90 ("Could not find a package configuration file provided by boost_interprocess"): Boost is now found without its header-only component `interprocess`.
- A program that linked a Debug build of the library on Linux failed with undefined references to `__gcov_init` and the other coverage functions, because every Debug build was compiled with the coverage flags. They are now added only with `gVXR_COVERAGE`.
- Creating an `XRayDetector` took more than a second (four in Debug) because its constructor built two spheres of more than 20 million triangles for its widgets; the spheres now have 1,280 triangles.
- A project that builds the library with a shared GLEW could not use it: the static GLEW was forced. The value of `GLEW_USE_STATIC_LIBS` that the project sets is now kept (with `OFF`, `gVirtualXRay::gVirtualXRay` links the shared GLEW and does not define `GLEW_STATIC`); the static GLEW stays the default, and the GLEW that the superbuild builds is static.
- The library did not compile on a machine with Vulkan installed when it was configured without GLFW (`USE_GLFW` off): the configuration defined `HAS_VULKAN`, but the Vulkan types come only from the GLFW header. The configuration now looks for Vulkan only when GLFW is used.
- The library alone could not be configured with GLFW, the default: with `BUILD_TESTING` and `BUILD_SIMPLEGVXR` off and `USE_GLFW` on, the configuration stopped with "the dependency target glfw of target gVirtualXRay does not exist", because GLFW was configured only for the tests, the wrappers, and SimpleGVXR while the library, which includes its header, depends on it. GLFW is now configured whenever `USE_GLFW` is on.
- On Windows, saving an image as `.mha` damaged its data, without an error: the file was written as text, so every byte 0x0A of the image was written as two bytes. `.mha` is the format of the files that SimpleGVXR saves when it is given no file name. The file is now written as binary, so the lines of the headers of `.mha` and `.mhd` files also end on Windows as they do on Linux. The `.mha` files that gVirtualXRay 2.1.0 saved on Windows are damaged.
- A build of the dependencies from a new build folder stopped at the download of zlib: zlib.net keeps only the latest release at its root and no longer has zlib 1.3.2. The superbuild downloads the same archive (same version and checksum) from the GitHub release of zlib, or from the fossils folder of zlib.net.
- A build of the dependencies stopped at the download of LibTIFF whenever `download.osgeo.org`, its only address, answered with an error. The superbuild downloads the same archive (same version and checksum) from the release `third-party-1` of this repository, which keeps an unchanged copy, and then from `download.osgeo.org`.
- On Windows without a `gzip`, a failed download of the one that the configuration fetches went unnoticed: the configuration ended without an error, recorded a program that did not exist, even when configuring again, and the build stopped later without naming gzip. The download and the extraction are now checked, the configuration stops with a message that says what to do, and a recorded path that does not exist is forgotten, so that a build folder broken this way recovers.

## [2.1.0] - 2026-06-09

### Added
- OpenMP backend on CPU (it's slow, but it is a possible solution when a GPU is not available).
- Compute the peak signal-noise ratio (PSNR) over a given number of rotations around the sample.
- Can query the GPU to retrieve the largest possible number of energy bin in the spectrum.
- Can query the GPU to retrieve the largest possible number of pixels of the detector.
- Make it possible to resize the detector: the pixel pitch is adjusted, whist the number of pixels remain the same.
- Expose the generation of iso-surfaces using the Marching Cubes algorithm.
- Compute the pixel size in radiograph (taken in the middle of the sample bounding box).
- Generate a report to show the size of the sample on the detector. It can be useful to assess the theoretical
  visibility of defects.
- Integration of two digital twins (Python only), the DTHE at INSA Lyon, and the DIAD beamline at
  the Diamond Light Source.
- Can retrieve the total incident energy without the energy response of the detector.
- Integration with Numpy (computeXRayImage and makeIsoSurface).
- Can set the number of photons per cm2 at one metre.
- Integrate https://github.com/kylechampley/XrayPhysics to generate X-ray tube spectra.
- Filter the spectra using xraylib.
- Use of mixed-precision floating point numbers.
- Compute the optimal source-object distance for a given cone-beam geometry.
- Move the sample by adjusting the source-object distance for a given cone-beam geometry.
- Add the detector gain to emulate under and overexposure.
- Make it possible to save the images in unsigned short, either with gain applied, or white level after
  flat-field correction.
- Can compute the source-detector distance, the object-detector distance and the source-object distance.
- Make it possible to detect the lack of OpenGL and create one automatically using createOpenGLContext().
- Make it possible to choose the CPU architecture (aarch64 or x86_64) to build Python wheels with Manylinux 2.34.
- Add a functionality in gvxr-core and SimpleGVXR to handle inherent filters.
- Can compute the effective atomic numbers of heterogeneous materials.
- Can save STL file in either binary (default in SimpleGVXR) or ASCII formats.
- Add accessors to FOV, magnification, SOD, SDD, and ODD.

### Changed
- In the core API, the method Mixture::getWeightSet() is renamed Mixture::getMassWeightSet.
- Make it possible to set the inherent filtration in the functions as follows:
    - gvxrPython3.utils.getSpectrumSpekpy
    - gvxrPython3.utils.getSpekpySpectrum
    - gvxrPython3.utils.getSpectrumXpecgen
    - gvxrPython3.utils.getXpecgenSpectrum
    - gvxrPython3.utils.loadSpectrumSpekpy
    - gvxrPython3.utils.loadSpectrumXpecgen
    - gvxrPython3.utils.loadSpekpySpectrum
    - gvxrPython3.utils.loadXpecgenSpectrum
  The default values are: 0.5 mm of Al.

### Fixed
- Ray tracing on CPU now works.
- gauss2d has a signed/unsigned int issue.
- Make sure the unit of length is applied when creating a mesh with makeIsoSurface.

## [2.0.10] - 2025-02-17

### Added
- Print out some of the compilation parameters that can be turned on/off
- Can interactively change the markers' size in the 3D visualisation
- Make it possible to set a mixture using symbols for the chemical elements and make the weight of one of the elements the balance of the others.
- Ignore energy bins that do not contribute to the spectrum.

## [2.0.9] - 2025-02-06

### Fixed
- All the functions of SimpleGVXR are documented using Doxygen and are available in Python.

## [2.0.8] - 2024-08-01

### Added
- Rotation of the source centre on its focal spot or any arbitrary rotation centre.
- Show the 1st pixel position in the 3D visualisation.
- Show the detector centre in the 3D visualisation.
- Show the world's origin.
- Can tilt the detector.
- Rotation axis for CT scan acquisition can be overwritten.
- Exporter to JSON file (Python only)
- Add new scintillators: Gd2O2S DRZ-Plus, NaI, and others from https://doi.org/10.1016/j.nima.2015.08.041.
- There is a new function (`getSupportedScintillatorMaterials`) to find which scintillator materials are supported.
- There is now a function to perform a CT scan in C++. It makes it possible to save the CT scan acquisition parameters in a JSON file.
- It is now possible to hide a window.
- It is now possible to use the close window widget (i.e. clicking on cross at top of the window).
- Add an interface in SimpleGVXR to the implicit modelling functionalities. It is now possible to create virtual samples using metaballs.
- Can now invert face normals (it was previously restricted to vertex normals).
- When the marching cubes is used to create a surface from a 3D volume made of voxels, the volume is padded first to ascertain the surface is closed.
- Add new phantoms:
    - Added a step wedge phantom that a user can tweak (e.g. number of steps, width, height, etc.)
    - Make it possible to create a phantom made of a cylinder with sphere inserts.
    - It is possible to create a cuboid that corresponds to some kind of foam.
- Can use the `loadMeshFile` function and set the parent. It is useful when adding one mesh into another one. This way, if the parent is moved, the children follow.
- Can move a visualisation window from the code.

## [2.0.7] - 2023-11-08

### Added
- Can create cuboids. It's simpler for the user than a cube that is rescaled.
- The smallest total energy for a bin is 1 eV instead of 0.
- Can now set the X-ray tube voltage to generate a beam spectrum. The method is not enabled, tho.
- The focal spot can be a square shape.
- The focal spot can be a square rectangle.
- It is now possible to have a detector that is not perpendicular to the vector from the source to the centre of the detector.

## [2.0.6] - 2023-05-23

### Added
- Add Poisson noise
- Can generate flat field images, with and without Poisson noise
- Can set the total number of photons. This is useful when using a complex polychromatic spectrum with Poisson noise.
- Enable the use of software rendering using Mesa.
- Support spectral imaging.

## [2.0.5] - 2023-03-08

### Fixed
- Both versions 2.0.4 & 2.0.5 are the same due to mishandling on pypi.

## [2.0.4] - 2023-03-08

### Fixed
- Fix bug in loading the spectrum from a text file (JSON)
- Fix bug in converting voxel data in HU to mu. There must have been an infinite loop.

## [2.0.3] - 2023-01-13

### Added
- Add focal spot to json2gvxr.py (Python).
- Add plugins for CIL (Python).
- Create functions to extract the beam spectrum from the JSON file without loading the spectrum (Python).

### Fixed
- When json2gvxr.py is used, file path in json files are relative to the json file, not the python script (Python).

## [2.0.2] - 2022-10-09

### Added
- The plan is to use 2.0.2 for the training at IBSim-4i 2022.
- Can assess the topology of meshes.
- Add the detector impulse response (as a LSF).

### Fixed
- Broadcast the C++ exceptions (throw) to Python (except).
- Better handling of exiting without explicitly calling destroyAllWindows().
- Better support of EGL.
- Include json2gvxr.py and utils.py in the Python package.

## [2.0.1] - 2022-08-05

### Added
- Add support for GLAD as an alternative to GLEW.

### Removed
- Get rid off all the OpenGL 2.x code.

### Fixed
- Do not link against libpython3 in Manylinux to fix issues with the repaired wheels.
- OpenGL windows are made visible if needed when `renderLoop` is called.

## [2.0.0] - 2022-08-02

### Added
- pip wheels can be build for Linux and Windows.

## [1.1.5] - 2021-07-06

### Fixed
- Move the OpenGL creation into gvxr-core
- Make sure it compiles on MS Window, Mac OS X, and GNU/Linux (desktop & supercomputer)

## [1.1.4] - 2020-09-08

### Fixed
- Now fully support EGL context
- Compiles on SuperComputing Wales
- Successful run of unit tests on SuperComputing Wales

## [1.1.3] - 2020-09-03

### Added
- Can load meshes from RAM

### Fixed
- Improve Numpy support
- See log for further bug fixes

## [1.1.2] - 2020-08-21

### Added
- Added files in root:
    - CHANGELOG (this file)
    - INSTALL.txt
    - LICENSE.txt
    - ORGANIZATION
    - README.md
    - VERSION.txt
- Added EGL support for when the computer has no screen
- Can read ASCII STL files
- Can load meshes from arrays
- Added a GUI

### Fixed
- Ease the installation from source

## [1.1.1] - 2020-01-16

### Added
- See log for a list

## [1.0.0] - 2014-12-20

### Added
- First release ever

[Unreleased]: https://github.com/emartg/gvirtual-xray/compare/v0.1.1...HEAD
[0.1.1]: https://github.com/emartg/gvirtual-xray/releases/tag/v0.1.1
[0.1.0]: https://github.com/emartg/gvirtual-xray/releases/tag/v0.1.0
