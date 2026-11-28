#
#
# Copyright (c) 2026-present, Eric Martínez Gamero, Universidad Rey Juan Carlos,
# All rights reserved.
#
# Redistribution and use in source and binary forms, with or without modification,
# are permitted provided that the following conditions are met:
#
# 1. Redistributions of source code must retain the above copyright notice,
# this list of conditions and the following disclaimer.
#
# 2. Redistributions in binary form must reproduce the above copyright notice,
# this list of conditions and the following disclaimer in the documentation and/or
# other materials provided with the distribution.
#
# 3. Neither the name of the Bangor University nor the names of its contributors
# may be used to endorse or promote products derived from this software without
# specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
# ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
# THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
# ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
# FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
# DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
# SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
# CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
# OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
# THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#
# @author     Eric Martínez Gamero
#
#
# CMakeLists.txt of the consumer test, a standalone project that uses the core library of gVirtualXRay through
# ADD_SUBDIRECTORY(), as a project does with this repository as a Git submodule. It verifies that the library
# is built alone (without SimpleGVXR, the tests, or the installation rules), and
# that a target that links to gVirtualXRay::gVirtualXRay gets the headers, the preprocessor definitions, and the
# C++ standard of the library.
#
# Configure it with the options of the dependencies of the platform, for example on GNU/Linux with the system
# packages (the USE_SYSTEM_* options are described in gvxr/cmake/options.cmake):
#
#   cmake -S gvxr/tests/consumer -B build-consumer -DUSE_SYSTEM_GLEW=ON -DUSE_SYSTEM_ASSIMP=ON ...
#


CMAKE_MINIMUM_REQUIRED (VERSION 3.26 FATAL_ERROR)

PROJECT (gVirtualXRay_Consumer_Test LANGUAGES CXX)

# The consumer does not have to use the C++ standard of the library: the library requires its own
SET (CMAKE_CXX_STANDARD 20)
SET (CMAKE_CXX_STANDARD_REQUIRED ON)
SET (CMAKE_CXX_EXTENSIONS OFF)

# This project has tests, which must not turn on the tests of gVirtualXRay
INCLUDE (CTest)

# Build the core library alone, without a GLFW of its own: the application provides the OpenGL context
SET (BUILD_SIMPLEGVXR OFF)
SET (USE_GLFW OFF)
SET (USE_GLEW ON)

# Add gVirtualXRay from the root of this repository (a binary directory is required, since it is not a subdirectory)
ADD_SUBDIRECTORY (${CMAKE_CURRENT_SOURCE_DIR}/../../.. gVirtualXRay)

IF (NOT TARGET gVirtualXRay::gVirtualXRay)
    MESSAGE (FATAL_ERROR "The target gVirtualXRay::gVirtualXRay does not exist")
ENDIF ()

# The tests and SimpleGVXR must not be built when the library is used by another project
# With GLEW_USE_STATIC_LIBS OFF (a shared GLEW), the target must not ask its consumers for the static GLEW
IF (DEFINED GLEW_USE_STATIC_LIBS AND NOT GLEW_USE_STATIC_LIBS)
    GET_TARGET_PROPERTY (GVXR_INTERFACE_DEFINITIONS gVirtualXRay INTERFACE_COMPILE_DEFINITIONS)
    GET_TARGET_PROPERTY (GVXR_LINK_LIBRARIES gVirtualXRay LINK_LIBRARIES)
    IF ("${GVXR_INTERFACE_DEFINITIONS}" MATCHES "GLEW_STATIC")
        MESSAGE (FATAL_ERROR "gVirtualXRay::gVirtualXRay defines GLEW_STATIC although GLEW_USE_STATIC_LIBS is OFF")
    ENDIF ()
    IF (NOT "GLEW::GLEW" IN_LIST GVXR_LINK_LIBRARIES OR "GLEW::glew_s" IN_LIST GVXR_LINK_LIBRARIES)
        MESSAGE (FATAL_ERROR "gVirtualXRay::gVirtualXRay does not link the shared GLEW (GLEW::GLEW): ${GVXR_LINK_LIBRARIES}")
    ENDIF ()
    MESSAGE (STATUS "gVirtualXRay::gVirtualXRay uses the shared GLEW")
ENDIF ()

IF (TARGET SimpleGVXR OR TARGET TestMixture)
    MESSAGE (FATAL_ERROR "SimpleGVXR and the tests of gVirtualXRay must not be built for consumers")
ENDIF ()

# Create the consumer executable
ADD_EXECUTABLE (TestConsumer TestConsumer.cxx GlewVersion.cxx)
TARGET_LINK_LIBRARIES (TestConsumer PRIVATE gVirtualXRay::gVirtualXRay)

# xraylib is a shared library on Windows: copy its DLL beside the executable
IF (WIN32 AND XRAYLIB_SHARED_LIB_PATH)
    ADD_CUSTOM_COMMAND (TARGET TestConsumer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${XRAYLIB_SHARED_LIB_PATH} $<TARGET_FILE_DIR:TestConsumer>)
ENDIF ()

ADD_TEST (NAME TestConsumer COMMAND TestConsumer)
