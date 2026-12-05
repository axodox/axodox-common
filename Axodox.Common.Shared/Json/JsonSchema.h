#pragma once
#include "Infrastructure/VoidPtr.h"
#include "Infrastructure/NamedEnum.h"
#include "Infrastructure/Expected.h"
#include "Infrastructure/Text.h"
#include "JsonSerializer.h"

namespace Axodox::Json
{
#pragma region Type metadata
  template<typename value_t>
  struct json_type_metadata
  {
    using type = void;
  };

  //A converter changing the json form of a value declares the matching schema as json_schema_type,
  //otherwise the schema of the value type applies.
  template<typename value_t, typename converter_t>
  struct json_converter_metadata
  {
    using type = json_type_metadata<value_t>::type;
  };

  template<typename value_t, typename converter_t>
    requires requires { typename converter_t::json_schema_type; }
  struct json_converter_metadata<value_t, converter_t>
  {
    using type = converter_t::json_schema_type;
  };

  template<typename value_t, typename converter_t = json_serializer<value_t>>
  using json_schema_type = json_converter_metadata<value_t, converter_t>::type;

  struct json_object_schema_base
  { };

  template<typename schema_t, json_type type_v>
  struct json_type_schema : public json_object_schema_base
  {
    json_type type = type_v;
    //Members here cannot be aggregate initialized directly

    void populate_schema(json_object& /*schema*/) const
    {
      //Do nothing, shadow in derived classes for static dispatch
    }

    Infrastructure::value_ptr<json_value> to_json() const
    {
      auto result = Infrastructure::make_value<json_object>();
      if (type != json_type::null) result->set_value("type", Infrastructure::to_string(type));
      static_cast<const schema_t*>(this)->populate_schema(*result.get());
      return result;
    }

    //Checks a json value against the schema, the error is the reason it does not match.
    Infrastructure::expected<> validate(const json_value& value) const
    {
      if (type != json_type::null && value.type() != type) return Infrastructure::format_unexpected("Must be a {}.", Infrastructure::to_string(type));

      return static_cast<const schema_t*>(this)->validate_value(value);
    }

    Infrastructure::expected<> validate_value(const json_value& /*value*/) const
    {
      //Accept any value of the type, shadow in derived classes for static dispatch
      return {};
    }
  };
#pragma endregion

#pragma region Object description
  template<typename object_t>
  class json_object_descriptor;

  template<typename value_t>
  struct json_object_schema;

  template<typename value_t, typename converter_t = json_serializer<value_t>>
    requires json_converter<converter_t, value_t>
  struct json_property_options
  {
    //Unset serializes the property always without marking it required in the schema,
    //true serializes it always and marks it required, false omits it when it is default.
    std::optional<bool> is_required = std::nullopt;
    json_schema_type<value_t, converter_t> schema = {};
    converter_t converter = {};
  };

  class json_property_descriptor_base
  {
  public:
    json_type type() const { return _type; }
    const char* name() const { return _name; }
    std::optional<bool> is_required() const { return _is_required; }

    Infrastructure::value_ptr<json_value> to_json(const void* object) const
    {
      return _serialize(object);
    }

    bool from_json(void* object, const json_value* json) const
    {
      return _deserialize(object, json);
    }

    bool is_default(const void* object) const
    {
      return _is_default(object);
    }

    const json_object_schema_base* schema() const
    {
      return static_cast<const json_object_schema_base*>(_schema.get());
    }

    Infrastructure::value_ptr<json_value> to_json_schema() const
    {
      return _describe(_schema.get());
    }

    Infrastructure::expected<> validate(const json_value& value) const
    {
      return _validate(_schema.get(), value);
    }

  protected:
    //Storage-only constructor; users go through json_property_descriptor<object_t> which enforces
    //the field's owner type at compile time. The void*-erased lambdas assume the field's owner
    //sits at offset 0 of whichever object_t is later passed in (single-inheritance hierarchies).
    template<typename object_t, typename value_t, typename converter_t = json_serializer<value_t>>
      requires json_converter<converter_t, value_t>
    json_property_descriptor_base(value_t object_t::* field, const char* name, std::optional<bool> is_required = std::nullopt, const json_schema_type<value_t, converter_t>& schema = {}, converter_t /*converter*/ = {}) :
      _type(schema.type),
      _name(name),
      _is_required(is_required),
      _serialize([=](const void* object) { return converter_t::to_json(static_cast<const object_t*>(object)->*field); }),
      _deserialize([=](void* object, const json_value* json) { return converter_t::from_json(json, static_cast<object_t*>(object)->*field); }),
      _is_default([=](const void* object) { return converter_t::is_default(static_cast<const object_t*>(object)->*field); }),
      _describe([](const void* schema) { return static_cast<const json_schema_type<value_t, converter_t>*>(schema)->to_json(); }),
      _validate([](const void* schema, const json_value& value) { return static_cast<const json_schema_type<value_t, converter_t>*>(schema)->validate(value); }),
      _schema(schema)
    { }

