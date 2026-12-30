/*

Copyright (c) 2026-present, Eric Martínez Gamero, Universidad Rey Juan Carlos,
All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
this list of conditions and the following disclaimer in the documentation and/or
other materials provided with the distribution.

3. Neither the name of the Bangor University nor the names of its contributors
may be used to endorse or promote products derived from this software without
specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

*/


/**
********************************************************************************
*
*   @file       TestPathLength.cxx
*
*   @brief      Unit testing: the length of the path of each ray through boxes,
*               read from the image with the Beer-Lambert law, against the exact
*               length. The boxes are made of large triangles (12 each) and are
*               turned, behind the source, across the plane of the source,
*               across the detector, or behind it; the detector faces the source
*               or is turned; the source is a point, a set of points, or a
*               parallel beam. The last test keeps what the image is when the
*               source is inside a mesh, which is not supported.
*
*   @author     Eric Martínez Gamero
*
*   @section    License
*               BSD 3-Clause License.
*
*               For details on use and redistribution please refer
*               to http://opensource.org/licenses/BSD-3-Clause
*
********************************************************************************
*/


//******************************************************************************
//  Include
//******************************************************************************
#ifndef GVXR_GVIRTUALXRAY_CONFIG_H
#include "gVirtualXRay/gVirtualXRayConfig.h"
#endif

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#ifndef GVXR_TYPES_H
#include "gVirtualXRay/Types.h"
#endif

#ifndef GVXR_UNITS_H
#include "gVirtualXRay/Units.h"
#endif

#ifndef GVXR_CUBE_MESH_H
#include "gVirtualXRay/CubeMesh.h"
#endif

#ifndef GVXR_SCENEGRAPH_NODE_H
#include "gVirtualXRay/SceneGraphNode.h"
#endif

#ifndef GVXR_XRAY_BEAM_H
#include "gVirtualXRay/XRayBeam.h"
#endif

#ifndef GVXR_XRAY_DETECTOR_H
#include "gVirtualXRay/XRayDetector.h"
#endif

#ifndef GVXR_XRAY_RENDERER_H
#include "gVirtualXRay/XRayRenderer.h"
#endif

#ifndef GVXR_LOGGER_H
#include "gVirtualXRay/Logger.h"
#endif

#ifndef GVXR_utils_h
#include "utils.h"
#endif


//******************************************************************************
//  Name space
//******************************************************************************
using namespace gVirtualXRay;


//******************************************************************************
//  Global variables
//******************************************************************************
Context g_GL_context;


#ifdef HAS_OPENGL
namespace
{
    const RATIONAL_NUMBER g_energy(80.0 * keV);
    const RATIONAL_NUMBER g_HU_water(0.0);
    const RATIONAL_NUMBER g_HU_bone(1330.0);


    //------------------------------------------------------------------------
    // A point or a vector in double precision
    struct Point
    //------------------------------------------------------------------------
    {
        double x;
        double y;
        double z;

        Point(double anX, double aY, double aZ): x(anX), y(aY), z(aZ) {}
        Point(const VEC3& aVector): x(aVector.getX()), y(aVector.getY()), z(aVector.getZ()) {}

        Point operator+(const Point& aPoint) const { return Point(x + aPoint.x, y + aPoint.y, z + aPoint.z); }
        Point operator-(const Point& aPoint) const { return Point(x - aPoint.x, y - aPoint.y, z - aPoint.z); }
        Point operator*(double aFactor) const { return Point(x * aFactor, y * aFactor, z * aFactor); }
        double dot(const Point& aPoint) const { return x * aPoint.x + y * aPoint.y + z * aPoint.z; }
        double length() const { return std::sqrt(dot(*this)); }
    };


