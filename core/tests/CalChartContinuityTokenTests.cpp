#include "CalChartAnimationCommand.h"
#include "CalChartAnimationCompile.h"
#include "CalChartContinuity.h"
#include "CalChartContinuityToken.h"
#include "CalChartFileFormat.h"
#include "CalChartPoint.h"
#include "CalChartSheet.h"
#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <limits>
#include <nlohmann/json.hpp>

using namespace CalChart;

namespace {
auto WithoutTokenLocations(nlohmann::json value) -> nlohmann::json
{
    if (value.is_object()) {
        value.erase("line");
        value.erase("col");
        for (auto& child : value.items()) {
            child.value() = WithoutTokenLocations(child.value());
        }
    } else if (value.is_array()) {
        for (auto& child : value) {
            child = WithoutTokenLocations(child);
        }
    }
    return value;
}
}

TEST_CASE("Continuity grammar serialization round trips", "[continuity][contgram]")
{
    auto const inputs = std::vector<std::string>{
        "A = (1 + 2) * (3 - 4) / -5",
        "BLAM",
        "CLOSERM OPP(DIR(NP))",
        "STANDANDPLAY (2 + 2) E",
        "CLOSE 4 N",
        "COUNTERMARCH P SP 8 N E 16",
        "DMCM R 1 NP REM",
        "DMCM R 16777216 NP 1",
        "DMHS P",
        "EVEN HS NP",
        "EWNS SP",
        "FOUNTAIN NE E NP",
        "FOUNTAIN NE E 2 1 R 2",
        "FM 8 DOF",
        "FMTO NP",
        "GRID 4",
        "HSCM R 1 R 2 40",
        "HSDM NP",
        "MAGIC P",
        "MARCH 1 8 N",
        "MARCH 1 8 N DOH",
        "MT STEP(2 4 R 1) OPP(DIR(NP))",
        "MTRM EITHER(N S SP)",
        "NSEW NP",
        "ROTATE DISTFROM(P R 2) DIST(SP) R 1",
        "B = DIRFROM(SP NP)",
        "C = A + B",
        "D = X + Y + Z",
        "Z = NW + W + SW + S + SE + HS + MM + SH + JS + GV + M + DM",
        "MT 1 (-2)",
        "MT 1 (2 - (3 - 4))",
    };

    for (auto const& input : inputs) {
        INFO(input);
        auto const original = Continuity(input);
        REQUIRE(original.GetParsedContinuity().size() == 1);
        auto const& procedure = original.GetParsedContinuity().front();
        auto const output = procedure->ToContGram();
        INFO(output);
        auto const roundTrip = Continuity(output);
        REQUIRE(roundTrip.GetParsedContinuity().size() == 1);
        CHECK(WithoutTokenLocations(roundTrip.GetParsedContinuity().front()->toJSON())
            == WithoutTokenLocations(procedure->toJSON()));
    }
}

TEST_CASE("Continuity grammar serializes finite float literals without loss", "[continuity][contgram]")
{
    for (auto const value :
        { 0.0f, 0.1f, 16777216.0f, std::numeric_limits<float>::max(), std::numeric_limits<float>::denorm_min() }) {
        INFO(value);
        auto const procedure
            = Cont::ProcMT(std::make_unique<Cont::ValueFloat>(value), std::make_unique<Cont::ValueDefined>(Cont::CC_N));
        auto const text = procedure.ToContGram();
        INFO(text);
        auto const roundTrip = Continuity(text);
        REQUIRE(roundTrip.GetParsedContinuity().size() == 1);
        CHECK(WithoutTokenLocations(roundTrip.GetParsedContinuity().front()->toJSON())
            == WithoutTokenLocations(procedure.toJSON()));
    }
}