  private:
    json_type _type;
    const char* _name;
    std::optional<bool> _is_required;
    std::function<Infrastructure::value_ptr<json_value>(const void*)> _serialize;
    std::function<bool(void*, const json_value*)> _deserialize;
    std::function<bool(const void*)> _is_default;
    std::function<Infrastructure::value_ptr<json_value>(const void*)> _describe;
    std::function<Infrastructure::expected<>(const void*, const json_value&)> _validate;
    Infrastructure::void_ptr _schema;
  };

  template<typename object_t>
  class json_property_descriptor : public json_property_descriptor_base
  {
  public:
    template<typename value_t, typename converter_t = json_serializer<value_t>>
      requires json_converter<converter_t, value_t>
    json_property_descriptor(value_t object_t::* field, const char* name, const json_property_options<value_t, converter_t>& options = {}) :
      json_property_descriptor_base(field, name, options.is_required, options.schema, options.converter)
    { }

    //A converter cannot be deduced from a braced property option list, so it is given on its own and
    //the remaining options follow it.
    template<typename value_t, typename converter_t>
      requires json_converter<converter_t, value_t>
    json_property_descriptor(value_t object_t::* field, const char* name, converter_t converter, const json_property_options<value_t, converter_t>& options = {}) :
      json_property_descriptor_base(field, name, options.is_required, options.schema, converter)
    { }
  };

  struct json_object_options
  {
    const char* name = nullptr;
    const char* description = nullptr;
    const char* type_discriminator = nullptr;
  };

  template<typename object_t>
  concept described_json_object = requires { { object_t::json_description.properties() } -> std::convertible_to<const std::vector<json_property_descriptor_base>&>; };

  template<typename object_t>
  class json_object_descriptor : public json_object_schema<object_t>
  {
    template<typename other_t> friend class json_object_descriptor;

  public:
    using json_object_schema<object_t>::description;

    std::type_index index() const { return _index; }
    const char* name() const { return _name; }
    const char* type_discriminator() const { return _type_discriminator; }
    const std::vector<json_property_descriptor_base>& properties() const { return _properties; }
    const std::unordered_map<std::type_index, json_object_descriptor*>& base_descriptors() const { return _base_descriptors; }
    const std::unordered_map<std::type_index, json_object_descriptor*>& derived_descriptors() const { return _derived_descriptors; }
    Infrastructure::value_ptr<object_t> instantiate() const { return _instantiate ? _instantiate() : nullptr; }

    template<typename base_t>
    static json_object_descriptor create(const json_object_options& options = {},
      std::initializer_list<json_property_descriptor<object_t>> properties = {})
    {
      json_object_descriptor result;
      result._name = options.name;
      result.description = options.description;
      result._type_discriminator = options.type_discriminator;
      result._instantiate = []() -> Infrastructure::value_ptr<object_t> { return Infrastructure::make_value<object_t>(); };

      if constexpr (described_json_object<base_t>)
      {
        //We rely on the base subobject sitting at offset 0 in object_t (single inheritance from base_t,
        //and base_t itself reachable through a chain of zero-offset bases). Multiple inheritance, or any
        //setup that places base_t at a non-zero offset, would break the void*-erased property lambdas.
        constexpr auto sample = std::uintptr_t{ alignof(object_t) };
        if (reinterpret_cast<std::uintptr_t>(static_cast<base_t*>(reinterpret_cast<object_t*>(sample))) != sample)
        {
          throw std::logic_error(std::format("JSON object descriptor for '{}' requires base '{}' at offset 0; multiple inheritance is not supported.", result._name, base_t::json_description._name));
        }

        //A derived type keeps the discriminator of its base unless it sets its own, so that a
        //hierarchy is described consistently without repeating the setting on every member.
        if (!result._type_discriminator) result._type_discriminator = base_t::json_description._type_discriminator;

        add_derived(reinterpret_cast<json_object_descriptor*>(&base_t::json_description), &object_t::json_description);

        result._properties.reserve(properties.size() + base_t::json_description._properties.size());
        result._properties.insert(result._properties.end(), base_t::json_description._properties.begin(), base_t::json_description._properties.end());
      }

      if (!result._type_discriminator) result._type_discriminator = "$type";

      result._properties.insert(result._properties.end(), properties.begin(), properties.end());
      return result;
    }

