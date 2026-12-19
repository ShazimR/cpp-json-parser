#ifndef JSON_ERRORS_HPP
#define JSON_ERRORS_HPP

#include <cstddef>
#include <stdexcept>
#include <string>

namespace json {

class LexerException : public std::runtime_error {
public:
    LexerException(const std::string& error, const std::size_t line,
                   const std::size_t column)
        : std::runtime_error{(error + ": (line " + std::to_string(line) +
                              "; column " + std::to_string(column) + ")")},
          line_{line}, column_{column} {}

    [[nodiscard]] std::size_t getLine() const noexcept {
        return line_;
    }
    [[nodiscard]] std::size_t getColumn() const noexcept {
        return column_;
    }

private:
    std::size_t line_;
    std::size_t column_;
};

class UnexpectedEOF : public LexerException {
public:
    UnexpectedEOF(const std::size_t line, const std::size_t column)
        : LexerException{"unexpected eof", line, column} {}
};

class MalformedString : public LexerException {
public:
    MalformedString(const std::size_t line, const std::size_t column)
        : LexerException{"malformed string", line, column} {}
};

class MalformedNumber : public LexerException {
public:
    MalformedNumber(const std::size_t line, const std::size_t column)
        : LexerException{"malformed number", line, column} {}
};

class UnknownLiteral : public LexerException {
public:
    UnknownLiteral(const std::size_t line, const std::size_t column)
        : LexerException{"unknown literal", line, column} {}
};

class UnknownToken : public LexerException {
public:
    UnknownToken(const std::size_t line, const std::size_t column)
        : LexerException{"unknown token", line, column} {}
};

class StreamFailed : public LexerException {
public:
    StreamFailed(const std::size_t line, const std::size_t column)
        : LexerException{"lexer stream failed", line, column} {}
};

} // namespace json

#endif // JSON_ERRORS_HPP
