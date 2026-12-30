# Limitations

What this repository does not support or does not provide, and the known issues of its current state. The build
instructions are in [build_instructions.md](build_instructions.md); the differences from upstream gVirtualXRay are in
[NOTICE.md](../NOTICE.md).

## Platforms and Compilers

- **Supported:** Windows with MinGW-w64 GCC, and Linux on x86_64 with GCC. Both are built and tested by the continuous
  integration.
- **MSVC is not supported.** The library compiles with MSVC, but the tests stop at a duplicate zlib symbol when they link.
- **Clang has not been tried.**
- **macOS and Linux on ARM are not supported:** the prebuilt xraylib of the repository is for Windows and Linux on x86_64 only,
  and the configuration stops on another platform with a message that says so.
- **CMake 3.26 or newer** is required, and the library is compiled as C++23.

## What Is Not Provided

- **No wrappers and no Python package:** the wrappers of SimpleGVXR (Python, R, Ruby, Tcl, C#, Java, Perl, and GNU Octave),
  the Python package of upstream gVirtualXRay, and its Python scripts and graphical interface are not part of this
  repository. It is for C++ applications.
- **No binary packages:** the library is built from source.
- **No published API reference:** the public headers carry the comments of each class and function.

## Known Issues

### The source cannot be inside a mesh

**Effect.** With a point source inside a mesh, the image is wrong without an error: that mesh does not attenuate, and in the
pixels that see it, neither does any other object of the same material. The objects of other materials are right. The source
can be anywhere outside the meshes: a mesh can be behind it, beside it, or across its plane (the plane through the source,
parallel to the detector), and only what is between the source and the detector counts.

**Cause.** The L-buffer adds the distances of the faces where a ray enters a mesh and subtracts those where it leaves it. From
the inside, a ray leaves the mesh and never enters it, so the faces of the pixel do not match, and the filter that removes
the artifacts drops the pixel for that material. The test `TestPathLength` keeps this behaviour.

**Workaround.** Move the source out of the mesh.

### The installed CMake package files do not work

**Effect.** After `cmake --install`, another project cannot use the library through `find_package(gVirtualXRay)` or
`find_package(SimpleGVXR)`: its configuration or its build stops. The Welsh dragon example of `SimpleGVXR-examples/`, which is
built that way, cannot be configured against an installation.

**Cause.** The package files are upstream's, written as variables rather than exported targets, and they do not describe the
installation: `gVirtualXRay_USE_FILE` is empty, the libraries and most include directories point to the build and source
folders, the imported targets that the link line names (`OpenGL::GLX`, `OpenMP::OpenMP_CXX`) are never created, and some
headers that the public headers include (those of SimpleGVXR other than `SimpleGVXR.h`, xraylib, XrayPhysics, and the
downloaded Boost) are not installed.

**Workaround.** Use the library with `add_subdirectory` and the target `gVirtualXRay::gVirtualXRay`
([integration.md](integration.md)); the consumer project of the continuous integration does it. To try SimpleGVXR by hand, use
its demos ([build_instructions.md](build_instructions.md#simplegvxr-and-its-demos)).

### Compressed MetaImage files cannot be loaded

**Effect.** The library saves `.mha` and `.mhd` files with compressed data when it is asked to, but it cannot load them: the
loading stops with the message that the file is too small to hold the data.

**Cause.** The code of gVirtualXRay 2.1.0, unchanged here: its loader reads the data as they are in the file, and the code
that decompresses them is commented out.

**Workaround.** Save without compression, the default. The `.raw.gz` file of a compressed `.mhd` image is a gzip file: it can
be decompressed with `gzip`, and the header then needs `CompressedData = False` and the new name in `ElementDataFile`.

### A data file that starts with the byte 0x0A loads shifted

**Effect.** When the first byte of the `.raw` file of a `.mhd` image, or of a file given to `loadRAW`, is 0x0A, the data are
read from the second byte: the values of the loaded image are wrong, without an error. It depends on the value of the
first pixel.

**Cause.** The code of gVirtualXRay 2.1.0, unchanged here: the loader skips a first byte 0x0A, the end of the last line of
the header of a `.mha` file, in the files that hold only data too.

**Workaround.** Save the image as `.mha`: its data follow the byte 0x0A that the loader skips, and are read from their first
byte.

### The request to compress is ignored when `Image::save()` gets a `std::string` file name

**Effect.** `Image::save(const std::string&, ...)` called with `true` for the compression writes the file without compression
(`CompressedData = False`) and says nothing. SimpleGVXR saves its images through it, so the compression argument of its
save functions has no effect.

**Cause.** The code of gVirtualXRay 2.1.0, unchanged here: that function does not pass the argument on to the function that
takes a `const char*`.

**Workaround.** None is needed to use the files, which are valid and only larger. `saveMHA()`, `saveMHD()`, and `save()` with a
`const char*` file name do compress, but the library cannot load what they write (see above).

### `SGVXR_TestAcquisitionFile` fails now and then at its cases `BHPI` and `distances`

**Effect.** On Windows with a graphics card, this SimpleGVXR test passes in some runs and fails in others, at one of two cases. In
`BHPI`, the beam hardening index rises between two thicknesses of aluminium where the test expects it to decrease (between 1.2
and 1.3 mm, from 0.4135 to 0.4150, in a run of 2026-11-25). In `distances`, the object-to-detector distance is not within 0.1
mm of the expected 1 mm. On a GeForce GTX 1660 SUPER, the test alone failed in 10 of 15 runs on 2026-12-01 (`BHPI` 7 times,
`distances` once, both twice) and in 7 of 10 runs on 2026-12-03 (`BHPI` 5 times, `distances` twice). Under Mesa on Linux, it
passed in most runs and failed at `distances` in one.

**Cause.** The physics of upstream gVirtualXRay 2.1.0, unchanged here; not investigated further. The result of a run is not
the same from one run to the next.

**Workaround.** Run it again (`ctest -R SGVXR_TestAcquisitionFile`). The core library's tests are not affected, and the
continuous integration does not build SimpleGVXR.

### Two other SimpleGVXR tests have stopped with a segmentation fault on Windows

**Effect.** On Windows with a graphics card, `SGVXR_TestIsoSurface` stopped with a segmentation fault in 1 of 15 runs on
2026-12-01 (in its case `TestIsoSurface2`, the one that uses an OpenGL compute shader) and once more in a run of all the
tests, and `SGVXR_TestMassAttenuationCoefficients` once in a run of all the tests on 2026-12-02 (and in none of 15 runs
alone). Both passed in the six runs of all the SimpleGVXR tests on 2026-12-03.

**Cause.** Not established; the code of upstream gVirtualXRay 2.1.0, unchanged here.

**Workaround.** Run the test again.

### Two SimpleGVXR tests fail under Mesa's software renderer

**Effect.** On Linux under Xvfb with Mesa's software renderer (llvmpipe), `SGVXR_TestBeerLambertLawMonoChromatic` and
`SGVXR_TestIsoSurface` fail. Neither reads a data file.

**Cause.** Not established; they fail in the same way on the earlier states of the repository, so they come from the
environment (the software renderer), not from a change of the code.

**Workaround.** Run the SimpleGVXR tests on a graphics card.

### `TestShotNoise` fails now and then

**Effect.** `TestShotNoise` (label `opengl`) fails in some runs with the message of its check of the maximum value. On Windows
with a GeForce GTX 1660 SUPER, it failed once in a run of all the tests and in 1 of 100 further runs on 2026-12-01. The
continuous integration runs it on Linux.

**Cause.** The test of upstream gVirtualXRay 2.1.0, unchanged here: it compares the average, the standard deviation, and the
maximum of the noisy image that the library computes with those of a noisy image that the test draws itself from
`std::random_device`, within 5 % or an absolute difference of 1 (1.5 for the maximum). The maximum of random draws differs from
one run to the next.

**Workaround.** Run it again (`ctest -R TestShotNoise`); on a pull request, run the failed job again.

### Two core tests need a graphics card

**Effect.** On Linux under Xvfb, `TestOpenGLContext` fails (its compute shader check reads back 0 where the shader wrote -1000)
and `TestCubeSource` takes about 5 minutes. The continuous integration leaves them out.

**Workaround.** Run them on a graphics card, where they pass.
