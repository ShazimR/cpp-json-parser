#include "json/json.hpp"
#include "json/value.hpp"

#include <cassert>
#include <iostream>

int main() {
    json::Value person{json::Object{
        {"name", "Shazim\u00e9\u001bRahman"},
        {"age", 24},
        {"height", 1.75},
        {"some-double", -14343.100780087e-8},
        {"active", true},
        {"languages", json::Array{"C", "Go", "C++"}},
        {"just-obj", json::Value{}},
        {"garbage",
         json::Array{"some string", 10, -123e4, nullptr, false,
                     json::Object{{"games", json::Array{"cod", "bf", "ds3"}}}}},
    }};

    const auto* object = person.getAsObject();
    assert(object->at("name").getAsString()->compare(
               "Shazim\u00e9\u001bRahman") == 0);
    assert(json::stringify("Shazim\tRahman") == R"("Shazim\tRahman")");
    assert(json::stringify("Shazim\\tRahman") == R"("Shazim\\tRahman")");

    std::cout << json::stringify(person) << '\n';

    return 0;
}