    //------------------------------------------------------------------------
    // A box: a cube of 1 cm, scaled, turned around the Y axis, and moved
    struct Box
    //------------------------------------------------------------------------
    {
        VEC3 size;
        VEC3 centre;
        double angle;
        RATIONAL_NUMBER HU;

        // The length inside the box of the segment between two points
        double getPathLength(const Point& aStart, const Point& anEnd) const
        {
            const double radians(angle * std::acos(-1.0) / 180.0);
            const Point axis_x(std::cos(radians), 0.0, -std::sin(radians));
            const Point axis_y(0.0, 1.0, 0.0);
            const Point axis_z(std::sin(radians), 0.0, std::cos(radians));

            const Point origin(aStart - Point(centre));
            const Point segment(anEnd - aStart);
            const Point* p_axes[] = {&axis_x, &axis_y, &axis_z};
            const double half_size[] = {size.getX() / 2.0, size.getY() / 2.0, size.getZ() / 2.0};

            double enter(0.0);
            double leave(1.0);
            for (unsigned int i(0); i < 3; ++i)
            {
                const double position(origin.dot(*p_axes[i]));
                const double direction(segment.dot(*p_axes[i]));
                if (std::abs(direction) < std::numeric_limits<double>::epsilon())
                {
                    if (std::abs(position) > half_size[i]) return 0.0;
                }
                else
                {
                    const double first((-half_size[i] - position) / direction);
                    const double second((half_size[i] - position) / direction);
                    enter = std::max(enter, std::min(first, second));
                    leave = std::min(leave, std::max(first, second));
                }
            }
            return std::max(0.0, leave - enter) * segment.length();
        }
    };


    //------------------------------------------------------------------------
    // The difference between the lengths of an image and the exact ones, in mm
    struct Difference
    //------------------------------------------------------------------------
    {
        double mean = 0.0;
        double max = 0.0;
        double longest_path = 0.0;
        unsigned int number_of_pixels = 0;
    };


