#pragma once

#include <memory>
#include <string>

#include <jansson.h>

// Helpers over jansson. All of them accept null values, so a chain of lookups does not have to be
// checked at every step.
namespace json {

struct ValueDeleter {
   void operator()(json_t *value) const { json_decref(value); }
};

using ValuePointer = std::unique_ptr<json_t, ValueDeleter>;

// Returns nullptr when the text is not valid JSON.
ValuePointer parse(const std::string &text);

std::string serialize(const json_t *value);

// They return an empty value when the key is missing or has another type.
std::string readString(json_t *object, const char *key);
int readInteger(json_t *object, const char *key);
bool readBoolean(json_t *object, const char *key);

} // namespace json