  private:
    std::type_index _index = std::type_index(typeid(object_t));
    const char* _name = nullptr;
    std::vector<json_property_descriptor_base> _properties;
    const char* _type_discriminator = nullptr;
    std::unordered_map<std::type_index, json_object_descriptor*> _base_descriptors;
    std::unordered_map<std::type_index, json_object_descriptor*> _derived_descriptors;
    Infrastructure::value_ptr<object_t>(*_instantiate)() = nullptr;

    //Properties which are explicitly not required are left out while they hold their default
    //value. Required and unspecified ones are always serialized.
    static bool is_property_omitted(const json_property_descriptor_base& property, const object_t& object)
    {
      return property.is_required() == false && property.is_default(&object);
    }

    static void add_derived(json_object_descriptor* base, json_object_descriptor* derived)
    {
      for (auto& [_, existing] : base->_derived_descriptors)
      {
        if (existing != derived && std::string_view(existing->_name) == derived->_name)
        {
          throw std::logic_error(std::format("Duplicate JSON object descriptor name '{}' under base '{}'.", derived->_name, base->_name));
        }
      }

      for (auto [index, indirectBase] : base->_base_descriptors)
      {
        add_derived(indirectBase, derived);
      }

      derived->_base_descriptors[base->_index] = base;
      base->_derived_descriptors[derived->_index] = derived;
    }

  public:
    using json_object_schema<object_t>::to_json;

    void to_json(const object_t& object, json_object* json) const
    {
      for (auto& property : _properties)
      {
        if (is_property_omitted(property, object)) continue;

        json->set_value(property.name(), property.to_json(&object));
      }
    }

    bool is_default(const object_t& object) const
    {
      //An object serializes to an empty object exactly when every one of its properties is
      //omitted, so this answers the question without building the json.
      return std::ranges::all_of(_properties, [&](const json_property_descriptor_base& property) { return is_property_omitted(property, object); });
    }

    const json_property_descriptor_base* find_property(std::string_view name) const
    {
      auto it = std::ranges::find_if(_properties, [&](const json_property_descriptor_base& property) { return property.name() == name; });
      return it != _properties.end() ? &*it : nullptr;
    }

    template<typename value_t>
      requires Infrastructure::is_pointing<value_t>&& std::convertible_to<Infrastructure::pointed_t<value_t>*, object_t*>
    Infrastructure::value_ptr<json_value> to_json(const value_t& object) const
    {
      if (!object) return Infrastructure::make_value<json_null>();

      auto result = Infrastructure::make_value<json_object>();
      result->set_value(_type_discriminator, _name);
      to_json(*object, result.get());
      return result;
    }

    //On a property failure, returns the reason and leaves the object partially mutated; caller should treat the value as invalid.
    Infrastructure::expected<> from_json(object_t& object, const json_value* json) const
    {
      if (!json || json->type() != json_type::object) return Infrastructure::unexpected("Expected a JSON object.");

      auto jsonObject = static_cast<const json_object*>(json);
      for (auto& property : _properties)
      {
        json_value* jsonValue;
        if (jsonObject->try_get_value(property.name(), jsonValue))
        {
          if (!property.from_json(&object, jsonValue)) return Infrastructure::format_unexpected("Could not parse property '{}'.", property.name());
        }
        else if (property.is_required() == true)
        {
          return Infrastructure::format_unexpected("Missing required property '{}'.", property.name());
        }
      }

      return {};
    }

