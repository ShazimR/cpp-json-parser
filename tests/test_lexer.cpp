#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

#include "lexer.hpp"
#include "json/errors.hpp"

#include <cstddef>
#include <iterator>
#include <sstream>
#include <string>
#include <utility>

namespace {

template <typename T, typename U> struct TestCase {
    T test;
    U expected;
};

template <typename Exception> void expectLexerError(const std::string& input) {
    std::istringstream in{input};
    json::Lexer lexer{in};

    bool caught{false};
    try {
        lexer.nextToken();
    } catch (const Exception&) {
        caught = true;
    }
    assert(caught);
}

void test_empty_input() {
    std::istringstream in{""};
    json::Lexer lexer{in};

    assert(lexer.nextToken().type == json::TokenType::end_of_input);
}

void test_whitespace() {
    {
        std::istringstream in{" \n \t  \r    "};
        json::Lexer lexer{in};

        assert(lexer.nextToken().type == json::TokenType::end_of_input);
    }
    {
        std::istringstream in{"\n\tnull\n   "};
        json::Lexer lexer{in};
        json::Token token{lexer.nextToken()};

        assert(token.type == json::TokenType::value_null);
        assert(token.line == 2);
        assert(token.column == 2);
        assert(lexer.nextToken().type == json::TokenType::end_of_input);
    }
}

void test_structural_tokens() {
    const TestCase<std::string, json::TokenType> tests[]{
        {"{", json::TokenType::beg_object}, {"}", json::TokenType::end_object},
        {"[", json::TokenType::beg_array},  {"]", json::TokenType::end_array},
        {",", json::TokenType::value_sep},  {":", json::TokenType::name_sep},
    };

    for (const auto& [input, expected] : tests) {
        std::istringstream in{input};
        json::Lexer lexer{in};
        assert(lexer.nextToken().type == expected);
    }
}

void test_literals() {
    const TestCase<std::string, json::TokenType> tests[]{
        {"null", json::TokenType::value_null},
        {"true", json::TokenType::value_true},
        {"false", json::TokenType::value_false},
    };

    for (const auto& [input, expected] : tests) {
        std::istringstream in{input};
        json::Lexer lexer{in};

        assert(lexer.nextToken().type == expected);
    }
}

void test_invalid_literals() {
    const std::string tests[]{
        "maybe", "NULL", "TRUE", "FALSE",    "falSe",
        "nully", "nul ", "nu",   "nulltrue",
    };

    for (auto& test : tests) {
        expectLexerError<json::UnknownLiteral>(test);
    }
}

void test_numbers() {
    const std::string tests[]{
        "0",       "-0",     "0.0",       "-124",    "214.0000",
        "-0.0E+0", "1.2E-3", "-0.15e+10", "99e-001",
    };

    for (const auto& test : tests) {
        std::istringstream in{test};
        json::Lexer lexer{in};
        json::Token t{lexer.nextToken()};

        assert(t.type == json::TokenType::value_number);
        assert(t.data == test);
    }
}

void test_invalid_numbers() {
    const std::string tests[]{
        "01", "1.", "1e", "1e+", "1e-", "-00.1e2", "-",
    };

    for (auto& test : tests) {
        expectLexerError<json::MalformedNumber>(test);
    }
}

void test_strings() {
    const TestCase<std::string, std::string> tests[]{
        {R"("")", ""},
        {R"("hello")", "hello"},

        // escaped characters
        {R"("hello\"world")", "hello\"world"},
        {R"("hello\\world")", "hello\\world"},
        {R"("hello\/world")", "hello/world"},
        {R"("\b\f\n\r\t")", "\b\f\n\r\t"},

        // prevent accidental double decoding
        {R"("\\n")", R"(\n)"},
        {R"("\\u0041")", R"(\u0041)"},
        {R"("\u005Cn")", R"(\n)"},

        // embedded null characters
        {R"("\u0000")", std::string{"\0", 1}},
        {R"("a\u0000b")", std::string{"a\0b", 3}},

        // unicode
        {R"("\u0041")", "A"},
        {R"("\u00E9")", "é"},
        {R"("\u20AC")", "€"},
        {R"("\u4E2D\u6587")", "中文"},

        // surrogate pairs
        {R"("\uD83D\uDE00")", "😀"},
        {R"("\uD83D\uDE00\uD83D\uDE01")", "😀😁"},

        // UTF-8 encoding boundaries
        {R"("\u007F")", "\x7F"},
        {R"("\u0080")", "\xC2\x80"},
        {R"("\u07FF")", "\xDF\xBF"},
        {R"("\u0800")", "\xE0\xA0\x80"},
        {R"("\uFFFF")", "\xEF\xBF\xBF"},
        {R"("\uD800\uDC00")", "\xF0\x90\x80\x80"},

        // unescaped UTF-8
        {R"("café")", "café"},
        {R"("中文")", "中文"},
        {R"("😀")", "😀"},

        // lowercase hexadecimal
        {R"("\u00e9")", "é"},
        {R"("\ud83d\ude00")", "😀"},

        // immediately surrounding the surrogate range
        {R"("\uD7FF")", "\xED\x9F\xBF"},
        {R"("\uE000")", "\xEE\x80\x80"},

        // maximum Unicode code point
        {R"("\uDBFF\uDFFF")", "\xF4\x8F\xBF\xBF"},
    };

