# cpp-json-parser

A JSON parser and serializer I'm building from scratch in C++20 to learn
recursive descent parsing, value semantics, and stream I/O.

## Planned API

The goal is to read a JSON document from a string or input stream, edit the
resulting value tree, and write it back to a string or output stream.

```cpp
#include <iostream>
#include "json/json.hpp"

int main() {
    auto config = json::parse(R"({"server":{"port":8080}})");
    config["server"]["port"] = 9000;
    std::cout << json::stringify(config) << '\n';
}
```

Expected output

```json
{"server":{"port":9000}}
```

## Roadmap

- [ ] Represent all six JSON types with `std::variant`.
- [ ] Serialize nested values and escape strings.
- [ ] Tokenize input and track line and column numbers.
- [ ] Parse objects, arrays, and primitive values using recursive descent.
- [ ] Test malformed input, Unicode escapes, and round trips.

For a round trip, parsing the serialized output should reproduce the same
JSON value, even if whitespace or object key order changes.

## References

- [RFC 8259 — The JSON Data Interchange Format](https://www.rfc-editor.org/rfc/rfc8259)
- [JSON syntax diagrams](https://www.json.org/json-en.html)