    //------------------------------------------------------------------------
    // A detector of 40 x 40 cm at 50 cm behind the centre, a point source at
    // 100 cm in front of it, and a monochromatic beam
    struct Scene
    //------------------------------------------------------------------------
    {
        XRayBeam beam;
        XRayDetector detector;
        std::vector<Box> boxes;

        Scene(const std::vector<Box>& aBoxSet, double aPixelSize = 2.0 * mm):
            boxes(aBoxSet)
        {
            beam.initialise(g_energy);

            detector.setResolutionInUnitsOfLengthPerPixel(aPixelSize);
            detector.setNumberOfPixels(Vec2ui(200, 180));
            detector.setDetectorPosition(VEC3(0.0, 0.0, 50.0 * cm));
            detector.setUpVector(VEC3(0.0, 1.0, 0.0));
            detector.setXrayPointSource(VEC3(0.0, 0.0, -100.0 * cm));
        }

        // The energy that reaches each pixel, over the energy without any box
        std::vector<double> computeImage()
        {
            SceneGraphNode scene_graph("root", nullptr);
            for (std::size_t i(0); i < boxes.size(); ++i)
            {
                const std::string label("box " + std::to_string(i));
                scene_graph.addChild(label, CubeMesh<GLdouble>(1.0 * cm));

                MATRIX4 transformation;
                transformation.translate(boxes[i].centre);
                transformation.rotate(boxes[i].angle, VEC3(0.0, 1.0, 0.0));
                transformation.scale(boxes[i].size.getX() / cm, boxes[i].size.getY() / cm, boxes[i].size.getZ() / cm);
                scene_graph.getChild(label).setLocalTransformation(transformation);
                scene_graph.getChild(label).getPolygonMesh().setHounsfieldValue(boxes[i].HU);
            }

            XRayRenderer renderer;
            renderer.initialise(XRayRenderer::OPENGL, 255, &detector, &beam);
            for (std::size_t i(0); i < boxes.size(); ++i)
            {
                renderer.addInnerSurface(&scene_graph.getChild("box " + std::to_string(i)));
            }
            renderer.enableArtifactFilteringOnGPU();
            renderer.computeImage(Matrix4x4<GLfloat>());

            const RATIONAL_NUMBER* p_data(renderer.getEnergyFluence().getRawData());
            const std::size_t size(std::size_t(detector.getNumberOfPixels().getX()) * detector.getNumberOfPixels().getY());
            std::vector<double> image(p_data, p_data + size);
            for (double& value : image) value /= g_energy;

            renderer.release();
            return image;
        }

        // The linear attenuation coefficient of a material, in the unit of length of the library
        static double getMu(RATIONAL_NUMBER aHU)
        {
            SceneGraphNode node("material", nullptr);
            node.getPolygonMesh().setHounsfieldValue(aHU);
            return node.getPolygonMesh().getPhotonCrossSection().getLinearAttenuationCoefficient(g_energy);
        }

        // The centre of a pixel
        Point getPixel(unsigned int aColumn, unsigned int aRow) const
        {
            const Point right(detector.getRightVector());
            const Point up(detector.getUpVector());
            const VEC2 pixel_size(detector.getPixelSizeInUnitOfLength());
            return Point(detector.getDetectorPosition()) +
                    right * ((aColumn + 0.5 - detector.getNumberOfPixels().getX() / 2.0) * pixel_size.getX()) +
                    up * ((aRow + 0.5 - detector.getNumberOfPixels().getY() / 2.0) * pixel_size.getY());
        }

        // The exact image, from the lengths of the paths and the Beer-Lambert law
        std::vector<double> computeExactImage() const
        {
            std::vector<double> mu;
            for (const Box& box : boxes) mu.push_back(getMu(box.HU));

            const unsigned int width(detector.getNumberOfPixels().getX());
            const unsigned int height(detector.getNumberOfPixels().getY());
            const unsigned int number_of_samples(detector.getNumberOfSourceSamples());
            const Point beam_vector(Point(detector.getDetectorPosition()) - Point(detector.getXraySourceCentre()));

            std::vector<double> image(std::size_t(width) * height, 0.0);
            for (unsigned int row(0); row < height; ++row)
            {
                for (unsigned int column(0); column < width; ++column)
                {
                    const Point pixel(getPixel(column, row));
                    for (unsigned int sample(0); sample < number_of_samples; ++sample)
                    {
                        const Point start(detector.useParallelBeam() ?
                                pixel - beam_vector : Point(detector.getSourceSamplePosition(sample)));
                        double attenuation(0.0);
                        for (std::size_t i(0); i < boxes.size(); ++i)
                        {
                            attenuation += mu[i] * boxes[i].getPathLength(start, pixel);
                        }
                        image[column + std::size_t(row) * width] += std::exp(-attenuation) / number_of_samples;
                    }
                }
            }
            return image;
        }

        // Compare the image with the exact one, as lengths of water. The
        // pixels without attenuation in both are not counted in the mean
        Difference compare(const std::string& aName)
        {
            const std::vector<double> image(computeImage());
            const std::vector<double> exact_image(computeExactImage());
            const double mu(getMu(g_HU_water));

            Difference difference;
            for (std::size_t i(0); i < image.size(); ++i)
            {
                const double length(-std::log(image[i]) / mu / mm);
                const double exact_length(-std::log(exact_image[i]) / mu / mm);
                difference.longest_path = std::max(difference.longest_path, exact_length);
                difference.max = std::max(difference.max, std::abs(length - exact_length));
                if (length > 0.001 || exact_length > 0.001)
                {
                    difference.mean += std::abs(length - exact_length);
                    ++difference.number_of_pixels;
                }
            }
            if (difference.number_of_pixels) difference.mean /= difference.number_of_pixels;

            LOGGER.logNow("") << aName << ": difference with the exact path: mean " << difference.mean <<
                    " mm, max " << difference.max << " mm, on " << difference.number_of_pixels <<
                    " pixels (longest path " << difference.longest_path << " mm)" << std::endl;
            return difference;
        }
    };


    //------------------------------------------------------------------------
    // The lengths of the image are the exact ones
    void check(const Difference& aDifference)
    //------------------------------------------------------------------------
    {
        EXPECT_LT(aDifference.mean, 0.01);

        // A graphics card places the vertices on a grid of 1/256 of a pixel. On a face
        // seen almost from its edge, that moves the length by some tenths of a millimetre
        EXPECT_LT(aDifference.max, 0.4);
    }
}


//---------------------------------------
TEST(TestPathLength, CreateOpenGLContext)
//---------------------------------------
{
    initGL(g_GL_context);
    if (!g_GL_context.isReady())
    {
        GTEST_SKIP() << "No OpenGL context could be created";
    }
    LOGGER.logNow("") << "OpenGL " << glGetString(GL_VERSION) << ", " << glGetString(GL_RENDERER) << std::endl;
}


