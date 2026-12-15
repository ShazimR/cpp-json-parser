#include "json/json.hpp"
#include "json/value.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <variant>

namespace json {
namespace {

template <class... Ts> struct overloaded : Ts... {
    using Ts::operator()...;
};

void writeString(std::string_view str, std::ostream& out) {
    constexpr char hex[]{"0123456789ABCDEF"};
    out.put('"');

    for (char c : str) {
        switch (c) {
            case '"':
                out << "\\\"";
                break;
            case '\\':
                out << "\\\\";
                break;
            case '\n':
                out << "\\n";
                break;
            case '\t':
                out << "\\t";
                break;
            case '\r':
                out << "\\r";
                break;
            case '\b':
                out << "\\b";
                break;
            case '\f':
                out << "\\f";
                break;
            default:
                const unsigned char byte = static_cast<unsigned char>(c);
                if (byte < 0x20) {
                    out << "\\u00" << hex[byte >> 4] << hex[byte & 0x0F];
                } else {
                    out.put(c);
                }
                break;
        }
    }

    out.put('"');
}

void writeNumber(double num, std::ostream& out) {
    if (!std::isfinite(num)) {
        throw std::domain_error("JSON numbers must be finite");
    }

    std::array<char, 32> buf;
    auto [ptr, err] = std::to_chars(buf.data(), buf.data() + buf.size(), num);
    if (err != std::errc{}) {
        throw std::system_error(std::make_error_code(err));
    }
    out.write(buf.data(), ptr - buf.data());
}

} // namespace

void serialize(const Value& val, std::ostream& out) {
    const auto visitor =
        overloaded{[&out](const Array& arr) {
                       out << '[';
                       for (std::size_t i{0}; i < arr.size(); ++i) {
                           if (i > 0) {
                               out << ',';
                           }
                           serialize(arr[i], out);
                       }
                       out << ']';
                   },
                   [&out](const Object& obj) {
                       out << '{';
                       bool first{true};
                       for (const auto& [k, v] : obj) {
                           if (!first) {
                               out << ',';
                           }
                           first = false;
                           writeString(k, out);
                           out << ':';
                           serialize(v, out);
                       }
                       out << '}';
                   },
                   [&out](const std::nullptr_t) { out << "null"; },
                   [&out](const std::string& str) { writeString(str, out); },
                   [&out](const bool b) { out << (b ? "true" : "false"); },
                   [&out](const double num) { writeNumber(num, out); }};
    std::visit(visitor, val.get());
}

std::string stringify(const Value& val) {
    std::ostringstream out;
    serialize(val, out);
    return out.str();
}

} // namespace json
