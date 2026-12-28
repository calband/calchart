#include "CalChartMovePointsTool.h"
#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <map>

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers, readability-magic-numbers,
// readability-function-cognitive-complexity)

using namespace CalChart;
TEST_CASE("get_ordered_selection", "CalChartMovePointsTool")
{
    using namespace CalChart;
    SECTION("simple")
    {
        auto select_list = MarcherToPosition{
            { MarcherIndex{ 1 }, Coord{ 0, 0 } },
            { MarcherIndex{ 0 }, Coord{ 1, 1 } },
        };
        auto moved = get_ordered_selection(select_list);
        CHECK(moved == std::vector<MarcherIndex>{ 1, 0 });
    }
    SECTION("unordered selection")
    {
        auto select_list = MarcherToPosition{
            { MarcherIndex{ 0 }, Coord{ 0, 0 } },
            { MarcherIndex{ 2 }, Coord{ 0, 0 } },
            { MarcherIndex{ 1 }, Coord{ 0, 0 } },
        };
        auto moved = get_ordered_selection(select_list);
        CHECK(moved == std::vector<MarcherIndex>{ 0, 1, 2 });
    }
    SECTION("new order")
    {
        auto select_list = MarcherToPosition{
            { MarcherIndex{ 2 }, Coord{ 0, 0 } },
            { MarcherIndex{ 0 }, Coord{ 1, 1 } },
            { MarcherIndex{ 1 }, Coord{ 0, 1 } },
            { MarcherIndex{ 3 }, Coord{ 1, 0 } },
        };
        auto moved = get_ordered_selection(select_list);
        CHECK(moved == std::vector<MarcherIndex>{ 2, 3, 1, 0 });
    }
}