//----------------------------------
TEST(TestPathLength, LargeTriangles)
//----------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    // The position inside a triangle that is not parallel to the detector
    // needs an interpolation with perspective
    Scene small_cube({{VEC3(6.0 * cm, 6.0 * cm, 6.0 * cm), VEC3(0.0, 0.0, 0.0), 25.0, g_HU_water}}, 0.6 * mm);
    check(small_cube.compare("Cube of 6 cm turned 25 degrees"));

    Scene large_cube({{VEC3(20.0 * cm, 20.0 * cm, 20.0 * cm), VEC3(0.0, 0.0, 0.0), 25.0, g_HU_water}});
    check(large_cube.compare("Cube of 20 cm turned 25 degrees"));
}


//-------------------------------------
TEST(TestPathLength, BoxesOffTheCentre)
//-------------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    // Two materials, and two boxes of the same one that overlap on the image
    Scene scene({{VEC3(6.0 * cm, 8.0 * cm, 4.0 * cm), VEC3(-5.0 * cm, 3.0 * cm, -20.0 * cm), 40.0, g_HU_water},
                 {VEC3(5.0 * cm, 5.0 * cm, 9.0 * cm), VEC3(-4.0 * cm, 1.0 * cm, 25.0 * cm), -15.0, g_HU_water},
                 {VEC3(2.0 * cm, 12.0 * cm, 3.0 * cm), VEC3(1.0 * cm, -2.0 * cm, 5.0 * cm), 60.0, g_HU_bone}});
    check(scene.compare("Three boxes of two materials"));
}


//-------------------------------------
TEST(TestPathLength, BoxBehindTheSource)
//-------------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    // The box behind the source is not on the path of any ray
    const Box in_front{VEC3(10.0 * cm, 10.0 * cm, 10.0 * cm), VEC3(0.0, 0.0, 0.0), 0.0, g_HU_water};
    const Box behind{VEC3(10.0 * cm, 10.0 * cm, 10.0 * cm), VEC3(0.0, 0.0, -150.0 * cm), 0.0, g_HU_water};

    Scene alone({behind});
    check(alone.compare("Box behind the source, alone"));

    Scene both({in_front, behind});
    check(both.compare("Box in front of the source, and one of the same material behind it"));
}


//--------------------------------------------------
TEST(TestPathLength, BoxAcrossThePlaneOfTheSource)
//--------------------------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    // A long box starts behind the source, passes beside it, and enters the beam. The source is outside
    Scene scene({{VEC3(4.0 * cm, 10.0 * cm, 80.0 * cm), VEC3(10.0 * cm, 0.0, -85.0 * cm), -20.0, g_HU_water},
                 {VEC3(10.0 * cm, 10.0 * cm, 10.0 * cm), VEC3(0.0, 0.0, 0.0), 0.0, g_HU_water}});
    check(scene.compare("Long box beside the source, across its plane"));

    // A floor of 4 m below the source
    Scene floor({{VEC3(400.0 * cm, 10.0 * cm, 400.0 * cm), VEC3(0.0, -15.0 * cm, 0.0), 0.0, g_HU_water}});
    check(floor.compare("Floor below the source, across its plane"));
}


//-------------------------------------------------
TEST(TestPathLength, FaceInThePlaneOfTheSource)
//-------------------------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    // The first face of the box is exactly in the plane of the source, which is outside the box
    Scene beside({{VEC3(20.0 * cm, 10.0 * cm, 60.0 * cm), VEC3(13.0 * cm, 0.0, -70.0 * cm), 0.0, g_HU_water}});
    check(beside.compare("Box beside the source, with a face in its plane"));

    // The last face is in the plane: the box is wholly behind the source
    Scene behind({{VEC3(20.0 * cm, 10.0 * cm, 60.0 * cm), VEC3(0.0, 0.0, -130.0 * cm), 0.0, g_HU_water},
                  {VEC3(10.0 * cm, 10.0 * cm, 10.0 * cm), VEC3(0.0, 0.0, 0.0), 0.0, g_HU_water}});
    check(behind.compare("Box behind the source that touches its plane"));
}