TEST_CASE("Close and stand-and-play grammar syntax", "[continuity][contgram]")
{
    auto const continuity = Continuity("CLOSE 2 W\nstandandplay 4 N\ncloserm E\nA = 1");
    auto const& procedures = continuity.GetParsedContinuity();
    REQUIRE(procedures.size() == 4);
    CHECK(procedures[0]->toJSON().at("type") == "ProcMT");
    CHECK(procedures[1]->toJSON().at("type") == "ProcStandAndPlay");
    CHECK(procedures[2]->toJSON().at("type") == "ProcClose");
    CHECK(procedures[3]->toJSON().at("type") == "ProcSet");
    CHECK(procedures[1]->ToContGram() == "STANDANDPLAY 4.0 N");
    CHECK(procedures[2]->ToContGram() == "CLOSERM E");
    CHECK_THROWS_AS(Continuity("CLOSERM"), std::runtime_error);
    CHECK_THROWS_AS(Continuity("STANDANDPLAY 4"), std::runtime_error);
}

TEST_CASE("Continuity grammar rejects unrepresentable tokens", "[continuity][contgram]")
{
    CHECK_THROWS_AS(Cont::PointUnset().ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ValueUnset().ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ValueVarUnset().ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ProcUnset().ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ProcClose().ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ProcStandAndPlay().ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ValueFloat(-1.0f).ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ValueFloat(-0.0f).ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ValueFloat(std::numeric_limits<float>::infinity()).ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ValueFloat(std::numeric_limits<float>::quiet_NaN()).ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::RefPoint(16777217).ToContGram(), std::runtime_error);
    CHECK_THROWS_AS(Cont::ProcFM().ToContGram(), std::runtime_error);

    auto const assignment
        = Cont::ProcSet(std::make_unique<Cont::ValueVar>(Cont::Variable::DOF), std::make_unique<Cont::ValueFloat>(1));
    CHECK_THROWS_AS(assignment.ToContGram(), std::runtime_error);

    auto const fountain = Cont::ProcFountain(std::make_unique<Cont::ValueDefined>(Cont::CC_N),
        std::make_unique<Cont::ValueDefined>(Cont::CC_E), std::make_unique<Cont::ValueFloat>(1), nullptr,
        std::make_unique<Cont::Point>());
    CHECK_THROWS_AS(fountain.ToContGram(), std::runtime_error);
}

// this will just run things through the serializer
template <typename T> auto serializeDeserialize(T const& cont)
{
    auto result = cont.Serialize();
    auto uut2 = T{};
    uut2.Deserialize(Reader{ { result.data(), result.size() } });
    return uut2;
}

template <typename Sheets, typename Conts> auto GetCompiledResults(Sheets const& sheets, Conts const& proc)
{
    Animate::Variables vars{};
    auto animationData = Animate::AnimationData{ 0, sheets.begin()->GetMarcher(0),
        (sheets.begin() + 1)->GetMarcher(0).GetPos(), sheets.begin()->GetBeats(), true };

    return Animate::CreateCompileResult(animationData, &proc, vars);
}

auto CreateSheetsForTest(Coord begin, Coord end, int beats)
{
    auto sheets = std::vector<Sheet>{};
    auto sheet = Sheet(1);
    sheet.SetBeats(beats);
    sheet.SetPosition({ Int2CoordUnits(begin.x), Int2CoordUnits(begin.y) }, 0);
    sheets.push_back(sheet);
    sheet.SetPosition({ Int2CoordUnits(end.x), Int2CoordUnits(end.y) }, 0);
    sheets.push_back(sheet);
    return sheets;
}

auto CreateSheetsForTest(Coord begin, Coord ref1, Coord ref2, Coord end, int beats)
{
    auto sheets = CreateSheetsForTest(begin, end, beats);
    sheets.at(0).SetRefPosition({ Int2CoordUnits(ref1.x), Int2CoordUnits(ref1.y) }, 0, 0);
    sheets.at(0).SetRefPosition({ Int2CoordUnits(ref2.x), Int2CoordUnits(ref2.y) }, 0, 1);
    return sheets;
}