    template<typename result_t>
      requires requires(Infrastructure::value_ptr<object_t> o, result_t r) { r = std::move(o); }
    Infrastructure::expected<> from_json(const json_value* json, result_t& result) const
    {
      if (!json) return Infrastructure::unexpected("Expected a JSON value.");
      if (json->type() == json_type::null)
      {
        result.reset();
        return {};
      }

      if (json->type() != json_type::object) return Infrastructure::unexpected("Expected a JSON object.");
      auto object = static_cast<const json_object*>(json);

      auto description = this;

      std::string type;
      if (object->try_get_value<std::string>(_type_discriminator, type) && type != _name)
      {
        auto it = std::ranges::find_if(_derived_descriptors, [&type](const auto& value) { return value.second->_name == type; });
        if (it == _derived_descriptors.end()) return Infrastructure::format_unexpected("Unknown derived type '{}'.", type);
        description = it->second;
      }

      result = description->_instantiate();
      return description->from_json(*result, json);
    }
  };

  template<typename object_t, typename base_t = void>
  json_object_descriptor<object_t> describe_json_object(
    std::initializer_list<json_property_descriptor<object_t>> properties)
  {
    return json_object_descriptor<object_t>::template create<base_t>({}, properties);
  }

  template<typename object_t, typename base_t = void>
  json_object_descriptor<object_t> describe_json_object(
    const char* description,
    std::initializer_list<json_property_descriptor<object_t>> properties)
  {
    json_object_options options{
      .description = description
    };
    return json_object_descriptor<object_t>::template create<base_t>(options, properties);
  }

  template<typename object_t, typename base_t = void>
  json_object_descriptor<object_t> describe_json_object(
    const char* name,
    const char* description,
    std::initializer_list<json_property_descriptor<object_t>> properties)
  {
    json_object_options options{
      .name = name,
      .description = description
    };
    return json_object_descriptor<object_t>::template create<base_t>(options, properties);
  }

  template<typename object_t, typename base_t = void>
  json_object_descriptor<object_t> describe_json_object(
    const json_object_options& options,
    std::initializer_list<json_property_descriptor<object_t>> properties)
  {
    return json_object_descriptor<object_t>::template create<base_t>(options, properties);
  }
#pragma endregion

#pragma region Type specific schemas
  struct json_any_schema : public json_type_schema<json_any_schema, json_type::null>
  {
    const char* description = nullptr;

    Infrastructure::value_ptr<json_value> to_json() const
    {
      auto result = Infrastructure::make_value<json_object>();
      if (description) result->set_value("description", description);
      return result;
    }
  };