//---------------------------------------
TEST(TestPathLength, BoxBehindTheDetector)
//---------------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    const VEC3 size(10.0 * cm, 10.0 * cm, 10.0 * cm);

    Scene behind({{size, VEC3(0.0, 0.0, 80.0 * cm), 0.0, g_HU_water}});
    check(behind.compare("Box behind the detector"));

    // Only the part in front of the detector counts
    Scene across({{size, VEC3(0.0, 0.0, 50.0 * cm), 30.0, g_HU_water}});
    check(across.compare("Box across the detector"));

    Scene parallel({{size, VEC3(0.0, 0.0, 80.0 * cm), 0.0, g_HU_water},
                    {size, VEC3(12.0 * cm, 0.0, 50.0 * cm), 30.0, g_HU_water}});
    parallel.detector.setParallelBeam();
    check(parallel.compare("Parallel beam, box behind the detector and box across it"));
}


//-----------------------------------
TEST(TestPathLength, TurnedDetector)
//-----------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    // The detector is turned around its vertical axis, to both sides
    for (const double angle : {-35.0, 35.0})
    {
        Scene scene({{VEC3(6.0 * cm, 8.0 * cm, 4.0 * cm), VEC3(-2.0 * cm, 3.0 * cm, 0.0), 40.0, g_HU_water}});
        scene.detector.autoAlignDetector(false);
        scene.detector.rotateDetector(angle, VEC3(0.0, 1.0, 0.0));
        check(scene.compare("Detector turned " + std::to_string(int(angle)) + " degrees"));
    }
}


//----------------------------------
TEST(TestPathLength, SeveralSamples)
//----------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    // A source of 8 points, at the corners of a cube of 1 cm
    Scene scene({{VEC3(10.0 * cm, 10.0 * cm, 10.0 * cm), VEC3(0.0, 0.0, 0.0), 25.0, g_HU_water}});
    scene.detector.setCubicSource(VEC3(0.0, 0.0, -100.0 * cm), 2, 1.0 * cm);
    ASSERT_EQ(scene.detector.getNumberOfSourceSamples(), 8u);
    check(scene.compare("Source of 8 points"));
}


//--------------------------------
TEST(TestPathLength, ParallelBeam)
//--------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    Scene scene({{VEC3(20.0 * cm, 20.0 * cm, 20.0 * cm), VEC3(0.0, 0.0, 0.0), 25.0, g_HU_water}});
    scene.detector.setParallelBeam();
    check(scene.compare("Parallel beam, cube of 20 cm turned 25 degrees"));
}


//-------------------------------------------------
TEST(TestPathLength, SourceInsideABoxIsNotSupported)
//-------------------------------------------------
{
    if (!g_GL_context.isReady()) GTEST_SKIP() << "No OpenGL context";

    // The rays leave the box but never enter it. The filter of the artifacts drops
    // these pixels for the whole material: this test keeps what docs/limitations.md says
    const VEC3 size(10.0 * cm, 10.0 * cm, 10.0 * cm);
    const Box around_the_source{size, VEC3(0.0, 0.0, -100.0 * cm), 0.0, g_HU_water};
    const Box same_material{size, VEC3(0.0, 0.0, 0.0), 0.0, g_HU_water};
    const Box other_material{size, VEC3(0.0, 0.0, 0.0), 0.0, g_HU_bone};

    // The box around the source does not attenuate, and neither does a box of the same material
    for (const std::vector<Box>& boxes : {std::vector<Box>{around_the_source}, std::vector<Box>{around_the_source, same_material}})
    {
        for (const double value : Scene(boxes).computeImage())
        {
            ASSERT_NEAR(value, 1.0, 1e-6);
        }
    }

    // A box of another material is right
    const std::vector<double> image(Scene({around_the_source, other_material}).computeImage());
    const std::vector<double> reference(Scene({other_material}).computeImage());
    ASSERT_EQ(image.size(), reference.size());
    ASSERT_LT(*std::min_element(reference.begin(), reference.end()), 0.5);
    for (std::size_t i(0); i < image.size(); ++i)
    {
        ASSERT_NEAR(image[i], reference[i], 1e-6);
    }
}
#endif
