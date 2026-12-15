// Keep the checks active in release builds too.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

#include "json/value.hpp"

#include <cstddef>
#include <string>
#include <variant>

namespace {

void test_default_and_null() {
    const json::Value empty{};
    assert(empty.isObject());
    assert(!empty.isNull());
    const json::Object* emptyVal{empty.getAsObject()};
    assert(emptyVal != nullptr);
    assert(emptyVal->empty());

    const json::Value null{nullptr};
    assert(null.isNull());
    assert(!null.getAsObject());
    assert(std::holds_alternative<std::nullptr_t>(null.get()));
}

void test_primitives() {
    const json::Value flag{false};
    assert(!flag.isNull());
    assert(flag.isBool());
    const bool* flagVal{flag.getAsBool()};
    assert(flagVal != nullptr);
    assert(*flagVal == false);

    const json::Value age{24};
    assert(!age.isNull());
    assert(age.isNumber());
    const double* ageVal{age.getAsNumber()};
    assert(ageVal != nullptr);
    assert(*ageVal == 24.0);

    const json::Value name{"Shazim\tRahman"};
    assert(!name.isNull());
    assert(name.isString());
    assert(!name.isBool());
    const std::string* nameVal{name.getAsString()};
    assert(nameVal != nullptr);
    assert(*nameVal == "Shazim\tRahman");
}

void test_nested_values() {
    const json::Value person{json::Object{
        {"name", "Shazim\tRahman"},
        {"languages", json::Array{"C", "Go", "C++"}},
    }};
    assert(person.getAsArray() == nullptr);

    const json::Object* object{person.getAsObject()};
    assert(object != nullptr);
    assert(*(object->at("name").getAsString()) == "Shazim\tRahman");

    const json::Array* languages{object->at("languages").getAsArray()};
    assert(languages != nullptr);
    assert(languages->size() == 3);
    assert(*(languages->at(2).getAsString()) == "C++");
}

void test_setters() {
    json::Value value;
    value.set(true);
    assert(!value.isNull());
    bool* boolLiteral{value.getAsBool()};
    assert(boolLiteral != nullptr);
    assert(*boolLiteral);

    value.set(1.75);
    assert(!value.isBool());
    assert(value.isNumber());
    double* doubleLiteral{value.getAsNumber()};
    assert(doubleLiteral != nullptr);
    assert(*doubleLiteral == 1.75);

    value.set(std::string{"hello"});
    assert(!value.isNumber());
    assert(value.isString());
    std::string* strObj{value.getAsString()};
    assert(strObj != nullptr);
    assert(*strObj == "hello");

    value.set(json::Array{42});
    assert(!value.isNumber());
    assert(value.isArray());
    json::Array* arr{value.getAsArray()};
    assert(arr != nullptr);
    assert(arr->size() == 1);
    double* num{arr->at(0).getAsNumber()};
    assert(num != nullptr);
    assert(*num == 42);

    value.set(json::Object{{"ready", true}});
    assert(!value.isArray());
    assert(value.isObject());
    json::Object* obj{value.getAsObject()};
    assert(obj != nullptr);
    bool* ready{obj->at("ready").getAsBool()};
    assert(ready != nullptr);
    assert(*ready);

    value.set(nullptr);
    assert(!value.isObject());
    assert(value.isNull());

    value.set("hello");
    assert(!value.isNull());
    assert(!value.isBool());
    assert(value.isString());
    std::string* cStr{value.getAsString()};
    assert(cStr != nullptr);
    assert(*cStr == "hello");

    value.set(42);
    assert(!value.isString());
    assert(value.isNumber());
    double* fromInt{value.getAsNumber()};
    assert(fromInt != nullptr);
    assert(*fromInt == 42);
}

void test_mutable_getters() {
    json::Value person{json::Object{
        {"name", "Shazim\tRahman"},
        {"languages", json::Array{"C", "Go", "C++"}},
    }};
    assert(person.getAsObject() != nullptr);

    json::Array* languages{person.getAsObject()->at("languages").getAsArray()};
    assert(languages != nullptr);
    assert(languages->size() == 3);

    languages->push_back(json::Value("Python"));
    assert(languages->size() == 4);

    json::Array* newLangs{person.getAsObject()->at("languages").getAsArray()};
    assert(newLangs != nullptr);
    assert(newLangs->size() == 4);
    assert(newLangs->at(3).getAsString()->compare("Python") == 0);
}

} // namespace

int main() {
    test_default_and_null();
    test_primitives();
    test_nested_values();
    test_setters();
    test_mutable_getters();
}