  struct json_number_schema : public json_type_schema<json_number_schema, json_type::number>
  {
    const char* description = nullptr;
    std::optional<double> minimum;
    std::optional<double> maximum;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);
      if (minimum) schema.set_value("minimum", *minimum);
      if (maximum) schema.set_value("maximum", *maximum);
    }

    Infrastructure::expected<> validate_value(const json_value& value) const
    {
      auto number = static_cast<const json_number&>(value).value;
      if (minimum && maximum && (number < *minimum || number > *maximum)) return Infrastructure::format_unexpected("Must be between {} and {}.", *minimum, *maximum);
      if (minimum && number < *minimum) return Infrastructure::format_unexpected("Must be at least {}.", *minimum);
      if (maximum && number > *maximum) return Infrastructure::format_unexpected("Must be at most {}.", *maximum);
      return {};
    }
  };

  struct json_boolean_schema : public json_type_schema<json_boolean_schema, json_type::boolean>
  {
    const char* description = nullptr;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);
    }
  };

  template<typename enum_t>
    requires Infrastructure::is_named_enum<enum_t>
  struct json_named_enum_schema : public json_type_schema<json_named_enum_schema<enum_t>, json_type::string>
  {
    const char* description = nullptr;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);

      auto values = std::vector<std::string>();
      for (auto& value : Infrastructure::enum_values<enum_t>())
      {
        values.push_back(std::string(value.name));
      }
      schema.set_value("enum", values);
    }

    Infrastructure::expected<> validate_value(const json_value& value) const
    {
      if (Infrastructure::try_parse<enum_t>(static_cast<const json_string&>(value).value)) return {};

      std::string names;
      for (auto& item : Infrastructure::enum_values<enum_t>())
      {
        if (!names.empty()) names += ", ";
        names += item.name;
      }
      return Infrastructure::format_unexpected("Must be one of: {}.", names);
    }
  };

  template<typename enum_t>
    requires (!Infrastructure::is_named_enum<enum_t>) && std::is_enum_v<enum_t>
  struct json_numeric_enum_schema : public json_type_schema<json_numeric_enum_schema<enum_t>, json_type::number>
  {
    const char* description = nullptr;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);
    }
  };

  struct json_string_schema : public json_type_schema<json_string_schema, json_type::string>
  {
    const char* description = nullptr;
    const char* pattern = nullptr;
    const char* format = nullptr;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);
      if (pattern) schema.set_value("pattern", pattern);
      if (format) schema.set_value("format", format);
    }

    Infrastructure::expected<> validate_value(const json_value& value) const
    {
      if (pattern && !std::regex_search(static_cast<const json_string&>(value).value, std::regex(pattern))) return Infrastructure::format_unexpected("Must match the pattern {}.", pattern);
      return {};
    }
  };

  //A time point, written as an RFC 3339 date-time string such as 2026-11-29T14:05:30Z.
  struct json_date_time_schema : public json_type_schema<json_date_time_schema, json_type::string>
  {
    const char* description = nullptr;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);
      schema.set_value("format", "date-time");
    }

    Infrastructure::expected<> validate_value(const json_value& value) const
    {
      if (Infrastructure::try_parse_time_point(static_cast<const json_string&>(value).value)) return {};
      return Infrastructure::unexpected("Must be an RFC 3339 date-time, such as 2026-11-29T14:05:30Z.");
    }
  };

  //A uuid, written as its hyphenated hexadecimal string such as 01234567-89ab-cdef-0123-456789abcdef.
  struct json_uuid_schema : public json_type_schema<json_uuid_schema, json_type::string>
  {
    const char* description = nullptr;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);
      schema.set_value("format", "uuid");
    }

    Infrastructure::expected<> validate_value(const json_value& value) const
    {
      if (Infrastructure::uuid::from_string(static_cast<const json_string&>(value).value)) return {};
      return Infrastructure::unexpected("Must be a UUID, such as 01234567-89ab-cdef-0123-456789abcdef.");
    }
  };

  //Binary data, written as a standard (RFC 4648) base64 string.
  struct json_base64_schema : public json_type_schema<json_base64_schema, json_type::string>
  {
    const char* description = nullptr;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);
      schema.set_value("contentEncoding", "base64");
    }

    Infrastructure::expected<> validate_value(const json_value& value) const
    {
      std::vector<uint8_t> data;
      if (Infrastructure::try_decode_base64(static_cast<const json_string&>(value).value, data)) return {};
      return Infrastructure::unexpected("Must be base64 encoded data.");
    }
  };

  template<typename item_t>
  struct json_array_schema : public json_type_schema<json_array_schema<item_t>, json_type::array>
  {
    const char* description = nullptr;
    std::optional<int32_t> min_items;
    std::optional<int32_t> max_items;
    json_schema_type<item_t> items;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);
      if (min_items) schema.set_value("minItems", *min_items);
      if (max_items) schema.set_value("maxItems", *max_items);

      schema.set_value("items", items.to_json());
    }

    Infrastructure::expected<> validate_value(const json_value& value) const
    {
      auto& values = static_cast<const json_array&>(value).value;
      if (min_items && int32_t(values.size()) < *min_items) return Infrastructure::format_unexpected("Must have at least {} items.", *min_items);
      if (max_items && int32_t(values.size()) > *max_items) return Infrastructure::format_unexpected("Must have at most {} items.", *max_items);

      for (size_t index = 0; index < values.size(); index++)
      {
        if (!values[index]) return Infrastructure::format_unexpected("Item {} is missing.", index);

        auto result = items.validate(*values[index]);
        if (!result) return Infrastructure::format_unexpected("Item {}: {}", index, result.error());
      }

      return {};
    }
  };

  //A map is an object whose property names are its keys, and whose values share one schema.
  //A map keyed by strings takes any property names, one keyed by a named enum the names of the enum.
  template<typename value_t, typename key_t = std::string>
  struct json_map_schema : public json_type_schema<json_map_schema<value_t, key_t>, json_type::object>
  {
    const char* description = nullptr;
    std::optional<int32_t> min_properties;
    std::optional<int32_t> max_properties;
    json_schema_type<value_t> values;
    json_schema_type<key_t> keys;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);
      if (min_properties) schema.set_value("minProperties", *min_properties);
      if (max_properties) schema.set_value("maxProperties", *max_properties);

      schema.set_value("propertyNames", keys.to_json());
      schema.set_value("additionalProperties", values.to_json());
    }

    Infrastructure::expected<> validate_value(const json_value& value) const
    {
      auto& properties = static_cast<const json_object&>(value).value;
      if (min_properties && int32_t(properties.size()) < *min_properties) return Infrastructure::format_unexpected("Must have at least {} properties.", *min_properties);
      if (max_properties && int32_t(properties.size()) > *max_properties) return Infrastructure::format_unexpected("Must have at most {} properties.", *max_properties);

      for (auto& [key, item] : properties)
      {
        auto keyResult = keys.validate(json_string{ key });
        if (!keyResult) return Infrastructure::format_unexpected("'{}' is not a valid key: {}", key, keyResult.error());

        if (!item) return Infrastructure::format_unexpected("'{}' is missing.", key);

        auto result = values.validate(*item);
        if (!result) return Infrastructure::format_unexpected("'{}': {}", key, result.error());
      }

      return {};
    }
  };

  //An optional is its value or null, so its schema is the value's schema with null added to its type.
  template<typename value_t>
  struct json_optional_schema : public json_type_schema<json_optional_schema<value_t>, json_type::null>
  {
    const char* description = nullptr;
    json_schema_type<value_t> value;

    void populate_schema(json_object& schema) const
    {
      auto valueSchema = value.to_json();
      for (auto& [key, item] : static_cast<json_object&>(*valueSchema).value)
      {
        schema.set_value(key.c_str(), std::move(item));
      }

      json_value* type;
      if (schema.try_get_value("type", type) && type->type() == json_type::string)
      {
        auto typeName = static_cast<json_string*>(type)->value;
        schema.set_value("type", std::vector<std::string>{ typeName, "null" });
      }

      if (description) schema.set_value("description", description);
    }

    Infrastructure::expected<> validate_value(const json_value& json) const
    {
      if (json.type() == json_type::null) return {};

      return value.validate(json);
    }
  };

  template<typename object_t>
  struct json_object_schema : public json_type_schema<json_object_schema<object_t>, json_type::object>
  {
    const char* description = nullptr;

    void populate_schema(json_object& schema) const
    {
      if (description) schema.set_value("description", description);

      auto required = Infrastructure::make_value<json_array>();
      if constexpr (described_json_object<object_t>)
      {
        const json_object_descriptor<object_t>& objectDescription = object_t::json_description;

        if (!description && objectDescription.description) schema.set_value("description", objectDescription.description);

        auto properties = Infrastructure::make_value<json_object>();
        properties->value.reserve(objectDescription.properties().size());
        for (auto& property : objectDescription.properties())
        {
          properties->set_value(property.name(), property.to_json_schema());

          //Only an explicit true marks the property required, an unset flag does not.
          if (property.is_required() == true)
          {
            required->value.push_back(Infrastructure::make_value<json_string>(property.name()));
          }
        }
        schema.set_value("properties", Infrastructure::value_ptr<json_value>(std::move(properties)));
      }

      if (!required->value.empty()) schema.set_value("required", Infrastructure::value_ptr<json_value>(std::move(required)));
    }

    //Properties which are not required may also be null.
    Infrastructure::expected<> validate_value(const json_value& value) const
    {
      if constexpr (described_json_object<object_t>)
      {
        auto& object = static_cast<const json_object&>(value);
        for (auto& property : object_t::json_description.properties())
        {
          json_value* item;
          if (!object.try_get_value(property.name(), item) || !item)
          {
            if (property.is_required() == true) return Infrastructure::format_unexpected("'{}' is required.", property.name());
            continue;
          }

          if (item->type() == json_type::null && property.is_required() != true) continue;

          auto result = property.validate(*item);
          if (!result) return Infrastructure::format_unexpected("'{}': {}", property.name(), result.error());
        }
      }

      return {};
    }
  };
