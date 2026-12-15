#include "json/value.hpp"

#include <cstddef>
#include <string>
#include <utility>
#include <variant>

namespace json {

// Contructors
Value::Value() : data_{Object{}} {}
Value::Value(std::nullptr_t) : data_{nullptr} {}
Value::Value(double num) : data_{num} {}
Value::Value(int num) : Value(static_cast<double>(num)) {}
Value::Value(std::string str) : data_{std::move(str)} {}
Value::Value(const char* str) : Value(static_cast<std::string>(str)) {}
Value::Value(bool b) : data_{b} {}
Value::Value(Array arr) : data_{std::move(arr)} {}
Value::Value(Object obj) : data_{std::move(obj)} {}

// Type checks
bool Value::isArray() const {
    return std::holds_alternative<Array>(data_);
}

bool Value::isObject() const {
    return std::holds_alternative<Object>(data_);
}

bool Value::isString() const {
    return std::holds_alternative<std::string>(data_);
}

bool Value::isNumber() const {
    return std::holds_alternative<double>(data_);
}

bool Value::isBool() const {
    return std::holds_alternative<bool>(data_);
}

bool Value::isNull() const {
    return std::holds_alternative<std::nullptr_t>(data_);
}

// Getters
const ValueType& Value::get() const {
    return data_;
}

const bool* Value::getAsBool() const {
    return std::get_if<bool>(&data_);
}

const double* Value::getAsNumber() const {
    return std::get_if<double>(&data_);
}

const std::string* Value::getAsString() const {
    return std::get_if<std::string>(&data_);
}

const Array* Value::getAsArray() const {
    return std::get_if<Array>(&data_);
}

const Object* Value::getAsObject() const {
    return std::get_if<Object>(&data_);
}

// Get mutable
ValueType& Value::get() {
    return data_;
}

bool* Value::getAsBool() {
    return std::get_if<bool>(&data_);
}

double* Value::getAsNumber() {
    return std::get_if<double>(&data_);
}

std::string* Value::getAsString() {
    return std::get_if<std::string>(&data_);
}

Array* Value::getAsArray() {
    return std::get_if<Array>(&data_);
}

Object* Value::getAsObject() {
    return std::get_if<Object>(&data_);
}

// Setters
void Value::set(std::nullptr_t) {
    data_ = nullptr;
}

void Value::set(bool data) {
    data_ = data;
}

void Value::set(double data) {
    data_ = data;
}

void Value::set(int data) {
    set(static_cast<double>(data));
}

void Value::set(std::string data) {
    data_ = std::move(data);
}

void Value::set(const char* data) {
    set(static_cast<std::string>(data));
}

void Value::set(Array data) {
    data_ = std::move(data);
}

void Value::set(Object data) {
    data_ = std::move(data);
}

} // namespace json