TEST_CASE("movements", "CalChartMovePointsTool")
{
    using namespace CalChart;
    SECTION("Normal")
    {
        auto select_list = MarcherToPosition{
            { MarcherIndex{ 0 }, Coord{ 0, 0 } },
            { MarcherIndex{ 3 }, Coord{ 0, 4 } },
            { MarcherIndex{ 6 }, Coord{ 0, 8 } },
            { MarcherIndex{ 1 }, Coord{ 4, 0 } },
            { MarcherIndex{ 4 }, Coord{ 4, 4 } },
            { MarcherIndex{ 7 }, Coord{ 4, 8 } },
            { MarcherIndex{ 2 }, Coord{ 8, 0 } },
            { MarcherIndex{ 5 }, Coord{ 8, 4 } },
        };
        auto tool = MovePointsTool::Create(MoveMode::Normal);
        tool->OnClickDown(Coord{ 16, 16 });
        auto moved = tool->TransformPoints(select_list);
        CHECK(moved == select_list);
        tool->OnMove(Coord{ 32, 32 }, [](Coord c) { return c; });
        moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 0, 0 } + Coord{ 16, 16 } },
                { MarcherIndex{ 3 }, Coord{ 0, 4 } + Coord{ 16, 16 } },
                { MarcherIndex{ 6 }, Coord{ 0, 8 } + Coord{ 16, 16 } },
                { MarcherIndex{ 1 }, Coord{ 4, 0 } + Coord{ 16, 16 } },
                { MarcherIndex{ 4 }, Coord{ 4, 4 } + Coord{ 16, 16 } },
                { MarcherIndex{ 7 }, Coord{ 4, 8 } + Coord{ 16, 16 } },
                { MarcherIndex{ 2 }, Coord{ 8, 0 } + Coord{ 16, 16 } },
                { MarcherIndex{ 5 }, Coord{ 8, 4 } + Coord{ 16, 16 } },
            });
    }
    SECTION("ShapeLine")
    {
        auto select_list = MarcherToPosition{
            { MarcherIndex{ 0 }, Coord{ 0, 0 } },
            { MarcherIndex{ 3 }, Coord{ 0, 4 } },
            { MarcherIndex{ 6 }, Coord{ 0, 8 } },
            { MarcherIndex{ 1 }, Coord{ 4, 0 } },
            { MarcherIndex{ 4 }, Coord{ 4, 4 } },
            { MarcherIndex{ 7 }, Coord{ 4, 8 } },
            { MarcherIndex{ 2 }, Coord{ 8, 0 } },
            { MarcherIndex{ 5 }, Coord{ 8, 4 } },
        };
        auto tool = MovePointsTool::Create(MoveMode::ShapeLine);
        tool->OnClickDown(Coord{ 16, 16 });
        tool->OnMove(Coord{ 30, 30 }, [](Coord c) { return c; });
        auto moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 16, 16 } },
                { MarcherIndex{ 1 }, Coord{ 18, 18 } },
                { MarcherIndex{ 2 }, Coord{ 20, 20 } },
                { MarcherIndex{ 3 }, Coord{ 22, 22 } },
                { MarcherIndex{ 4 }, Coord{ 24, 24 } },
                { MarcherIndex{ 5 }, Coord{ 26, 26 } },
                { MarcherIndex{ 6 }, Coord{ 28, 28 } },
                { MarcherIndex{ 7 }, Coord{ 30, 30 } },
            });
    }
    SECTION("ShapeX")
    {
        auto select_list = MarcherToPosition{
            { MarcherIndex{ 0 }, Coord{ 0, 0 } },
            { MarcherIndex{ 3 }, Coord{ 0, 4 } },
            { MarcherIndex{ 6 }, Coord{ 0, 8 } },
            { MarcherIndex{ 1 }, Coord{ 4, 0 } },
            { MarcherIndex{ 4 }, Coord{ 4, 4 } },
            { MarcherIndex{ 7 }, Coord{ 4, 8 } },
            { MarcherIndex{ 2 }, Coord{ 8, 0 } },
            { MarcherIndex{ 5 }, Coord{ 8, 4 } },
        };
        auto tool = MovePointsTool::Create(MoveMode::ShapeX);
        tool->OnClickDown(Coord{ 16, 16 });
        tool->OnMove(Coord{ 32, 32 }, [](Coord c) { return c; });
        auto moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 16, 16 } },
                { MarcherIndex{ 1 }, Coord{ 32, 16 } },
                { MarcherIndex{ 2 }, Coord{ 32, 32 } },
                { MarcherIndex{ 3 }, Coord{ 16, 32 } },
                { MarcherIndex{ 4 }, Coord{ 20, 20 } },
                { MarcherIndex{ 5 }, Coord{ 28, 20 } },
                { MarcherIndex{ 6 }, Coord{ 28, 28 } },
                { MarcherIndex{ 7 }, Coord{ 20, 28 } },
            });
        tool->OnMove(Coord{ 0, 0 }, [](Coord c) { return c; });
        moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 16, 16 } },
                { MarcherIndex{ 1 }, Coord{ 0, 16 } },
                { MarcherIndex{ 2 }, Coord{ 0, 0 } },
                { MarcherIndex{ 3 }, Coord{ 16, 0 } },
                { MarcherIndex{ 4 }, Coord{ 12, 12 } },
                { MarcherIndex{ 5 }, Coord{ 4, 12 } },
                { MarcherIndex{ 6 }, Coord{ 4, 4 } },
                { MarcherIndex{ 7 }, Coord{ 12, 4 } },
            });
    }
    SECTION("ShapeCross")
    {
        auto select_list = MarcherToPosition{
            { MarcherIndex{ 0 }, Coord{ 0, 0 } },
            { MarcherIndex{ 3 }, Coord{ 0, 4 } },
            { MarcherIndex{ 6 }, Coord{ 0, 8 } },
            { MarcherIndex{ 1 }, Coord{ 4, 0 } },
            { MarcherIndex{ 4 }, Coord{ 4, 4 } },
            { MarcherIndex{ 7 }, Coord{ 4, 8 } },
            { MarcherIndex{ 2 }, Coord{ 8, 0 } },
            { MarcherIndex{ 5 }, Coord{ 8, 4 } },
        };
        auto tool = MovePointsTool::Create(MoveMode::ShapeCross);
        tool->OnClickDown(Coord{ 16, 16 });
        tool->OnMove(Coord{ 32, 32 }, [](Coord c) { return c; });
        auto moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 24, 16 } },
                { MarcherIndex{ 1 }, Coord{ 32, 24 } },
                { MarcherIndex{ 2 }, Coord{ 24, 32 } },
                { MarcherIndex{ 3 }, Coord{ 16, 24 } },
                { MarcherIndex{ 4 }, Coord{ 24, 20 } },
                { MarcherIndex{ 5 }, Coord{ 28, 24 } },
                { MarcherIndex{ 6 }, Coord{ 24, 28 } },
                { MarcherIndex{ 7 }, Coord{ 20, 24 } },
            });
        tool->OnMove(Coord{ 0, 0 }, [](Coord c) { return c; });
        moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 8, 16 } },
                { MarcherIndex{ 1 }, Coord{ 0, 8 } },
                { MarcherIndex{ 2 }, Coord{ 8, 0 } },
                { MarcherIndex{ 3 }, Coord{ 16, 8 } },
                { MarcherIndex{ 4 }, Coord{ 8, 12 } },
                { MarcherIndex{ 5 }, Coord{ 4, 8 } },
                { MarcherIndex{ 6 }, Coord{ 8, 4 } },
                { MarcherIndex{ 7 }, Coord{ 12, 8 } },
            });
    }
    SECTION("ShapeRectangle")
    {
        auto select_list = MarcherToPosition{
            { MarcherIndex{ 0 }, Coord{ 0, 0 } },
            { MarcherIndex{ 3 }, Coord{ 0, 4 } },
            { MarcherIndex{ 6 }, Coord{ 0, 8 } },
            { MarcherIndex{ 1 }, Coord{ 4, 0 } },
            { MarcherIndex{ 4 }, Coord{ 4, 4 } },
            { MarcherIndex{ 7 }, Coord{ 4, 8 } },
            { MarcherIndex{ 2 }, Coord{ 8, 0 } },
            { MarcherIndex{ 5 }, Coord{ 8, 4 } },
        };
        auto tool = MovePointsTool::Create(MoveMode::ShapeRectangle);
        tool->OnClickDown(Coord{ 16, 16 });
        tool->OnMove(Coord{ 32, 32 }, [](Coord c) { return c; });
        auto moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 16, 16 } },
                { MarcherIndex{ 1 }, Coord{ 24, 16 } },
                { MarcherIndex{ 2 }, Coord{ 32, 16 } },
                { MarcherIndex{ 3 }, Coord{ 32, 24 } },
                { MarcherIndex{ 4 }, Coord{ 32, 32 } },
                { MarcherIndex{ 5 }, Coord{ 24, 32 } },
                { MarcherIndex{ 6 }, Coord{ 16, 32 } },
                { MarcherIndex{ 7 }, Coord{ 16, 24 } },
            });
        tool->OnMove(Coord{ 0, 0 }, [](Coord c) { return c; });
        moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 16, 16 } },
                { MarcherIndex{ 1 }, Coord{ 8, 16 } },
                { MarcherIndex{ 2 }, Coord{ 0, 16 } },
                { MarcherIndex{ 3 }, Coord{ 0, 8 } },
                { MarcherIndex{ 4 }, Coord{ 0, 0 } },
                { MarcherIndex{ 5 }, Coord{ 8, 0 } },
                { MarcherIndex{ 6 }, Coord{ 16, 0 } },
                { MarcherIndex{ 7 }, Coord{ 16, 8 } },
            });
    }
    SECTION("ShapeEllipse")
    {
        auto select_list = MarcherToPosition{
            { MarcherIndex{ 0 }, Coord{ 0, 0 } },
            { MarcherIndex{ 3 }, Coord{ 0, 4 } },
            { MarcherIndex{ 1 }, Coord{ 4, 0 } },
            { MarcherIndex{ 2 }, Coord{ 8, 0 } },
        };
        auto tool = MovePointsTool::Create(MoveMode::ShapeEllipse);
        tool->OnClickDown(Coord{ 16, 16 });
        tool->OnMove(Coord{ 32, 32 }, [](Coord c) { return c; });
        auto moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 24, 16 } },
                { MarcherIndex{ 1 }, Coord{ 32, 24 } },
                { MarcherIndex{ 2 }, Coord{ 24, 32 } },
                { MarcherIndex{ 3 }, Coord{ 16, 24 } },
            });
        tool->OnMove(Coord{ 0, 0 }, [](Coord c) { return c; });
        moved = tool->TransformPoints(select_list);
        CHECK(moved
            == MarcherToPosition{
                { MarcherIndex{ 0 }, Coord{ 8, 16 } },
                { MarcherIndex{ 1 }, Coord{ 0, 8 } },
                { MarcherIndex{ 2 }, Coord{ 8, 0 } },
                { MarcherIndex{ 3 }, Coord{ 16, 8 } },
            });
    }
}

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers, readability-magic-numbers,
// readability-function-cognitive-complexity)
