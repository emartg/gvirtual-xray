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
*   @file       TestMetaImage.cxx
*
*   @brief      Unit testing: the data of an image saved in the MetaImage format
*               reach the disk byte for byte, in one file (.mha), plain or
*               compressed, and in two (.mhd and .raw), and the plain files load
*               back unchanged. The data of the test hold many bytes 0x0A, the
*               end of a line, which a file written as text changes on Windows.
*               No OpenGL context is needed.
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

#include <bit>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "gtest/gtest.h"

#ifndef GVXR_IMAGE_H
#include "gVirtualXRay/Image.h"
#endif

#ifndef GVXR_UTILITIES_H
#include "gVirtualXRay/Utilities.h"
#endif


//******************************************************************************
//  Name space
//******************************************************************************
using namespace gVirtualXRay;


//******************************************************************************
//  Constant variables
//******************************************************************************
const unsigned int WIDTH(64);
const unsigned int HEIGHT(32);
const unsigned int NUMBER_OF_SLICES(4);
const std::size_t NUMBER_OF_BYTES(WIDTH * HEIGHT * NUMBER_OF_SLICES * sizeof(float));


//--------------------------
Image<float> createImage()
//--------------------------
{
    Image<float> image(WIDTH, HEIGHT, NUMBER_OF_SLICES);
    std::uint32_t index(0);

    for (unsigned int k(0); k < NUMBER_OF_SLICES; ++k)
    {
        for (unsigned int j(0); j < HEIGHT; ++j)
        {
            for (unsigned int i(0); i < WIDTH; ++i)
            {
                // A different value per pixel, with at least one byte 0x0A
                const std::uint32_t bits(0x41000000u | (index++ << 8) | 0x0Au);
                image.setPixel(i, j, k, std::bit_cast<float>(bits));
            }
        }
    }

    // The loader takes a first byte of 0x0A for the end of the header (a known issue, see docs/limitations.md)
    image.setPixel(0, 0, 0, 1.0f);

    return image;
}


//--------------------------------------------
std::string readFile(const char* aFileName)
//--------------------------------------------
{
    std::ifstream file(aFileName, std::ios::binary);

    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}


//------------------------------------------------------------
std::string readDataOfMetaImageFile(const char* aFileName)
//------------------------------------------------------------
{
    // The data of a .mha file start after the last line of its header, which ends with one byte, 0x0A
    const std::string last_line("ElementDataFile = LOCAL\n");
    const std::string content(readFile(aFileName));
    const std::size_t position(content.find(last_line));

    if (position == std::string::npos)
    {
        ADD_FAILURE() << aFileName << " has no header that ends with the line \"ElementDataFile = LOCAL\" and one byte 0x0A";
        return std::string();
    }

    return content.substr(position + last_line.size());
}


//---------------------------------------------------------------
void expectSameData(const Image<float>& anExpectedImage,
                    const char* apData,
                    std::size_t aNumberOfBytes)
//---------------------------------------------------------------
{
    ASSERT_EQ(aNumberOfBytes, NUMBER_OF_BYTES);
    EXPECT_EQ(std::memcmp(apData, anExpectedImage.getRawData(), NUMBER_OF_BYTES), 0);
}


//----------------------------------------------------------------
void expectSameImage(const Image<float>& anExpectedImage,
                     const Image<float>& aLoadedImage)
//----------------------------------------------------------------
{
    ASSERT_EQ(aLoadedImage.getWidth(), WIDTH);
    ASSERT_EQ(aLoadedImage.getHeight(), HEIGHT);
    ASSERT_EQ(aLoadedImage.getDepth(), NUMBER_OF_SLICES);
    expectSameData(anExpectedImage, reinterpret_cast<const char*>(aLoadedImage.getRawData()), NUMBER_OF_BYTES);
}


//--------------------------------
TEST(TestMetaImage, SingleFile)
//--------------------------------
{
    const Image<float> image(createImage());
    image.saveMHA("test_meta_image.mha", false);

    const std::string data(readDataOfMetaImageFile("test_meta_image.mha"));
    expectSameData(image, data.data(), data.size());

    expectSameImage(image, Image<float>("test_meta_image.mha"));
}


//------------------------------------------
TEST(TestMetaImage, CompressedSingleFile)
//------------------------------------------
{
    // The library cannot load compressed MetaImage files, so the test decompresses the data itself
    const Image<float> image(createImage());
    image.saveMHA("test_meta_image_compressed.mha", true);

    const std::string data(readDataOfMetaImageFile("test_meta_image_compressed.mha"));
    ASSERT_FALSE(data.empty());

    char* p_decompressed_data(nullptr);
    const int size(gVirtualXRay::inflate(data.data(), int(data.size()), &p_decompressed_data));

    EXPECT_EQ(size, int(NUMBER_OF_BYTES));
    if (size == int(NUMBER_OF_BYTES))
    {
        expectSameData(image, p_decompressed_data, std::size_t(size));
    }

    delete [] p_decompressed_data;
}


//-----------------------------
TEST(TestMetaImage, TwoFiles)
//-----------------------------
{
    const Image<float> image(createImage());
    image.saveMHD("test_meta_image.mhd", false);

    const std::string data(readFile("test_meta_image.raw"));
    expectSameData(image, data.data(), data.size());

    expectSameImage(image, Image<float>("test_meta_image.mhd"));
}