template <typename T> auto Compare(T const& test, T const& gold)
{
    auto whereMiss
        = std::mismatch(test.begin(), test.end(), gold.begin(), gold.end(), [](auto&& a, auto&& b) { return a == b; });
    return (whereMiss.first == test.end()) && (whereMiss.second == gold.end());
}

TEST_CASE("Close and stand-and-play compile from continuity text", "[continuity][contgram]")
{
    auto const sheets = CreateSheetsForTest({ 0, 0 }, { 0, 0 }, 10);
    auto const continuity = Continuity("CLOSE 2 W\nSTANDANDPLAY 4 N\nCLOSERM E");
    auto const [commands, errors] = GetCompiledResults(sheets, continuity);
    auto const expected = std::vector<Animate::Command>{
        Animate::CommandStill{ { 0, 0 }, 2, Animate::CommandStill::Style::MarkTime, Degree{ 90 } },
        Animate::CommandStill{ { 0, 0 }, 4, Animate::CommandStill::Style::StandAndPlay, Degree{ 0 } },
        Animate::CommandStill{ { 0, 0 }, 4, Animate::CommandStill::Style::Close, Degree{ 270 } },
    };
    CHECK(errors.empty());
    CHECK(Compare(commands, expected));
}

TEST_CASE("Fountain", "CalChartContinuityToken")
{
    auto uut = std::make_unique<Cont::ProcFountain>(std::make_unique<Cont::ValueDefined>(Cont::DefinedValue::CC_NE),
        std::make_unique<Cont::ValueDefined>(Cont::DefinedValue::CC_E), std::make_unique<Cont::ValueFloat>(2),
        std::make_unique<Cont::ValueFloat>(1), std::make_unique<Cont::NextPoint>());

    CHECK(*uut == serializeDeserialize(*uut));
    CHECK(*uut == *uut);
    CHECK(uut->ToString()
        == "[CT][CPr]Procedure: [CPrF]Fountain step, first going [CT][CV]Value:[CVC]Defined:NE then "
           "[CT][CV]Value:[CVC]Defined:E, first at [CT][CV]Value:[CVF]2, then at [CT][CV]Value:[CVF]1ending at "
           "[CT][CP]Point:[CNP]Next Point");

    // now move things into a vector so we can work with it
    auto procs = std::vector<std::unique_ptr<Cont::Procedure>>{};
    procs.push_back(std::move(uut));
    auto sheets = CreateSheetsForTest({ 0, 0 }, { 8, 16 }, 14);
    auto continuity = Continuity(std::move(procs));
    auto [compiledResults, errors] = GetCompiledResults(sheets, continuity);

    auto goldCompile = std::vector<Animate::Command>{
        Animate::CommandMove{ Coord{ 0, 0 }, 6, Coord{ 128, 128 } },
        Animate::CommandMove{ Coord{ 128, 128 }, 8, Coord{ 0, 128 } },
    };
    CHECK(Compare(compiledResults, goldCompile));
}

TEST_CASE("Fountain with nulls", "CalChartContinuityToken")
{
    auto uut = std::make_unique<Cont::ProcFountain>(std::make_unique<Cont::ValueDefined>(Cont::DefinedValue::CC_NE),
        std::make_unique<Cont::ValueDefined>(Cont::DefinedValue::CC_E), nullptr, nullptr,
        std::make_unique<Cont::NextPoint>());

    CHECK(*uut == serializeDeserialize(*uut));
    CHECK(*uut == *uut);
    CHECK(uut->ToString()
        == "[CT][CPr]Procedure: [CPrF]Fountain step, first going [CT][CV]Value:[CVC]Defined:NE then "
           "[CT][CV]Value:[CVC]Defined:Eending at [CT][CP]Point:[CNP]Next Point");

    // now move things into a vector so we can work with it
    auto procs = std::vector<std::unique_ptr<Cont::Procedure>>{};
    procs.push_back(std::move(uut));
    auto sheets = CreateSheetsForTest({ 0, 0 }, { 8, 16 }, 16);
    auto continuity = Continuity(std::move(procs));
    auto [compiledResults, errors] = GetCompiledResults(sheets, continuity);

    auto goldCompile = std::vector<Animate::Command>{
        Animate::CommandMove{ Coord{ 0, 0 }, 8, Coord{ 128, 128 } },
        Animate::CommandMove{ Coord{ 128, 128 }, 8, Coord{ 0, 128 } },
    };

    CHECK(Compare(compiledResults, goldCompile));
}