    for (const auto& [input, expected] : tests) {
        std::istringstream in{input};
        json::Lexer lexer{in};

        json::Token t{lexer.nextToken()};
        assert(t.data == expected);
        assert(t.type == json::TokenType::value_string);
        assert(lexer.nextToken().type == json::TokenType::end_of_input);
    }
}

void test_invalid_strings() {
    const std::string tests[]{
        // invalid escape sequences
        R"("hello\world")",
        R"("\a")",
        R"("\v")",
        R"("\0")",
        R"("\x41")",
        R"("\q")",
        R"("\'")",
        R"("\U00000041")",

        // incomplete Unicode escapes
        R"("\u")",
        R"("\u0")",
        R"("\u00")",
        R"("\u000")",

        // invalid hexadecimal digits
        R"("\uG000")",
        R"("\u0G00")",
        R"("\u00G0")",
        R"("\u000G")",
        R"("\uZZZZ")",
        R"("\u-001")",
        R"("\u 041")",

        // unpaired high surrogates
        R"("\uD800")",
        R"("\uDBFF")",
        R"("\uD800hello")",
        R"("\uD800\n")",

        // unpaired low surrogates
        R"("\uDC00")",
        R"("\uDFFF")",
        R"("hello\uDE00")",

        // invalid surrogate pairs
        R"("\uD800\u0041")",
        R"("\uD800\uD800")",
        R"("\uD800\uDBFF")",
        R"("\uD800\uE000")",
        R"("\uDC00\uD800")",
        R"("\uD83D\uZZZZ")",

        // valid pair followed by an unpaired surrogate
        R"("\uD83D\uDE00\uDC00")",
        R"("\uD83D\uDE00\uD800")",
    };

    for (const auto& test : tests) {
        expectLexerError<json::MalformedString>(test);
    }
}

void test_unescaped_control_characters() {
    for (int i{0}; i < 0x20; ++i) {
        const std::string test{std::string{"\"hello"} + static_cast<char>(i) +
                               "world\""};

        expectLexerError<json::MalformedString>(test);
    }
}

void test_unterminated_strings() {
    const std::string tests[]{
        R"(")",       R"("hello)",    R"("hello\)",     R"("hello\")",
        R"("\u)",     R"("\u0)",      R"("\u00)",       R"("\u000)",
        R"("\u0041)", R"("\uD83D\u)", R"("\uD83D\uDE)", R"("\uD83D\uDE00)",
        R"("\uD800)", R"("\uD800\)",
    };

    for (const auto& test : tests) {
        expectLexerError<json::UnexpectedEOF>(test);
    }
}

