#ifndef JSON_LEXER_HPP
#define JSON_LEXER_HPP

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>

namespace json {

enum class TokenType {
    // structural tokens
    beg_object,
    beg_array,
    end_object,
    end_array,
    name_sep,
    value_sep,

    // value tokens
    value_null,
    value_true,
    value_false,
    value_number,
    value_string,
    end_of_input,
};

struct Token {
    TokenType type{};
    std::string data{};
    std::size_t line{1};
    std::size_t column{1};
};

class Lexer {
public:
    explicit Lexer(std::istream& input);
    Token nextToken();

private:
    std::size_t line_{1};
    std::size_t column_{1};
    std::istream& input_;

    int peek();
    int advance();
    void skipWhitespace();
    void readString(std::string& buf, std::size_t line, std::size_t column);
    void readNumber(std::string& buf, std::size_t line, std::size_t column);
    TokenType readLiteral(std::size_t line, std::size_t column);
    std::uint32_t readHex4(std::size_t line, std::size_t column);
    std::uint32_t extractSurrogatePair(std::size_t line, std::size_t column);
};

} // namespace json

#endif // JSON_LEXER_HPP