TEST_CASE("HSCM", "CalChartContinuityToken")
{
    auto uut = std::make_unique<Cont::ProcHSCM>(std::make_unique<Cont::RefPoint>(1),
        std::make_unique<Cont::RefPoint>(2), std::make_unique<Cont::ValueFloat>(40));

    CHECK(*uut == serializeDeserialize(*uut));
    CHECK(*uut == *uut);
    CHECK(uut->ToString()
        == "[CT][CPr]Procedure: [CPrHCM]High Step CounterMarch starting at [CT][CP]Point:[CRP]Ref Point 1 passing "
           "through [CT][CP]Point:[CRP]Ref Point 2 for number beats[CT][CV]Value:[CVF]40");

    // now move things into a vector so we can work with it
    auto procs = std::vector<std::unique_ptr<Cont::Procedure>>{};
    procs.push_back(std::move(uut));
    auto sheets = CreateSheetsForTest({ 0, 0 }, { -8, 0 }, { 8, -2 }, { 0, 0 }, 40);
    auto continuity = Continuity(std::move(procs));
    auto [compiledResults, errors] = GetCompiledResults(sheets, continuity);

    auto goldCompile = std::vector<Animate::Command>{
        Animate::CommandMove{ Coord{ 0, 0 }, 9, Coord{ -16 * 9, 0 } },
        Animate::CommandMove{ Coord{ -144, 0 }, 2, Coord{ 0, -16 * 2 } },
        Animate::CommandMove{ Coord{ -144, -32 }, 18, Coord{ 16 * 18, 0 } },
        Animate::CommandMove{ Coord{ 144, -32 }, 2, Coord{ 0, 16 * 2 } },
        Animate::CommandMove{ Coord{ 144, 0 }, 9, Coord{ -16 * 9, 0 } },
    };
    CHECK(Compare(compiledResults, goldCompile));
}

TEST_CASE("DMCM", "CalChartContinuityToken")
{
    auto uut = std::make_unique<Cont::ProcDMCM>(std::make_unique<Cont::RefPoint>(1),
        std::make_unique<Cont::RefPoint>(2), std::make_unique<Cont::ValueFloat>(40));

    CHECK(*uut == serializeDeserialize(*uut));
    CHECK(*uut == *uut);
    CHECK(uut->ToString()
        == "[CT][CPr]Procedure: [CPrDC]Diagonal march CounterMarch starting at [CT][CP]Point:[CRP]Ref Point 1 passing "
           "through [CT][CP]Point:[CRP]Ref Point 2 for number beats[CT][CV]Value:[CVF]40");

    // now move things into a vector so we can work with it
    auto procs = std::vector<std::unique_ptr<Cont::Procedure>>{};
    procs.push_back(std::move(uut));
    auto sheets = CreateSheetsForTest({ 0, 0 }, { -8, 8 }, { 8, -10 }, { 0, 0 }, 40);
    auto continuity = Continuity(std::move(procs));
    auto [compiledResults, errors] = GetCompiledResults(sheets, continuity);

    auto goldCompile = std::vector<Animate::Command>{
        Animate::CommandMove{ Coord{ 0, 0 }, 9, Coord{ -16 * 9, 16 * 9 } },
        Animate::CommandMove{ Coord{ -144, 144 }, 2, Coord{ 0, -16 * 2 } },
        Animate::CommandMove{ Coord{ -144, 112 }, 18, Coord{ 16 * 18, -16 * 18 } },
        Animate::CommandMove{ Coord{ 144, -176 }, 2, Coord{ 0, 16 * 2 } },
        Animate::CommandMove{ Coord{ 144, -144 }, 9, Coord{ -16 * 9, 16 * 9 } },
    };
    CHECK(Compare(compiledResults, goldCompile));
}