void test_token_positions() {
    const TestCase<std::string, std::pair<std::size_t, std::size_t>> tests[]{
        {"null", {1, 1}},
        {" null", {1, 2}},
        {"\nnull", {2, 1}},
        {"   \n null", {2, 2}},
        {"\n\n\n   \tnull  \n", {4, 5}},
        {"\r\nnull", {2, 1}},
        {"\rnull", {1, 2}},
    };

    for (const auto& [input, expected] : tests) {
        std::istringstream in{input};
        json::Lexer lexer{in};
        json::Token t{lexer.nextToken()};

        assert(t.line == expected.first);
        assert(t.column == expected.second);
    }
}

void test_unknown_tokens() {
    const std::string tests[]{
        "(", "+1", "*", "/", "\\", "\b", ".",
    };

    for (const auto& test : tests) {
        expectLexerError<json::UnknownToken>(test);
    }
}

void test_error_positions() {
    std::istringstream in{"[\n  \"\\q\"]"};
    json::Lexer lexer{in};

    assert(lexer.nextToken().type == json::TokenType::beg_array);

    try {
        lexer.nextToken();
        assert(false && "Expected MalformedString");
    } catch (const json::MalformedString& e) {
        assert(e.getLine() == 2);
        assert(e.getColumn() == 3);
    }
}

void test_complete_document() {
    const std::string test{
        R"(
        {
            "name": "Shazim",
            "age": 24,
            "active": true,
            "score": -1.25e+3,
            "languages": [
                "C",
                "C++",
                "Go"
            ],
            "data": null,
            "verified": false
        }
        )"};

    const json::TokenType expected[]{
        json::TokenType::beg_object,

        json::TokenType::value_string, json::TokenType::name_sep,
        json::TokenType::value_string, json::TokenType::value_sep,

        json::TokenType::value_string, json::TokenType::name_sep,
        json::TokenType::value_number, json::TokenType::value_sep,

        json::TokenType::value_string, json::TokenType::name_sep,
        json::TokenType::value_true,   json::TokenType::value_sep,

        json::TokenType::value_string, json::TokenType::name_sep,
        json::TokenType::value_number, json::TokenType::value_sep,

        json::TokenType::value_string, json::TokenType::name_sep,
        json::TokenType::beg_array,    json::TokenType::value_string,
        json::TokenType::value_sep,    json::TokenType::value_string,
        json::TokenType::value_sep,    json::TokenType::value_string,
        json::TokenType::end_array,    json::TokenType::value_sep,

        json::TokenType::value_string, json::TokenType::name_sep,
        json::TokenType::value_null,   json::TokenType::value_sep,

        json::TokenType::value_string, json::TokenType::name_sep,
        json::TokenType::value_false,

        json::TokenType::end_object,   json::TokenType::end_of_input,
    };

    std::istringstream in{test};
    json::Lexer lexer{in};

    for (const auto& expectedType : expected) {
        assert(lexer.nextToken().type == expectedType);
    }

    const json::Token end1{lexer.nextToken()};
    assert(end1.type == json::TokenType::end_of_input);

    const json::Token end2{lexer.nextToken()};
    assert(end2.type == json::TokenType::end_of_input);

    assert(end1.line == end2.line);
    assert(end1.column == end2.column);
}

} // namespace

int main() {
    test_empty_input();
    test_whitespace();
    test_structural_tokens();
    test_literals();
    test_invalid_literals();
    test_numbers();
    test_invalid_numbers();
    test_strings();
    test_invalid_strings();
    test_unescaped_control_characters();
    test_unterminated_strings();
    test_token_positions();
    test_unknown_tokens();
    test_error_positions();
    test_complete_document();
}
