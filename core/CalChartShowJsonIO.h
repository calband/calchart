#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <string_view>

namespace CalChart {

auto FormatShowJson(nlohmann::json const& json) -> std::string;
auto GzipShowJson(std::string_view json) -> std::string;
auto GunzipShowJson(std::string_view data) -> std::string;
auto IsGzip(std::string_view data) -> bool;

}
