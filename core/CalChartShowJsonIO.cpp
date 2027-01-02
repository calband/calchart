#include "CalChartShowJsonIO.h"

#include <algorithm>
#include <array>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <zlib.h>

namespace {

void FormatValue(std::ostream& out, nlohmann::json const& value, size_t depth, bool points = false)
{
    auto indent = [&out](size_t level) { out << std::string(level * 2, ' '); };
    if (value.is_object() && !value.empty()) {
        out << "{\n";
        for (auto it = value.begin(); it != value.end(); ++it) {
            if (it != value.begin()) {
                out << ",\n";
            }
            indent(depth + 1);
            out << nlohmann::json(it.key()).dump() << ": ";
            FormatValue(out, it.value(), depth + 1, it.key() == "points");
        }
        out << '\n';
        indent(depth);
        out << '}';
    } else if (value.is_array() && !value.empty()
        && (points || std::any_of(value.begin(), value.end(), [](auto const& item) { return item.is_structured(); }))) {
        out << "[\n";
        for (auto it = value.begin(); it != value.end(); ++it) {
            if (it != value.begin()) {
                out << ",\n";
            }
            indent(depth + 1);
            if (points) {
                out << it->dump();
            } else {
                FormatValue(out, *it, depth + 1);
            }
        }
        out << '\n';
        indent(depth);
        out << ']';
    } else {
        out << value.dump();
    }
}

auto TransformGzip(std::string_view input, bool compress) -> std::string
{
    z_stream stream{};
    auto status = compress
        ? deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, MAX_WBITS + 16, 8, Z_DEFAULT_STRATEGY)
        : inflateInit2(&stream, MAX_WBITS + 16);
    if (status != Z_OK) {
        throw std::runtime_error("Unable to initialize gzip");
    }
    struct StreamGuard {
        z_stream& stream;
        bool compress;
        ~StreamGuard() { compress ? (void)deflateEnd(&stream) : (void)inflateEnd(&stream); }
    } guard{ stream, compress };

    std::string output;
    std::array<char, 16384> buffer{};
    size_t offset = 0;
    for (;;) {
        if (stream.avail_in == 0 && offset < input.size()) {
            auto count = std::min(input.size() - offset, static_cast<size_t>(std::numeric_limits<uInt>::max()));
            stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(input.data() + offset));
            stream.avail_in = static_cast<uInt>(count);
            offset += count;
        }
        stream.next_out = reinterpret_cast<Bytef*>(buffer.data());
        stream.avail_out = static_cast<uInt>(buffer.size());
        status = compress ? deflate(&stream, offset == input.size() ? Z_FINISH : Z_NO_FLUSH)
                          : inflate(&stream, Z_NO_FLUSH);
        output.append(buffer.data(), buffer.size() - stream.avail_out);
        if (status == Z_STREAM_END) {
            if (compress || (stream.avail_in == 0 && offset == input.size())) {
                return output;
            }
            if (inflateReset2(&stream, MAX_WBITS + 16) != Z_OK) {
                throw std::runtime_error("Unable to reset gzip decoder");
            }
        } else if (status != Z_OK
            || (!compress && stream.avail_in == 0 && offset == input.size() && stream.avail_out != 0)) {
            throw std::runtime_error(compress ? "Unable to compress show JSON" : "Invalid or truncated gzip show file");
        }
    }
}

}

namespace CalChart {

auto FormatShowJson(nlohmann::json const& json) -> std::string
{
    std::ostringstream out;
    FormatValue(out, json, 0);
    out << '\n';
    return out.str();
}

auto GzipShowJson(std::string_view json) -> std::string { return TransformGzip(json, true); }
auto GunzipShowJson(std::string_view data) -> std::string { return TransformGzip(data, false); }
auto IsGzip(std::string_view data) -> bool
{
    return data.size() >= 2 && static_cast<unsigned char>(data[0]) == 0x1f
        && static_cast<unsigned char>(data[1]) == 0x8b;
}

}
