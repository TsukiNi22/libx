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
##  @file Routine.cpp

File Description:
##  A list of steps written as text, performed one by one
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/eyes/routine/Routine.hpp"

// A word of a line from `index`, false: the line ends there or a comment starts
_nodiscard static bool next_word(std::string_view line, std::size_t& index, std::string& word, const std::size_t number)
{
    // xstyle: ignore-next 1 CPP-AUTO (a lambda has no type to write)
    const auto refuse = [number](const std::string& reason) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser,
            "Routine, line " + std::to_string(number) + ": " + reason);
    };
    // xstyle: ignore-next 1 CPP-AUTO (a lambda has no type to write)
    const auto space = [](const char character) {return character == ' ' || character == '\t' || character == '\r';};

    while (index < line.size() && space(line[index])) index++;
    word.clear();
    if (index >= line.size() || line[index] == '#') return false;
    if (line[index] != '"') {
        while (index < line.size() && !space(line[index])) word += line[index++];
        return true;
    }
    for (index++; index < line.size(); index++) {
        if (line[index] == '"') {
            index++;
            if (index < line.size() && !space(line[index])) refuse("a space is missing after a quote");
            return true;
        }
        if (line[index] != '\\') {
            word += line[index];
            continue;
        }
        if (++index >= line.size()) break;
        switch (line[index]) {
            case 'n': word += '\n'; break;
            case 't': word += '\t'; break;
            case 'r': word += '\r'; break;
            case '"': word += '"'; break;
            case '\\': word += '\\'; break;
            default: refuse("unknown escape");
        }
    }
    refuse("a quote is not closed");
    return false;
}

_nodiscard static std::string written(const std::string& word)
{
    if (!word.empty() && word.find_first_of(" \t\r\n\"\\") == std::string::npos && word.front() != '#') return word;

    std::string result = "\"";

    for (const char character: word) {
        switch (character) {
            case '\n': result += "\\n"; break;
            case '\t': result += "\\t"; break;
            case '\r': result += "\\r"; break;
            case '"': result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            default: result += character;
        }
    }
    return result + "\"";
}

x::eyes::Routine x::eyes::Routine::parse(std::string_view text)
{
    x::eyes::Routine routine;
    std::size_t number = 0;

    for (std::size_t start = 0; start < text.size();) {
        const std::size_t end = std::min(text.find('\n', start), text.size());
        const std::string_view line = text.substr(start, end - start);
        std::size_t index = 0;
        std::string words[4];
        std::size_t count = 0;

        start = end + 1;
        number++;
        while (count < 4 && next_word(line, index, words[count], number)) count++;
        if (count == 0) continue;
        if (count > 3 || words[0].empty()) {
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser,
                "Routine, line " + std::to_string(number) + ": expected a kind, a target and a text");
        }
        routine.steps.push_back({0, words[0], words[1], words[2], ""});
    }
    return routine;
}

std::string x::eyes::Routine::text(void) const
{
    std::string result;

    for (const x::eyes::Step& step: this->steps) {
        result += written(step.kind);
        if (!step.target.empty() || !step.text.empty()) result += " " + written(step.target);
        if (!step.text.empty()) result += " " + written(step.text);
        result += '\n';
    }
    return result;
}

x::eyes::RunResult x::eyes::Routine::run(x::eyes::Actor& actor, const std::function<bool(const x::eyes::Step&)>& allowed) const
{
    x::eyes::RunResult result;

    try {
        for (const x::eyes::Step& step: this->steps) {
            // Nobody to ask is a no
            if (!allowed || !allowed(step)) {
                result.error = "refused";
                return result;
            }
            if (!actor.perform(step)) {
                result.error = actor.error();
                if (result.error.empty()) result.error = "The step \"" + step.kind + "\" failed";
                return result;
            }
            result.performed++;
        }
    } catch (const std::exception& failure) {
        result.error = failure.what();
        return result;
    }
    result.done = true;
    return result;
}
