#pragma once
#include "JsonValue.h"
#include "JsonString.h"
#include "Infrastructure/Traits.h"
#include "Infrastructure/NamedEnum.h"

namespace Axodox::Json
{
  struct AXODOX_COMMON_API json_number : public json_value_container<double, json_type::number>
  {
    using json_value_container::json_value_container;
    using json_value::to_string;

    virtual bool is_default() const override;

    virtual void to_string(json_stream& stream) const override;
    static Infrastructure::value_ptr<json_number> from_string(std::string_view& text);
  };

  template <typename value_t>
    requires std::is_arithmetic_v<value_t>
  struct json_serializer<value_t>
  {
    static Infrastructure::value_ptr<json_value> to_json(value_t value)
    {
      return Infrastructure::make_value<json_number>(double(value));
    }

    static bool from_json(const json_value* json, value_t& value)
    {
      if (json && json->type() == json_type::number)
      {
        value = value_t(static_cast<const json_number*>(json)->value);
        return true;
      }
      else
      {
        return false;
      }
    }

    static bool is_default(value_t value)
    {
      return value == value_t{};
    }
  };

  //Durations travel as a number counting their own unit, so 1500ms is 1500 and 1.5s as a float duration is 1.5.
  //Json numbers are doubles, so counts beyond 2^53 lose precision. When reading an integral count, fractions are
  //truncated toward zero, and numbers the count cannot hold are rejected.
  template <typename value_t>
    requires Infrastructure::instantiation_of<value_t, std::chrono::duration>
  struct json_serializer<value_t>
  {
    using rep_t = typename value_t::rep;

    static Infrastructure::value_ptr<json_value> to_json(value_t value)
    {
      return Infrastructure::make_value<json_number>(double(value.count()));
    }

    static bool from_json(const json_value* json, value_t& value)
    {
      if (!json || json->type() != json_type::number) return false;

      auto number = static_cast<const json_number*>(json)->value;
      if constexpr (std::is_integral_v<rep_t>)
      {
        //The upper limit is exclusive, as the maximum of 64 bit integers rounds up to the next power of two as a double
        number = std::trunc(number);
        if (!(number >= double(std::numeric_limits<rep_t>::lowest()) && number < double(std::numeric_limits<rep_t>::max()) + 1.0)) return false;
      }

      value = value_t(rep_t(number));
      return true;
    }

    static bool is_default(value_t value)
    {
      return value == value_t::zero();
    }
  };

  template <typename value_t>
    requires std::is_enum_v<value_t>
  struct json_serializer<value_t>
  {
    static Infrastructure::value_ptr<json_value> to_json(value_t value)
    {
      if (Infrastructure::named_enum_serializer<value_t>::exists())
      {
        return Infrastructure::make_value<json_string>(Infrastructure::to_string(value));
      }
      else
      {
        return Infrastructure::make_value<json_number>(double(std::underlying_type_t<value_t>(value)));
      }
    }

    static bool from_json(const json_value* json, value_t& value)
    {
      if (json)
      {
        switch (json->type())
        {
        case json_type::number:
          value = value_t(std::underlying_type_t<value_t>(static_cast<const json_number*>(json)->value));
          return true;
        case json_type::string:
        {
          auto result = Infrastructure::try_parse<value_t>(static_cast<const json_string*>(json)->value);
          if (!result) return false;

          value = *result;
          return true;
        }
        default:
          return false;
        }
      }
      else
      {
        return false;
      }
    }

    static bool is_default(value_t value)
    {
      //Named enums travel as strings, but the default is still the zero valued enumerator,
      //not the empty string.
      return std::underlying_type_t<value_t>(value) == std::underlying_type_t<value_t>{};
    }
  };
}