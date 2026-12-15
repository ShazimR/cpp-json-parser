// Keep the checks active in release builds too.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

#include "json/json.hpp"
#include "json/value.hpp"

#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

void test_primitives() {
    assert(json::stringify(nullptr) == "null");
    assert(json::stringify(true) == "true");
    assert(json::stringify(false) == "false");
    assert(json::stringify(24) == "24");
    assert(json::stringify(-1.75) == "-1.75");
    assert(json::stringify("") == R"("")");
    assert(json::stringify("café") == R"("café")");
}

void test_escapes() {
    assert(json::stringify("Shazim\tRahman") == R"("Shazim\tRahman")");
    assert(json::stringify("Shazim\\tRahman") == R"("Shazim\\tRahman")");
    assert(json::stringify("say \"hi\"") == R"("say \"hi\"")");
    assert(json::stringify("\b\f\n\r\t") == R"("\b\f\n\r\t")");
    assert(json::stringify(std::string{"a\0b", 3}) == R"("a\u0000b")");
    assert(json::stringify("\x01\x1f") == R"("\u0001\u001F")");

    const json::Value key{json::Object{{"a\"\tb", "line\nbreak"}}};
    assert(json::stringify(key) == R"({"a\"\tb":"line\nbreak"})");
}

void test_containers() {
    assert(json::stringify(json::Array{}) == "[]");
    assert(json::stringify(json::Object{}) == "{}");

    const json::Value value{json::Array{
        nullptr,
        false,
        42,
        json::Object{{"x", json::Array{"a", "b"}}},
    }};
    assert(json::stringify(value) == R"([null,false,42,{"x":["a","b"]}])");
}

void test_stream() {
    const json::Value person{json::Object{
        {"age", 24},
        {"name", "Shazim\tRahman"},
    }};
    std::ostringstream out;
    out << "person=";
    json::serialize(person, out);
    assert(out.str() == R"(person={"age":24,"name":"Shazim\tRahman"})");
}

void test_nonfinite_nums() {
    const json::Value pos_inf{std::numeric_limits<double>::infinity()};
    const json::Value neg_inf{-std::numeric_limits<double>::infinity()};
    const json::Value nan{std::numeric_limits<double>::quiet_NaN()};

    bool caught{false};
    try {
        json::stringify(pos_inf);
    } catch (const std::domain_error&) {
        caught = true;
    }
    assert(caught && "Expected std::domain_error to be thrown (pos_inf)");

    caught = false;
    try {
        json::stringify(neg_inf);
    } catch (const std::domain_error&) {
        caught = true;
    }
    assert(caught && "Expected std::domain_error to be thrown (neg_inf)");

    caught = false;
    try {
        json::stringify(nan);
    } catch (const std::domain_error&) {
        caught = true;
    }
    assert(caught && "Expected std::domain_error to be thrown (nan)");
}

} // namespace

int main() {
    test_primitives();
    test_containers();
    test_escapes();
    test_stream();
    test_nonfinite_nums();
}
