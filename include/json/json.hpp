#ifndef JSON_HPP
#define JSON_HPP

#include "value.hpp"

#include <iosfwd>
#include <string>

namespace json {

void serialize(const Value& val, std::ostream& out);
std::string stringify(const Value& val);

} // namespace json

#endif // JSON_HPP
