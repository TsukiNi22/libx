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
##  Speech told from the noise around by its energy
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/audio/audio.hpp"
#include <algorithm>
#include <cmath>

//----------------------------------------------------------------//
/* DEFINE */

#define QUIETEST_SPEECH 300.0 // RMS: under it, nothing is speech
#define OVER_NOISE 3.0 // how much louder than the noise
#define HELD_PIECES 25 // of 20 ms: the silences between words
#define NOISE_IN_SPEECH 0.002 // part of the way the noise goes: a lasting sound ends up being noise
#define NOISE_UP 0.05
#define NOISE_DOWN 0.5

//----------------------------------------------------------------//
/* TOOLS */

_hot static double energy(const std::span<const std::int16_t> piece)
{
    double sum = 0;

    for (const std::int16_t sample: piece)
        sum += static_cast<double>(sample) * sample;
    return std::sqrt(sum / static_cast<double>(piece.size()));
}

//----------------------------------------------------------------//
/* FUNCTION */

bool x::desktop::VoiceDetector::feed(std::span<const std::int16_t> piece)
{
    if (piece.empty()) return this->_speaking;

    const double level = energy(piece);
    // The first piece says what the room sounds like, never 0: not said again
    if (this->_noise <= 0) this->_noise = std::max(level, 1.0);

    const bool loud = level > std::max(this->_noise * OVER_NOISE, QUIETEST_SPEECH);
    const double step = loud ? NOISE_IN_SPEECH : (level > this->_noise ? NOISE_UP : NOISE_DOWN);
    this->_noise = std::max(this->_noise + (level - this->_noise) * step, 1.0);

    if (loud) {
        this->_speaking = true;
        this->_quiet = 0;
    } else if (this->_speaking && ++this->_quiet > HELD_PIECES) {
        this->_speaking = false;
    }
    return this->_speaking;
}

void x::desktop::VoiceDetector::reset(void)
{
    this->_noise = 0;
    this->_quiet = 0;
    this->_speaking = false;
}
