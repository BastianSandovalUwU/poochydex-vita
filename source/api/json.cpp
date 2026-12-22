#include "json.h"

#include <cstdlib>

namespace json {

ValuePointer parse(const std::string &text)
{
   return ValuePointer(json_loadb(text.data(), text.size(), 0, nullptr));
}

std::string serialize(const json_t *value)
{
   char *text = json_dumps(value, JSON_COMPACT);
   if (!text) return "";
   const std::string serializedValue = text;
   std::free(text);
   return serializedValue;
}

std::string readString(json_t *object, const char *key)
{
   const char *value = json_string_value(json_object_get(object, key));
   return value ? value : "";
}

int readInteger(json_t *object, const char *key)
{
   return (int)json_integer_value(json_object_get(object, key));
}

bool readBoolean(json_t *object, const char *key)
{
   return json_is_true(json_object_get(object, key));
}

} // namespace json
