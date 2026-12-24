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
##  @file ocr.cpp

File Description:
##  Text read from a picture by the tesseract of the computer
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/security/crypto/random.hpp"
#include "x/app/process/Command.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/paths/files.hpp"
#include "x/eyes/ocr.hpp"
#include "x/app/text.hpp"
#include <system_error>
#include <algorithm>
#include <charconv>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EYES_READ_TIME std::chrono::milliseconds(60000)
#define X_EYES_READ_LIMIT (4U * 1024U * 1024U)

// What tesseract prints of the picture, `format` "" (the text) or "tsv" (words and their places)
_nodiscard static std::optional<std::string> tesseract(const x::desktop::Image& image, const std::string& format)
{
    const std::optional<std::filesystem::path> program = x::app::find_program("tesseract");

    if (!program || image.empty()) return std::nullopt;

    std::error_code code;
    std::optional<std::string> output;

    try {
        // The picture may show private things: a folder of its own, removed at once
        const std::filesystem::path folder = std::filesystem::temp_directory_path() / ("x-eyes-ocr-" + x::security::random_id());

        x::app::make_private_folder(folder, x::app::Links::Refused);
        try {
            const std::filesystem::path file = folder / "area.png";
            std::vector<std::string> arguments = {file.string(), "stdout"};
            x::app::CommandOptions options;

            x::app::write_file(file, x::desktop::png(image));
            if (!format.empty()) arguments.push_back(format);
            options.timeout = X_EYES_READ_TIME;
            options.limit = X_EYES_READ_LIMIT;
            options.errors = x::app::ErrorOutput::Dropped;

            const x::app::CommandResult result = x::app::run_command(program->string(), arguments, options);

            if (result.code == 0 && !result.timedOut && !result.truncated) output = result.output;
        } catch (const utils::exception::IException&) {
            output = std::nullopt;
        }
        std::filesystem::remove_all(folder, code);
    } catch (const utils::exception::IException&) {
        return std::nullopt;
    } catch (const std::filesystem::filesystem_error&) {
        return std::nullopt;
    }
    return output;
}

_nodiscard static int number_of(std::string_view text)
{
    int value = 0;

    static_cast<void>(std::from_chars(text.data(), text.data() + text.size(), value));
    return value;
}

std::optional<std::string> x::eyes::read_area(const x::desktop::Image& image)
{
    const std::optional<std::string> output = tesseract(image, "");

    if (!output) return std::nullopt;
    return std::string{x::app::trim(*output)};
}

std::optional<x::desktop::Rect> x::eyes::find_text(const x::desktop::Image& image, std::string_view words)
{
    struct Word {
        std::string line; // block, paragraph and line of it
        std::string text;
        x::desktop::Rect frame;
    };

    const std::string lowered = x::app::lower(words);
    std::vector<std::string_view> wanted = x::app::split(lowered, ' ', false);

    if (wanted.empty()) return std::nullopt;

    const std::optional<std::string> output = tesseract(image, "tsv");

    if (!output) return std::nullopt;

    std::vector<Word> read;

    // level page block paragraph line word left top width height confidence text
    for (const std::string_view row: x::app::split(*output, '\n', false)) {
        const std::vector<std::string_view> columns = x::app::split(row, '\t', true);

        if (columns.size() < 12 || columns[0] != "5") continue;
        read.push_back({std::string{columns[2]} + "." + std::string{columns[3]} + "." + std::string{columns[4]}, x::app::lower(x::app::trim(columns[11])),
            {number_of(columns[6]), number_of(columns[7]), number_of(columns[8]), number_of(columns[9])}});
    }

    // Words one after the other on a line, the first and the last maybe held in a longer one (punctuation)
    for (std::size_t start = 0; start + wanted.size() <= read.size(); start++) {
        bool same = true;
        int left = read[start].frame.x;
        int top = read[start].frame.y;
        int right = left;
        int bottom = top;

        for (std::size_t i = 0; same && i < wanted.size(); i++) {
            const Word& word = read[start + i];

            same = word.line == read[start].line && word.text.find(wanted[i]) != std::string::npos;
            left = std::min(left, word.frame.x);
            top = std::min(top, word.frame.y);
            right = std::max(right, word.frame.x + word.frame.width);
            bottom = std::max(bottom, word.frame.y + word.frame.height);
        }
        if (same) return x::desktop::Rect{left, top, right - left, bottom - top};
    }
    return std::nullopt;
}
