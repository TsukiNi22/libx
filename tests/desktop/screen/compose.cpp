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
##  @file compose.cpp

File Description:
##  Unit tests of the masked screen over a camera of the test
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/screen/camera.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- Tools ------------------------------- */

// White pictures of two monitors side by side, what was asked is kept
class TestCamera final: public x::desktop::ICamera {
    public:
        x::desktop::Rect asked;
        int narrower = 0; // pixels missing to the next pictures

        std::vector<x::desktop::Monitor> monitors(void) override {return {{"left", {0, 0, 4, 4}, 1.0, true}, {"right", {4, 0, 4, 2}, 1.0, false}};};
        std::string name(void) const override                    {return "test";};

        std::optional<x::desktop::Image> capture(const x::desktop::Rect& area, std::string& error) override
        {
            (void)error;
            this->asked = area;
            x::desktop::Image image = x::desktop::black_image(area.width - this->narrower, area.height);
            for (std::uint8_t& byte: image.rgba)
                byte = 255;
            return image;
        };

        std::optional<x::desktop::Rect> frameOf(const std::uint64_t id, std::string& error) override
        {
            if (id == 1) return x::desktop::Rect{2, 1, 2, 2};
            error = "no such window";
            return std::nullopt;
        };
};

static int red_at(const x::desktop::Image& image, const int x, const int y)
{
    return image.rgba[(static_cast<std::size_t>(y) * image.width + x) * 4];
}

/* ------------------------------- MaskedScreen ------------------------------- */

TEST(MaskedScreen, EmptyAreaIsEveryMonitor)
{
    std::unique_ptr<TestCamera> camera = std::make_unique<TestCamera>();
    TestCamera* seen = camera.get();
    const std::unique_ptr<x::desktop::IScreen> screen = x::desktop::create_masked_screen(std::move(camera), {});

    ASSERT_TRUE(screen->grab({}).has_value());
    EXPECT_EQ(seen->asked.width, 8);
    EXPECT_EQ(seen->asked.height, 4);
    EXPECT_EQ(screen->name(), "test");
}

TEST(MaskedScreen, MasksAreOfTheDesktopNotOfTheArea)
{
    const std::unique_ptr<x::desktop::IScreen> screen = x::desktop::create_masked_screen(std::make_unique<TestCamera>(),
        [](void) {return std::vector<x::desktop::Rect>{{3, 1, 1, 1}};});
    const std::optional<x::desktop::Image> image = screen->grab({2, 0, 3, 3});

    ASSERT_TRUE(image.has_value());
    EXPECT_EQ(red_at(*image, 1, 1), 0);
    EXPECT_EQ(red_at(*image, 0, 0), 255);
    EXPECT_EQ(red_at(*image, 2, 2), 255);
}

TEST(MaskedScreen, WhatMovedDuringThePictureStaysHidden)
{
    int calls = 0;
    const std::unique_ptr<x::desktop::IScreen> screen = x::desktop::create_masked_screen(std::make_unique<TestCamera>(),
        [&calls](void) {return std::vector<x::desktop::Rect>{{calls++, 0, 1, 1}};});
    const std::optional<x::desktop::Image> image = screen->grab({0, 0, 4, 1});

    ASSERT_TRUE(image.has_value());
    EXPECT_EQ(red_at(*image, 0, 0), 0);
    EXPECT_EQ(red_at(*image, 1, 0), 0);
    EXPECT_EQ(red_at(*image, 2, 0), 255);
}

TEST(MaskedScreen, PictureOfAWindowIsMaskedToo)
{
    const std::unique_ptr<x::desktop::IScreen> screen = x::desktop::create_masked_screen(std::make_unique<TestCamera>(),
        [](void) {return std::vector<x::desktop::Rect>{{2, 1, 1, 1}};});
    const std::optional<x::desktop::Image> image = screen->grabWindow(1);

    ASSERT_TRUE(image.has_value());
    EXPECT_EQ(image->width, 2);
    EXPECT_EQ(red_at(*image, 0, 0), 0);
    EXPECT_EQ(red_at(*image, 1, 1), 255);
    EXPECT_FALSE(screen->grabWindow(2).has_value());
    EXPECT_EQ(screen->error(), "no such window");
}

TEST(MaskedScreen, PictureOfAnotherSizeDoesNotGoOut)
{
    std::unique_ptr<TestCamera> camera = std::make_unique<TestCamera>();
    camera->narrower = 1;
    const std::unique_ptr<x::desktop::IScreen> screen = x::desktop::create_masked_screen(std::move(camera), {});

    EXPECT_FALSE(screen->grab({0, 0, 4, 4}).has_value());
    EXPECT_NE(screen->error(), "");
}

/* ------------------------------- Areas and files ------------------------------- */

TEST(Compose, Intersection)
{
    const x::desktop::Rect part = x::desktop::intersection({0, 0, 10, 10}, {5, 8, 10, 10});

    EXPECT_EQ(part.x, 5);
    EXPECT_EQ(part.y, 8);
    EXPECT_EQ(part.width, 5);
    EXPECT_EQ(part.height, 2);
    EXPECT_EQ(x::desktop::intersection({0, 0, 1, 1}, {1, 0, 1, 1}).width, 0);
}

TEST(Compose, BoundsHoldEveryMonitor)
{
    const x::desktop::Rect all = x::desktop::bounds({{"a", {-10, 0, 10, 10}, 1.0, false}, {"b", {0, 5, 20, 10}, 1.0, true}});

    EXPECT_EQ(all.x, -10);
    EXPECT_EQ(all.width, 30);
    EXPECT_EQ(all.height, 15);
    EXPECT_EQ(x::desktop::bounds({}).width, 0);
}

TEST(Compose, PasteCutsWhatIsOutside)
{
    x::desktop::Image canvas = x::desktop::black_image(2, 2);
    x::desktop::Image part = x::desktop::black_image(2, 2);
    for (std::uint8_t& byte: part.rgba)
        byte = 255;

    x::desktop::paste_image(canvas, part, {1, 1, 2, 2});
    EXPECT_EQ(red_at(canvas, 0, 0), 0);
    EXPECT_EQ(red_at(canvas, 1, 1), 255);
}

TEST(Compose, ReadPpm)
{
    const std::optional<x::desktop::Image> image = x::desktop::read_ppm(std::string("P6\n# grim\n2 1\n255\n") + "abcdef");

    ASSERT_TRUE(image.has_value());
    EXPECT_EQ(image->width, 2);
    EXPECT_EQ(red_at(*image, 1, 0), 'd');
    EXPECT_EQ(image->rgba[3], 255);
}

TEST(Compose, ReadPpmRefusesWhatIsNotWhole)
{
    EXPECT_FALSE(x::desktop::read_ppm("").has_value());
    EXPECT_FALSE(x::desktop::read_ppm("P5 1 1 255 a").has_value());
    EXPECT_FALSE(x::desktop::read_ppm("P6 2 2 255 abc").has_value());
    EXPECT_FALSE(x::desktop::read_ppm("P6 999999 999999 255 ").has_value());
}
