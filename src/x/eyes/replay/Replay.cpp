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
##  @file Replay.cpp

File Description:
##  The steps of an agent and their pictures, kept in a private folder
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/security/crypto/random.hpp"
#include "x/app/settings/Document.hpp"
#include "x/eyes/replay/Replay.hpp"
#include "x/app/paths/files.hpp"
#include <system_error>
#include <algorithm>
#include <fstream>
#include <chrono>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EYES_STEPS "steps.jsonl"
#define X_EYES_DAY (24LL * 60 * 60 * 1000) // in milliseconds

_nodiscard static std::int64_t now(void)
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

// When the picture was taken, from its name "<milliseconds>-<random>.png"; nullopt: not one of a replay
_nodiscard static std::optional<std::int64_t> picture_time(const std::filesystem::path& file)
{
    const std::string name = file.filename().string();
    const std::size_t dash = name.find('-');

    if (file.extension() != ".png" || dash == std::string::npos || dash == 0 || dash > 18) return std::nullopt;
    if (name.substr(0, dash).find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
    if (name.substr(dash + 1, name.size() - dash - 5).find_first_not_of("0123456789abcdef") != std::string::npos) return std::nullopt;
    return std::stoll(name.substr(0, dash));
}

void x::eyes::Replay::add(x::eyes::Step step, const x::desktop::Image* image)
{
    if (step.at == 0) step.at = now();
    x::app::make_private_folder(this->_folder);
    if (image != nullptr && !image->empty()) {
        step.image = std::to_string(step.at) + "-" + x::security::random_id(4) + ".png";
        x::app::write_file(this->_folder / step.image, x::desktop::png(*image));
    }

    const x::app::Value line = {{"at", step.at}, {"kind", step.kind}, {"target", step.target}, {"text", step.text}, {"image", step.image}};
    const std::filesystem::path file = this->_folder / X_EYES_STEPS;
    std::error_code code;
    const bool fresh = !std::filesystem::exists(file, code);
    std::ofstream stream{file, std::ios::binary | std::ios::app};

    if (stream && fresh) {
        std::filesystem::permissions(file, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write, code);
    }
    stream << line.dump(-1, ' ', false, x::app::Value::error_handler_t::replace) << '\n';
    stream.flush();
    if (!stream) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "The step cannot be written in " + file.string());
}

std::vector<x::eyes::Step> x::eyes::Replay::steps(void) const
{
    std::ifstream stream{this->_folder / X_EYES_STEPS, std::ios::binary};
    std::vector<x::eyes::Step> result;
    std::string line;

    while (std::getline(stream, line)) {
        const x::app::Value value = x::app::Value::parse(line, nullptr, false);

        // A line cut by a stop is left out
        if (!value.is_object()) continue;
        try {
            x::eyes::Step step{value.value("at", std::int64_t{0}), value.value("kind", ""), value.value("target", ""),
                value.value("text", ""), value.value("image", "")};
            std::error_code code;

            // Trimmed since
            if (!step.image.empty() && !std::filesystem::exists(this->_folder / step.image, code)) step.image.clear();
            result.push_back(std::move(step));
        } catch (const std::exception&) {
            continue;
        }
    }
    return result;
}

void x::eyes::Replay::trim(const std::filesystem::path& folder, const int days, const std::uint64_t bytes)
{
    struct Picture {
        std::int64_t at;
        std::uint64_t size;
        std::filesystem::path file;
    };

    std::error_code code;
    std::vector<Picture> pictures;
    std::uint64_t total = 0;
    const std::int64_t oldest = now() - static_cast<std::int64_t>(std::max(days, 0)) * X_EYES_DAY;

    // Only what a replay wrote is counted and removed, links are not followed
    for (std::filesystem::recursive_directory_iterator entry{folder, std::filesystem::directory_options::skip_permission_denied, code};
        !code && entry != std::filesystem::recursive_directory_iterator{}; entry.increment(code)) {
        std::error_code failure;

        if (entry->is_symlink(failure) || !entry->is_regular_file(failure)) continue;

        const std::uint64_t size = entry->file_size(failure);
        const std::optional<std::int64_t> at = picture_time(entry->path());

        if (failure || (!at && entry->path().filename() != X_EYES_STEPS)) continue;
        total += size;
        if (at) pictures.push_back({*at, size, entry->path()});
    }
    std::sort(pictures.begin(), pictures.end(), [](const Picture& left, const Picture& right) {return left.at < right.at;});
    for (const Picture& picture: pictures) {
        if (picture.at >= oldest && total <= bytes) break;
        if (std::filesystem::remove(picture.file, code)) total -= std::min(total, picture.size);
    }
}

x::eyes::Replay::Replay(std::filesystem::path folder): _folder{std::move(folder)}
{
    /* Nothing */
}