#pragma endregion

#pragma region Type metadata specializations
  template<>
  struct json_type_metadata<Infrastructure::value_ptr<json_value>>
  {
    using type = json_any_schema;
  };

  template<>
  struct json_type_metadata<bool>
  {
    using type = json_boolean_schema;
  };

  template<typename value_t>
    requires std::is_arithmetic_v<value_t>
  struct json_type_metadata<value_t>
  {
    using type = json_number_schema;
  };

  template<>
  struct json_type_metadata<std::string>
  {
    using type = json_string_schema;
  };

  //Types which own their string form travel as strings, a pattern or format can be given in the property schema
  template<Infrastructure::supports_to_from_string value_t>
  struct json_type_metadata<value_t>
  {
    using type = json_string_schema;
  };

  template<>
  struct json_type_metadata<Infrastructure::uuid>
  {
    using type = json_uuid_schema;
  };

  template<typename value_t>
  struct json_type_metadata<std::vector<value_t>>
  {
    using type = json_array_schema<value_t>;
  };

  template<>
  struct json_type_metadata<std::vector<uint8_t>>
  {
    using type = json_base64_schema;
  };

  template<>
  struct json_type_metadata<json_array>
  {
    using type = json_array_schema<Infrastructure::value_ptr<json_value>>;
  };

  template<json_map value_t>
  struct json_type_metadata<value_t>
  {
    using type = json_map_schema<typename value_t::mapped_type, typename value_t::key_type>;
  };

  template<typename value_t>
    requires (!described_json_object<value_t>) && std::derived_from<value_t, json_object_base>
  struct json_type_metadata<value_t>
  {
    using type = json_object_schema<value_t>;
  };

  template<typename value_t>
    requires described_json_object<value_t> && (!std::derived_from<value_t, json_object_base>)
  struct json_type_metadata<value_t>
  {
    using type = json_object_schema<value_t>;
  };

  template<>
  struct json_type_metadata<json_object>
  {
    using type = json_object_schema<json_object>;
  };

  template<typename value_t>
    requires Infrastructure::is_named_enum<value_t>
  struct json_type_metadata<value_t>
  {
    using type = json_named_enum_schema<value_t>;
  };

  template<typename value_t>
    requires (!Infrastructure::is_named_enum<value_t>) && std::is_enum_v<value_t>
  struct json_type_metadata<value_t>
  {
    using type = json_numeric_enum_schema<value_t>;
  };

  template<Infrastructure::instantiation_of<std::optional> value_t>
  struct json_type_metadata<value_t>
  {
    using type = json_optional_schema<typename value_t::value_type>;
  };

  template<Infrastructure::instantiation_of<std::chrono::duration> value_t>
  struct json_type_metadata<value_t>
  {
    using type = json_number_schema;
  };

  template<Infrastructure::calendar_time_point value_t>
  struct json_type_metadata<value_t>
  {
    using type = json_date_time_schema;
  };
