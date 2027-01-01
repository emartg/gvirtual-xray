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
*               reach the disk byte for byte, in one file (.mha) and in two
*               (.mhd and .raw), plain or compressed, and the files load back
*               unchanged. The data of the test hold many bytes 0x0A, the end
*               of a line, the first byte among them: a file written as text
*               changes them on Windows, and a loader can take the first one
*               for the end of the header. The files can have pixels of another
*               type than the image, and their bytes in the other order. No
*               OpenGL context is needed.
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
#include <bit>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <typeinfo>

#include "gtest/gtest.h"

#ifndef GVXR_EXCEPTION_H
#include "gVirtualXRay/Exception.h"
#endif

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


//------------------------------------------------------------
std::string readHeaderOfMetaImageFile(const char* aFileName)
//------------------------------------------------------------
{
    const std::string content(readFile(aFileName));

    return content.substr(0, content.find("ElementDataFile"));
}


//--------------------------------------------------------------------------
void writeFile(const char* aFileName, const std::string& aContent)
//--------------------------------------------------------------------------
{
    std::ofstream file(aFileName, std::ios::binary);
    file.write(aContent.data(), std::streamsize(aContent.size()));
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


//-------------------------------------------------------------------------
template<typename T> void expectSameImage(const Image<T>& anExpectedImage,
                                          const Image<T>& aLoadedImage)
//-------------------------------------------------------------------------
{
    ASSERT_EQ(aLoadedImage.getWidth(), anExpectedImage.getWidth());
    ASSERT_EQ(aLoadedImage.getHeight(), anExpectedImage.getHeight());
    ASSERT_EQ(aLoadedImage.getDepth(), anExpectedImage.getDepth());

    const std::size_t number_of_pixels(std::size_t(anExpectedImage.getWidth()) * anExpectedImage.getHeight() * anExpectedImage.getDepth());
    EXPECT_EQ(std::memcmp(aLoadedImage.getRawData(), anExpectedImage.getRawData(), number_of_pixels * sizeof(T)), 0);
}


//------------------------------------------------------------
std::string compress(const char* apData, std::size_t aNumberOfBytes)
//------------------------------------------------------------
{
    char* p_compressed_data(nullptr);
    const int size(gVirtualXRay::deflate(apData, int(aNumberOfBytes), &p_compressed_data));
    EXPECT_GT(size, 0);

    const std::string compressed_data(p_compressed_data, size > 0 ? std::size_t(size) : 0);
    delete [] p_compressed_data;

    return compressed_data;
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

    expectSameImage(image, Image<float>("test_meta_image_compressed.mha"));
}


//-----------------------------
TEST(TestMetaImage, TwoFiles)
//-----------------------------
{
    // The first byte of the .raw file is 0x0A, and it belongs to the first pixel
    const Image<float> image(createImage());
    image.saveMHD("test_meta_image.mhd", false);

    const std::string data(readFile("test_meta_image.raw"));
    expectSameData(image, data.data(), data.size());

    expectSameImage(image, Image<float>("test_meta_image.mhd"));

    Image<float> raw_image;
    raw_image.loadRAW("test_meta_image.raw", WIDTH, HEIGHT, NUMBER_OF_SLICES, false, typeid(float).name());
    expectSameImage(image, raw_image);
}


//---------------------------------------
TEST(TestMetaImage, CompressedTwoFiles)
//---------------------------------------
{
    const Image<float> image(createImage());
    image.saveMHD("test_meta_image_compressed.mhd", true);

    EXPECT_LT(readFile("test_meta_image_compressed.raw.gz").size(), NUMBER_OF_BYTES);
    expectSameImage(image, Image<float>("test_meta_image_compressed.mhd"));

    Image<float> raw_image;
    raw_image.loadRAW("test_meta_image_compressed.raw.gz", WIDTH, HEIGHT, NUMBER_OF_SLICES, false, typeid(float).name(), true);
    expectSameImage(image, raw_image);
}


//--------------------------------------------
TEST(TestMetaImage, CompressionThroughSave)
//--------------------------------------------
{
    // save() compresses when it is asked to, with a file name of both types, and only then
    const Image<float> image(createImage());

    image.save("test_meta_image_save_1.mha", false, "", true);
    image.save(std::string("test_meta_image_save_2.mha"), false, std::string(), true);
    image.save(std::string("test_meta_image_save_3.mha"), false, std::string(), false);
    image.save(std::string("test_meta_image_save_4.mha"));

    EXPECT_NE(readHeaderOfMetaImageFile("test_meta_image_save_1.mha").find("CompressedData = True"), std::string::npos);
    EXPECT_EQ(readFile("test_meta_image_save_1.mha"), readFile("test_meta_image_save_2.mha"));
    EXPECT_NE(readHeaderOfMetaImageFile("test_meta_image_save_3.mha").find("CompressedData = False"), std::string::npos);
    EXPECT_EQ(readFile("test_meta_image_save_3.mha"), readFile("test_meta_image_save_4.mha"));

    expectSameImage(image, Image<float>("test_meta_image_save_2.mha"));
    expectSameImage(image, Image<float>("test_meta_image_save_3.mha"));
}


//--------------------------------------------
TEST(TestMetaImage, DataThatDoNotShrink)
//--------------------------------------------
{
    // Noise is a little longer after its compression
    Image<unsigned char> image(256, 128);
    std::mt19937 generator(1);

    for (unsigned int j(0); j < image.getHeight(); ++j)
    {
        for (unsigned int i(0); i < image.getWidth(); ++i)
        {
            image.setPixel(i, j, 0, static_cast<unsigned char>(generator() & 0xFFu));
        }
    }

    image.saveMHA("test_meta_image_noise.mha", true);
    EXPECT_GT(readDataOfMetaImageFile("test_meta_image_noise.mha").size(), std::size_t(256 * 128));
    expectSameImage(image, Image<unsigned char>("test_meta_image_noise.mha"));

    image.saveMHD("test_meta_image_noise.mhd", true);
    expectSameImage(image, Image<unsigned char>("test_meta_image_noise.mhd"));
}


//---------------------------------------
TEST(TestMetaImage, DataThatShrinkALot)
//---------------------------------------
{
    // An image of one value is hundreds of times shorter after its compression
    const Image<float> image(512, 512, 1, 1.0f);

    image.saveMHA("test_meta_image_uniform.mha", true);
    EXPECT_LT(readFile("test_meta_image_uniform.mha").size(), std::size_t(512 * 512 * sizeof(float) / 100));
    expectSameImage(image, Image<float>("test_meta_image_uniform.mha"));

    image.saveMHD("test_meta_image_uniform.mhd", true);
    expectSameImage(image, Image<float>("test_meta_image_uniform.mhd"));
}


//---------------------------------------------
TEST(TestMetaImage, HeadersOfOtherPrograms)
//---------------------------------------------
{
    // Lines that end with 0x0D and 0x0A, and the size of the compressed data
    const Image<float> image(createImage());
    const char* p_data(reinterpret_cast<const char*>(image.getRawData()));
    const std::string compressed_data(compress(p_data, NUMBER_OF_BYTES));
    const std::string header("ObjectType = Image\r\nNDims = 3\r\nDimSize = 64 32 4\r\nElementType = MET_FLOAT\r\n");

    writeFile("test_meta_image_crlf.mha", header + "ElementDataFile = LOCAL\r\n" + std::string(p_data, NUMBER_OF_BYTES));
    expectSameImage(image, Image<float>("test_meta_image_crlf.mha"));

    writeFile("test_meta_image_crlf_compressed.mha", header + "CompressedData = True\r\nCompressedDataSize = "
        + std::to_string(compressed_data.size()) + "\r\nElementDataFile = LOCAL\r\n" + compressed_data);
    expectSameImage(image, Image<float>("test_meta_image_crlf_compressed.mha"));
}


//--------------------------------------------
TEST(TestMetaImage, DamagedCompressedData)
//--------------------------------------------
{
    // An error, and not an image of wrong values
    const Image<float> image(createImage());
    const std::string compressed_data(compress(reinterpret_cast<const char*>(image.getRawData()), NUMBER_OF_BYTES));
    const std::string header("ObjectType = Image\nNDims = 3\nElementType = MET_FLOAT\nCompressedData = True\n");
    const std::string last_line("ElementDataFile = LOCAL\n");

    // The file is cut
    writeFile("test_meta_image_cut.mha", header + "DimSize = 64 32 4\n" + last_line + compressed_data.substr(0, compressed_data.size() / 2));
    EXPECT_THROW(Image<float>("test_meta_image_cut.mha"), Exception);

    // There are no data
    writeFile("test_meta_image_empty.mha", header + "DimSize = 64 32 4\n" + last_line);
    EXPECT_THROW(Image<float>("test_meta_image_empty.mha"), Exception);

    // The data are not compressed
    writeFile("test_meta_image_not_compressed.mha", header + "DimSize = 64 32 4\n" + last_line + std::string(NUMBER_OF_BYTES, 'x'));
    EXPECT_THROW(Image<float>("test_meta_image_not_compressed.mha"), Exception);

    // The image is larger than its data, or smaller
    writeFile("test_meta_image_larger.mha", header + "DimSize = 64 32 5\n" + last_line + compressed_data);
    EXPECT_THROW(Image<float>("test_meta_image_larger.mha"), Exception);
    writeFile("test_meta_image_smaller.mha", header + "DimSize = 64 32 3\n" + last_line + compressed_data);
    EXPECT_THROW(Image<float>("test_meta_image_smaller.mha"), Exception);
}


//-----------------------------------------------------------------------------
template<typename FileType, typename ImageType> void expectConversion(int anOffset)
//-----------------------------------------------------------------------------
{
    // Values that both types can hold, with decimals when the type of the file has them
    Image<FileType> file_image(16, 8, 2);
    Image<ImageType> expected_image(16, 8, 2);
    const double decimals(FileType(0.5) == FileType(0) ? 0.0 : 0.25);

    for (unsigned int i(0); i < 16 * 8 * 2; ++i)
    {
        const FileType value(static_cast<FileType>(int(i % 100) + anOffset + decimals));
        file_image.getRawData()[i] = value;
        expected_image.getRawData()[i] = static_cast<ImageType>(value);
    }

    SCOPED_TRACE(std::string("pixels of type ") + typeid(FileType).name() + " into an image of type " + typeid(ImageType).name());

    file_image.saveMHA("test_meta_image_type.mha", false);
    expectSameImage(expected_image, Image<ImageType>("test_meta_image_type.mha"));

    file_image.saveMHD("test_meta_image_type.mhd", true);
    expectSameImage(expected_image, Image<ImageType>("test_meta_image_type.mhd"));
}


//-------------------------------------------------------------------
template<typename ImageType> void expectConversionFromEveryType()
//-------------------------------------------------------------------
{
    expectConversion<char, ImageType>(0);
    expectConversion<unsigned char, ImageType>(0);
    expectConversion<short, ImageType>(0);
    expectConversion<unsigned short, ImageType>(0);
    expectConversion<int, ImageType>(0);
    expectConversion<unsigned int, ImageType>(0);
    expectConversion<float, ImageType>(0);
    expectConversion<double, ImageType>(0);
}


//---------------------------------------
TEST(TestMetaImage, OtherPixelTypes)
//---------------------------------------
{
    expectConversionFromEveryType<char>();
    expectConversionFromEveryType<unsigned char>();
    expectConversionFromEveryType<short>();
    expectConversionFromEveryType<unsigned short>();
    expectConversionFromEveryType<int>();
    expectConversionFromEveryType<unsigned int>();
    expectConversionFromEveryType<float>();
    expectConversionFromEveryType<double>();

    // Negative values, such as Hounsfield units
    expectConversion<short, float>(-1000);
    expectConversion<int, float>(-1000);
    expectConversion<float, short>(-1000);
    expectConversion<double, float>(-1000);
}


//-------------------------------------------------------------------------------------
template<typename FileType, typename ImageType> void expectBigEndian(const char* aType)
//-------------------------------------------------------------------------------------
{
    Image<ImageType> expected_image(20, 5);
    std::string data;

    for (unsigned int i(0); i < 20 * 5; ++i)
    {
        // Every byte of the value counts
        const FileType value(static_cast<FileType>(1000 + 7 * int(i)) / FileType(FileType(0.5) == FileType(0) ? 1 : 3));
        expected_image.getRawData()[i] = static_cast<ImageType>(value);

        std::string bytes(reinterpret_cast<const char*>(&value), sizeof(FileType));
        if (std::endian::native == std::endian::little)
        {
            std::reverse(bytes.begin(), bytes.end());
        }
        data += bytes;
    }

    SCOPED_TRACE(aType);
    const std::string header(std::string("ObjectType = Image\nNDims = 2\nDimSize = 20 5\nElementType = ") + aType + "\n");

    // The two names of the field, and compressed data
    writeFile("test_meta_image_big_endian_1.mha", header + "ElementByteOrderMSB = True\nElementDataFile = LOCAL\n" + data);
    expectSameImage(expected_image, Image<ImageType>("test_meta_image_big_endian_1.mha"));

    writeFile("test_meta_image_big_endian_2.mha", header + "BinaryDataByteOrderMSB = True\nCompressedData = True\nElementDataFile = LOCAL\n"
        + compress(data.data(), data.size()));
    expectSameImage(expected_image, Image<ImageType>("test_meta_image_big_endian_2.mha"));
}


//--------------------------------
TEST(TestMetaImage, BigEndian)
//--------------------------------
{
    expectBigEndian<short, short>("MET_SHORT");
    expectBigEndian<unsigned short, unsigned short>("MET_USHORT");
    expectBigEndian<int, int>("MET_INT");
    expectBigEndian<float, float>("MET_FLOAT");
    expectBigEndian<double, double>("MET_DOUBLE");

    // With pixels of another type too
    expectBigEndian<short, float>("MET_SHORT");
    expectBigEndian<double, float>("MET_DOUBLE");
}