TEST_CASE("MTROTATE", "CalChartContinuityToken")
{
    auto procs = std::vector<std::unique_ptr<Cont::Procedure>>{};
    auto uut = std::make_unique<Cont::ProcMT>(
        std::make_unique<Cont::FuncStep>(std::make_unique<Cont::ValueFloat>(2), std::make_unique<Cont::ValueFloat>(4),
            std::make_unique<Cont::RefPoint>(1)),
        std::make_unique<Cont::ValueDefined>(Cont::CC_W));

    CHECK(*uut == serializeDeserialize(*uut));
    CHECK(*uut == *uut);
    CHECK(uut->ToString()
        == "[CT][CPr]Procedure: [CPrMT]MarkTime for [CT][CV]Value:[CFS]Step drill at [CT][CV]Value:[CVF]2 beats for a "
           "block size of [CT][CV]Value:[CVF]4 from point [CT][CP]Point:[CRP]Ref Point 1 facing "
           "[CT][CV]Value:[CVC]Defined:W");

    // now move things into a vector so we can work with it
    procs.push_back(std::move(uut));

    auto uut2 = std::make_unique<Cont::ProcRotate>(std::make_unique<Cont::ValueFloat>(90),
        std::make_unique<Cont::ValueFloat>(24), std::make_unique<Cont::RefPoint>(2));

    CHECK(*uut2 == serializeDeserialize(*uut2));
    CHECK(*uut2 == *uut2);
    CHECK(uut2->ToString()
        == "[CT][CPr]Procedure: [CPrR]Rotate at angle [CT][CV]Value:[CVF]90 for [CT][CV]Value:[CVF]24 around "
           "pivot point [CT][CP]Point:[CRP]Ref Point 2");

    // now move things into a vector so we can work with it
    procs.push_back(std::move(uut2));

    auto uut3 = std::make_unique<Cont::ProcMTRM>(std::make_unique<Cont::ValueDefined>(Cont::CC_S));

    CHECK(*uut3 == serializeDeserialize(*uut3));
    CHECK(*uut3 == *uut3);
    CHECK(uut3->ToString()
        == "[CT][CPr]Procedure: [CPrMTR]MarkTime for Remaining Beats facing [CT][CV]Value:[CVC]Defined:S");

    // now move things into a vector so we can work with it
    procs.push_back(std::move(uut3));

    auto sheets = CreateSheetsForTest({ 0, 0 }, { -8, 0 }, { 0, 8 }, { -8, 8 }, 40);
    auto continuity = Continuity(std::move(procs));
    auto [compiledResults, errors] = GetCompiledResults(sheets, continuity);

    auto goldCompile = std::vector<Animate::Command>{
        Animate::CommandStill{ Coord{ 0, 0 }, 4, Animate::CommandStill::Style::MarkTime, CalChart::Degree{ 90 } },
        Animate::CommandRotate{ Coord{ 0, 0 }, 24, Coord{ 0, 128 }, 128, CalChart::Degree{ 90 },
            CalChart::Degree{ 180 }, CalChart::Degree{ 90 } },
        Animate::CommandStill{
            Coord{ -128, 128 }, 12, Animate::CommandStill::Style::MarkTime, CalChart::Degree{ 180 } },
    };
    CHECK(Compare(compiledResults, goldCompile));
}
