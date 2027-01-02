/*
 * cc_continuity.cpp
 * Implementation of contiunity classes
 */

/*
   Copyright (C) 1995-2011  Garrick Brian Meeker, Richard Michael Powell

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "CalChartContinuity.h"
#include "CalChartContinuityToken.h"
#include "CalChartFileFormat.h"
#include "CalChartTypes.h"
#include "parse.h"
#include <cassert>
#include <nlohmann/json.hpp>
#include <sstream>

// These are the "magic" global variables that are in contgram and contscan.
// The are the data objects used by the lexer and parser of the older calchart syntax.
extern int parsecontinuity();
extern const char* yyinputbuffer;
extern std::vector<std::unique_ptr<CalChart::Cont::Procedure>> ParsedContinuity;

namespace CalChart {

// if any errors happen during parse, a ParseError may be thrown.
std::runtime_error ParseError(std::string const& str, int l, int c)
{
    return std::runtime_error{ std::string("ParseError of ") + str + " at " + std::to_string(l) + ", "
        + std::to_string(c) };
}

std::vector<std::unique_ptr<Cont::Procedure>> ParseContinuity(
    std::string const& s, ParseErrorHandlers const* correction)
{
    ParsedContinuity = std::vector<std::unique_ptr<CalChart::Cont::Procedure>>{};
    std::string thisParse = s;
    while (1) {
        yyinputbuffer = thisParse.c_str();
        // parse out the error
        if (parsecontinuity() == 0) {
            return std::move(ParsedContinuity);
        }
        ParsedContinuity.clear();
        if (correction && correction->mContinuityParseCorrectionHandler) {
            // give the user a chance to correct.
            thisParse = correction->mContinuityParseCorrectionHandler(std::string("Could not parse line ")
                    + std::to_string(yylloc.first_line) + " at " + std::to_string(yylloc.first_column),
                thisParse, yylloc.first_line, yylloc.first_column);
        } else {
            throw ParseError(s, 0, 0);
        }
    }
}

std::vector<std::unique_ptr<Cont::Procedure>> Deserialize(Reader reader)
{
    auto result = std::vector<std::unique_ptr<Cont::Procedure>>{};

    while (reader.size() > 0) {
        auto [next_result, new_reader] = Cont::DeserializeProcedure(reader);
        result.push_back(std::move(next_result));
        reader = new_reader;
    }
    if (reader.size() != 0) {
        throw std::runtime_error("Error, did not parse all the data correctly");
    }
    return result;
}

Continuity::Continuity(std::string const& s, ParseErrorHandlers const* correction)
    : m_parsedContinuity(ParseContinuity(s, correction))
    , m_legacyText(s)
{
}

Continuity::~Continuity() = default;

Continuity::Continuity(Continuity const& other)
    : m_legacyText(other.m_legacyText)
{
    for (auto&& i : other.m_parsedContinuity) {
        m_parsedContinuity.emplace_back(i->clone());
    }
}

Continuity::Continuity(std::vector<std::unique_ptr<Cont::Procedure>> from_cont)
    : m_parsedContinuity(std::move(from_cont))
{
}

Continuity::Continuity(Reader reader)
    : m_parsedContinuity(Deserialize(reader))
{
}

Continuity::Continuity(nlohmann::json const& json)
{
    try {
        if (!json.is_object()) {
            throw std::runtime_error("bad Continuity JSON: root must be an object");
        }

        auto const& procedures = json.at("procedures");
        if (!procedures.is_array()) {
            throw std::runtime_error("bad Continuity JSON: procedures must be an array");
        }

        for (auto const& procedureJSON : procedures) {
            m_parsedContinuity.push_back(Cont::Procedure::FromJSON(procedureJSON));
        }

        if (json.contains("legacy_text")) {
            m_legacyText = json.at("legacy_text").get<std::string>();
        }
    } catch (nlohmann::json::exception const& e) {
        throw std::runtime_error(std::string("bad Continuity JSON: ") + e.what());
    }
}

Continuity& Continuity::operator=(Continuity const& other)
{
    Continuity copy(other);
    swap(*this, copy);
    return *this;
}

Continuity::Continuity(Continuity&&) noexcept = default;
Continuity& Continuity::operator=(Continuity&&) noexcept = default;

bool operator==(Continuity const& lhs, Continuity const& rhs)
{
    return std::equal(lhs.m_parsedContinuity.begin(), lhs.m_parsedContinuity.end(), rhs.m_parsedContinuity.begin(),
        rhs.m_parsedContinuity.end(), [](auto&& a, auto&& b) { return *a == *b; });
}

auto Continuity::Serialize() const -> std::vector<std::byte>
{
    std::vector<std::byte> result;
    for (auto&& i : m_parsedContinuity) {
        Parser::Append(result, i->Serialize());
    }
    return result;
}

auto Continuity::toJSON() const -> nlohmann::json
{
    auto procedures = nlohmann::json::array();
    for (auto const& procedure : m_parsedContinuity) {
        procedures.push_back(procedure->toJSON());
    }

    auto result = nlohmann::json{
        { "procedures", procedures },
    };
    if (!m_legacyText.empty()) {
        result["legacy_text"] = m_legacyText;
    }
    return result;
}

}
