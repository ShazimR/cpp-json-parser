#ifndef JSON_VALUE_HPP
#define JSON_VALUE_HPP

#include <cstddef>
#include <map>
#include <string>
#include <variant>
#include <vector>

namespace json {

class Value;
using Array = std::vector<Value>;
using Object = std::map<std::string, Value>;
using ValueType =
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;

class Value {
public:
    Value();
    Value(std::nullptr_t);
    Value(double num);
    Value(int num);
    Value(std::string str);
    Value(const char* str);
    Value(bool b);
    Value(Array arr);
    Value(Object obj);

    bool isNull() const;
    bool isBool() const;
    bool isNumber() const;
    bool isString() const;
    bool isArray() const;
    bool isObject() const;

    // read-only getters
    const ValueType& get() const;
    const bool* getAsBool() const;
    const double* getAsNumber() const;
    const std::string* getAsString() const;
    const Array* getAsArray() const;
    const Object* getAsObject() const;

    // mutable getters
    ValueType& get();
    bool* getAsBool();
    double* getAsNumber();
    std::string* getAsString();
    Array* getAsArray();
    Object* getAsObject();

    // setters
    void set(std::nullptr_t);
    void set(bool data);
    void set(double data);
    void set(int data);
    void set(std::string data);
    void set(const char* data);
    void set(Array data);
    void set(Object data);

private:
    ValueType data_;
};

} // namespace json

#endif // JSON_VALUE_HPP
