#include "lexer.hpp"
#include "json/errors.hpp"

#include <cstddef>
#include <istream>
#include <string>
#include <string_view>

namespace json {
namespace {

constexpr bool isWs(const int c) noexcept {
    return (c == ' ') || (c == '\n') || (c == '\r') || (c == '\t');
}

constexpr bool isDigit(const int c) noexcept {
    return (c >= '0' && c <= '9');
}

constexpr bool isAlpha(const int c) noexcept {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

constexpr bool isAlphaLower(const int c) noexcept {
    return (c >= 'a' && c <= 'z');
}

constexpr bool isHex(const int c) noexcept {
    return isDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

constexpr int getHex(const int c) noexcept {
    if (!isHex(c)) {
        return -1;
    }

    if (isDigit(c)) {
        return c - '0';
    }

    if (isAlphaLower(c)) {
        return (c - 'a') + 10;
    }

    return (c - 'A') + 10;
}

enum class NumberState {
    minus,
    first_num,
    num,
    point,
    frac,
    e,
    plus_minus,
    exp,
    done,
    error,
};

void appendUtf8(std::string& buf, std::uint32_t cp) {
    if (cp <= 0x7F) {
        buf.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        buf.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
        buf.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        buf.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
        buf.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        buf.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        buf.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
        buf.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        buf.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        buf.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

} // namespace

int Lexer::peek() {
    if (input_.bad()) {
        throw json::StreamFailed{line_, column_};
    }
    return input_.peek();
}

int Lexer::advance() {
    if (input_.bad()) {
        throw json::StreamFailed{line_, column_};
    }

    const int c{input_.get()};
    if (c == '\n') {
        ++line_;
        column_ = 1;
    } else if (c != std::char_traits<char>::eof()) {
        ++column_;
    }
    return c;
}

void Lexer::skipWhitespace() {
    while (isWs(peek())) {
        advance();
    }
}

std::uint32_t Lexer::readHex4(std::size_t line, std::size_t column) {
    std::uint32_t res{0};
    for (int i{0}; i < 4; ++i) {
        int c{advance()};
        if (c == std::char_traits<char>::eof()) {
            throw UnexpectedEOF{line, column};
        }

        int hex{getHex(c)};
        if (hex < 0) {
            throw MalformedString{line, column};
        }

        res = (res << 4) + static_cast<std::uint32_t>(hex);
    }
    return res;
}

std::uint32_t Lexer::extractSurrogatePair(std::size_t line,
                                          std::size_t column) {
    std::uint32_t codepoint{readHex4(line, column)};

    if (codepoint >= 0xD800 && codepoint <= 0xDBFF) {
        if (peek() == std::char_traits<char>::eof()) {
            throw UnexpectedEOF{line, column};
        }
        if (advance() != '\\') {
            throw MalformedString{line, column};
        }

        if (peek() == std::char_traits<char>::eof()) {
            throw UnexpectedEOF{line, column};
        }
        if (advance() != 'u') {
            throw MalformedString{line, column};
        }

        std::uint32_t low = readHex4(line, column);
        if (low < 0xDC00 || low > 0xDFFF) {
            throw MalformedString{line, column};
        }
        codepoint = 0x10000 + (((codepoint - 0xD800) << 10) | (low - 0xDC00));

    } else if (codepoint >= 0xDC00 && codepoint <= 0xDFFF) {
        throw MalformedString{line, column};
    }

    return codepoint;
}

void Lexer::readString(std::string& buf, std::size_t line, std::size_t column) {
    if (advance() != '"') {
        throw MalformedString{line, column};
    }

    while (peek() != '"') {
        const int c{advance()};
        if (c == std::char_traits<char>::eof()) {
            throw UnexpectedEOF{line, column};
        }

        if (c < 0x20) {
            throw MalformedString{line, column};
        }

        if (c == '\\') {
            switch (advance()) {
                case '"':
                    buf.push_back('\"');
                    break;
                case '\\':
                    buf.push_back('\\');
                    break;
                case '/':
                    buf.push_back('/');
                    break;
                case 'b':
                    buf.push_back('\b');
                    break;
                case 'f':
                    buf.push_back('\f');
                    break;
                case 'n':
                    buf.push_back('\n');
                    break;
                case 'r':
                    buf.push_back('\r');
                    break;
                case 't':
                    buf.push_back('\t');
                    break;
                case 'u': {
                    appendUtf8(buf, extractSurrogatePair(line, column));
                    break;
                }
                case std::char_traits<char>::eof():
                    throw UnexpectedEOF{line, column};
                default:
                    throw MalformedString{line, column};
            }
            continue;
        }

        buf.push_back(static_cast<char>(c));
    }

    advance(); // consume closing '"'
}

void Lexer::readNumber(std::string& buf, std::size_t line, std::size_t column) {
    NumberState state = NumberState::minus;

    while (state != NumberState::done && state != NumberState::error) {
        int c{peek()};
        switch (state) {
            case NumberState::minus: {
                if (c == '-') {
                    buf.push_back(static_cast<char>(advance()));
                    c = peek();
                }
                if (!isDigit(c)) {
                    state = NumberState::error;
                    break;
                }
                state = NumberState::first_num;
                break;
            }

            case NumberState::first_num: {
                const int oldc{c};
                buf.push_back(static_cast<char>(advance()));
                c = peek();
                if (isDigit(c)) {
                    state =
                        (oldc == '0') ? NumberState::error : NumberState::num;
                } else if (c == '.') {
                    state = NumberState::point;
                } else if (c == 'e' || c == 'E') {
                    state = NumberState::e;
                } else {
                    state = NumberState::done;
                }
                break;
            }

            case NumberState::num: {
                buf.push_back(static_cast<char>(advance()));
                c = peek();
                if (c == '.') {
                    state = NumberState::point;
                } else if (c == 'e' || c == 'E') {
                    state = NumberState::e;
                } else if (!isDigit(c)) {
                    state = NumberState::done;
                }
                break;
            }

            case NumberState::point: {
                buf.push_back(static_cast<char>(advance()));
                c = peek();
                if (!isDigit(c)) {
                    state = NumberState::error;
                    break;
                }
                state = NumberState::frac;
                break;
            }

            case NumberState::frac: {
                buf.push_back(static_cast<char>(advance()));
                c = peek();
                if (c == 'e' || c == 'E') {
                    state = NumberState::e;
                } else if (!isDigit(c)) {
                    state = NumberState::done;
                }
                break;
            }

            case NumberState::e: {
                buf.push_back(static_cast<char>(advance()));
                c = peek();
                if (c == '+' || c == '-') {
                    state = NumberState::plus_minus;
                } else if (isDigit(c)) {
                    state = NumberState::exp;
                } else {
                    state = NumberState::error;
                }
                break;
            }

            case NumberState::plus_minus: {
                buf.push_back(static_cast<char>(advance()));
                c = peek();
                if (isDigit(c)) {
                    state = NumberState::exp;
                } else {
                    state = NumberState::error;
                }
                break;
            }

            case NumberState::exp: {
                buf.push_back(static_cast<char>(advance()));
                c = peek();
                if (!isDigit(c)) {
                    state = NumberState::done;
                }
                break;
            }

            case NumberState::done:
            case NumberState::error:
            default:
                state = NumberState::error;
                break;
        }
    }

    if (state == NumberState::error) {
        throw MalformedNumber{line, column};
    }
}

TokenType Lexer::readLiteral(std::size_t line, std::size_t column) {
    static constexpr std::string_view lTrue{"true"};
    static constexpr std::string_view lFalse{"false"};
    static constexpr std::string_view lNull{"null"};

    std::string_view match;
    TokenType ltype;
    switch (advance()) {
        case lTrue[0]:
            ltype = TokenType::value_true;
            match = lTrue;
            break;
        case lFalse[0]:
            ltype = TokenType::value_false;
            match = lFalse;
            break;
        case lNull[0]:
            ltype = TokenType::value_null;
            match = lNull;
            break;
        default:
            throw UnknownLiteral{line, column};
    }

    for (std::size_t i{1}; i < match.size(); ++i) {
        if (advance() != match[i]) {
            throw UnknownLiteral{line, column};
        }
    }

    if (isAlpha(peek())) {
        throw UnknownLiteral{line, column};
    }

    return ltype;
}

Lexer::Lexer(std::istream& input) : input_{input} {}

Token Lexer::nextToken() {
    skipWhitespace();

    Token t{};
    t.line = line_;
    t.column = column_;

    const int c = peek();
    switch (c) {
        case '{':
            t.type = TokenType::beg_object;
            advance();
            break;
        case '[':
            t.type = TokenType::beg_array;
            advance();
            break;
        case '}':
            t.type = TokenType::end_object;
            advance();
            break;
        case ']':
            t.type = TokenType::end_array;
            advance();
            break;
        case ':':
            t.type = TokenType::name_sep;
            advance();
            break;
        case ',':
            t.type = TokenType::value_sep;
            advance();
            break;
        case '"':
            t.type = TokenType::value_string;
            readString(t.data, t.line, t.column);
            break;
        case std::char_traits<char>::eof():
            t.type = TokenType::end_of_input;
            break;
        default:
            if (isDigit(c) || c == '-') {
                t.type = TokenType::value_number;
                readNumber(t.data, t.line, t.column);
            } else if (isAlpha(c)) {
                t.type = readLiteral(t.line, t.column);
            } else {
                throw UnknownToken{t.line, t.column};
            }
            break;
    }

    return t;
}

} // namespace json
