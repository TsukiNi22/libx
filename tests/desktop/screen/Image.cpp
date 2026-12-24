/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Image.cpp

File Description:
##  Unit tests of the pictures: files, masks, changes
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/screen/Image.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- Tools ------------------------------- */

// A picture of one color, opaque
static x::desktop::Image filled(const int width, const int height, const std::uint8_t level)
{
    x::desktop::Image image{width, height, std::vector<std::uint8_t>(static_cast<std::size_t>(width) * height * 4, level)};

    for (std::size_t i = 3; i < image.rgba.size(); i += 4)
        image.rgba[i] = 255;
    return image;
}

static int red_at(const x::desktop::Image& image, const int x, const int y)
{
    return image.rgba[(static_cast<std::size_t>(y) * image.width + x) * 4];
}

/* ------------------------------- Files ------------------------------- */

TEST(Image, PngKeepsEveryPixel)
{
    x::desktop::Image image = filled(3, 2, 200);
    image.rgba[0] = 1;

    const std::optional<x::desktop::Image> read = x::desktop::read_png(x::desktop::png(image));

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->width, 3);
    EXPECT_EQ(read->height, 2);
    EXPECT_EQ(read->rgba, image.rgba);
}

TEST(Image, PngScaledDownToItsLargestSide)
{
    const std::optional<x::desktop::Image> read = x::desktop::read_png(x::desktop::png(filled(40, 20, 9), 10));

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->width, 10);
    EXPECT_EQ(read->height, 5);
}

TEST(Image, NothingFromNothing)
{
    EXPECT_EQ(x::desktop::png({}), "");
    EXPECT_EQ(x::desktop::jpeg({}), "");
    EXPECT_FALSE(x::desktop::read_png("").has_value());
    EXPECT_FALSE(x::desktop::read_png("not a picture").has_value());
}

TEST(Image, JpegWhenBuiltWithIt)
{
    const std::string bytes = x::desktop::jpeg(filled(8, 8, 120));

    if (bytes.empty()) GTEST_SKIP() << "built without libjpeg";
    EXPECT_EQ(bytes.substr(0, 2), "\xFF\xD8");
}

/* ------------------------------- Work ------------------------------- */

TEST(Image, MaskPaintsBlackInsideOnly)
{
    const x::desktop::Image image = x::desktop::masked(filled(4, 4, 255), {{1, 1, 2, 2}});

    EXPECT_EQ(red_at(image, 0, 0), 255);
    EXPECT_EQ(red_at(image, 1, 1), 0);
    EXPECT_EQ(red_at(image, 2, 2), 0);
    EXPECT_EQ(red_at(image, 3, 3), 255);
}

TEST(Image, MaskOutOfThePictureIsCut)
{
    const x::desktop::Image image = x::desktop::masked(filled(2, 2, 255), {{-5, -5, 6, 6}, {100, 100, 5, 5}, {0, 0, -1, 4}});

    EXPECT_EQ(red_at(image, 0, 0), 0);
    EXPECT_EQ(red_at(image, 1, 1), 255);
}

TEST(Image, CropKeepsThePartInside)
{
    const x::desktop::Image image = x::desktop::crop(filled(10, 10, 7), {8, 8, 5, 5});

    EXPECT_EQ(image.width, 2);
    EXPECT_EQ(image.height, 2);
    EXPECT_TRUE(x::desktop::crop(filled(10, 10, 7), {20, 20, 5, 5}).empty());
}

TEST(Image, ScaledNeverEnlarges)
{
    EXPECT_EQ(x::desktop::scaled(filled(4, 2, 1), 100).width, 4);
    EXPECT_EQ(x::desktop::scaled(filled(4, 2, 1), 2).height, 1);
}

TEST(Image, DifferenceSaysHowMuchAndWhere)
{
    const x::desktop::Image before = filled(4, 4, 0);
    x::desktop::Image after = before;
    x::desktop::Rect where;

    EXPECT_DOUBLE_EQ(x::desktop::difference(before, after, &where), 0.0);
    EXPECT_EQ(where.width, 0);

    after.rgba[(1 * 4 + 2) * 4] = 9;
    after.rgba[(3 * 4 + 3) * 4] = 9;
    EXPECT_DOUBLE_EQ(x::desktop::difference(before, after, &where), 2.0 / 16.0);
    EXPECT_EQ(where.x, 2);
    EXPECT_EQ(where.y, 1);
    EXPECT_EQ(where.width, 2);
    EXPECT_EQ(where.height, 3);
    EXPECT_DOUBLE_EQ(x::desktop::difference(before, filled(2, 2, 0)), 1.0);
}