#pragma endregion

#pragma region Serialization extensions
  template <typename value_t>
    requires described_json_object<value_t>
  struct json_serializer<value_t>
  {
    static json_object_descriptor<value_t>* get_type_description(const value_t& value)
    {
      auto id = std::type_index(typeid(value));
      json_object_descriptor<value_t>* result = &value_t::json_description;
      if (result->index() != id)
      {
        result = result->derived_descriptors().at(id);
      }
      return result;
    }

    static Infrastructure::value_ptr<json_value> to_json(const value_t& value, const std::function<void(json_object*)>& initializer = nullptr)
    {
      auto result = Infrastructure::make_value<json_object>();

      if (initializer)
      {
        initializer(result.get());
      }

      auto description = get_type_description(value);
      description->to_json(value, result.get());

      return result;
    }

    static bool from_json(const json_value* json, value_t& value)
    {
      if (!json || json->type() != json_type::object) return false;

      auto description = get_type_description(value);
      auto jsonObject = static_cast<const json_object*>(json);
      return bool(description->from_json(value, jsonObject));
    }

    static bool is_default(const value_t& value)
    {
      //A nested object contributes nothing when all of its properties are omitted. The
      //descriptor can tell without building the json.
      return get_type_description(value)->is_default(value);
    }
  };

  template <typename value_t>
    requires Infrastructure::is_pointing<value_t>&& described_json_object<Infrastructure::pointed_t<value_t>>
  struct json_serializer<value_t>
  {
    using object_t = Infrastructure::pointed_t<value_t>;

    static Infrastructure::value_ptr<json_value> to_json(const value_t& value)
    {
      return json_serializer<object_t>::get_type_description(*value)->to_json(value);
    }

    static bool from_json(const json_value* json, value_t& value)
    {
      return bool(object_t::json_description.from_json(json, value));
    }

    static bool is_default(const value_t& value)
    {
      //An empty pointer serializes to null.
      return !value;
    }
  };
#pragma endregion
}