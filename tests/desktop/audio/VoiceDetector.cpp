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
##  @file VoiceDetector.cpp

File Description:
##  Unit tests of the detector of speech
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/audio/audio.hpp"
#include <gtest/gtest.h>
#include <vector>

/* ------------------------------- Tools ------------------------------- */

// 20 ms at 16 kHz of a square wave
static std::vector<std::int16_t> piece(const std::int16_t level)
{
    std::vector<std::int16_t> samples(320, level);

    for (std::size_t i = 1; i < samples.size(); i += 2)
        samples[i] = static_cast<std::int16_t>(-level);
    return samples;
}

/* ------------------------------- VoiceDetector ------------------------------- */

TEST(VoiceDetector, SilenceIsNotSpeech)
{
    x::desktop::VoiceDetector detector;

    for (int i = 0; i < 50; i++)
        EXPECT_FALSE(detector.feed(piece(0)));
    EXPECT_FALSE(detector.feed({}));
}

TEST(VoiceDetector, ASteadyNoiseIsNotSpeech)
{
    x::desktop::VoiceDetector detector;

    for (int i = 0; i < 50; i++)
        EXPECT_FALSE(detector.feed(piece(2000)));
}

TEST(VoiceDetector, SpeechHeldHalfASecond)
{
    x::desktop::VoiceDetector detector;

    EXPECT_FALSE(detector.feed(piece(10)));
    EXPECT_TRUE(detector.feed(piece(5000)));
    for (int i = 0; i < 25; i++)
        EXPECT_TRUE(detector.feed(piece(10))) << i;
    EXPECT_FALSE(detector.feed(piece(10)));
}

TEST(VoiceDetector, ResetForgetsTheSpeech)
{
    x::desktop::VoiceDetector detector;

    (void)detector.feed(piece(10));
    (void)detector.feed(piece(5000));
    detector.reset();
    EXPECT_FALSE(detector.feed(piece(10)));
}
