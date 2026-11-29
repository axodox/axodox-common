#pragma once
#include "JsonValue.h"
#include "Infrastructure/Concepts.h"
#include "Infrastructure/Time.h"
#include "Infrastructure/Uuid.h"

namespace Axodox::Json
{
  struct AXODOX_COMMON_API json_string : public json_value_container<std::string, json_type::string>
  {
    using json_value_container::json_value_container;
    using json_value::to_string;

    virtual bool is_default() const override;

    virtual void to_string(json_stream& stream) const override;
    static Infrastructure::value_ptr<json_string> from_string(std::string_view& text);
  };

  //Escapes the value for use inside a json string, the surrounding quotes are not included
  AXODOX_COMMON_API std::string json_escape_string(std::string_view value);

  //Reverses json_escape_string, the surrounding quotes must not be included, returns nullopt on invalid escape sequences
  AXODOX_COMMON_API std::optional<std::string> json_unescape_string(std::string_view text);

  template <>
  struct AXODOX_COMMON_API json_serializer<std::string>
  {
    static Infrastructure::value_ptr<json_value> to_json(const std::string& value);
    static bool from_json(const json_value* json, std::string& value);
    static bool is_default(const std::string& value);
  };

  template <typename value_t>
    requires (std::constructible_from<std::string, value_t> && !Infrastructure::supports_to_from_string<value_t>)
  struct json_serializer<value_t>
  {
    static Infrastructure::value_ptr<json_value> to_json(const value_t& value)
    {
      return Infrastructure::make_value<json_string>(std::string(value));
    }

    static bool is_default(const value_t& value)
    {
      return std::string(value).empty();
    }
  };

  template <Infrastructure::supports_to_from_string value_t>
  struct json_serializer<value_t>
  {
    static Infrastructure::value_ptr<json_value> to_json(const value_t& value)
    {
      return Infrastructure::make_value<json_string>(value.to_string());
    }

    static bool from_json(const json_value* json, value_t& value)
    {
      if (json->type() != json_type::string) return false;

      auto result = value_t::from_string(static_cast<const json_string*>(json)->value);
      if (result)
      {
        value = *result;
        return true;
      }
      else
      {
        return false;
      }
    }

    static bool is_default(const value_t& value)
    {
      //The type owns its string form, so ask it rather than guessing from the C++ value.
      return value.to_string().empty();
    }
  };

  //A uuid travels as its hyphenated hexadecimal string, such as "01234567-89ab-cdef-0123-456789abcdef".
  template <>
  struct AXODOX_COMMON_API json_serializer<Infrastructure::uuid>
  {
    static Infrastructure::value_ptr<json_value> to_json(const Infrastructure::uuid& value);
    static bool from_json(const json_value* json, Infrastructure::uuid& value);

    //The nil uuid, which is all zeros and is what a default constructed uuid holds.
    static bool is_default(const Infrastructure::uuid& value);
  };

  //Time points travel as RFC 3339 date-time strings in UTC, such as "2026-11-29T14:05:30.123Z".
  //Time points of other clocks or precisions can be converted to this one with std::chrono::clock_cast.
  template <>
  struct AXODOX_COMMON_API json_serializer<std::chrono::system_clock::time_point>
  {
    static Infrastructure::value_ptr<json_value> to_json(std::chrono::system_clock::time_point value);
    static bool from_json(const json_value* json, std::chrono::system_clock::time_point& value);

    //The epoch, which a value initialized time point holds.
    static bool is_default(std::chrono::system_clock::time_point value);
  };

  //Time points of other clocks and precisions, such as std::chrono::utc_time<std::chrono::milliseconds>, are
  //converted to and from the system clock. Both directions truncate to the coarser of the two precisions,
  //and a time outside the range of the type is rejected when reading.
  template <Infrastructure::calendar_time_point value_t>
  struct json_serializer<value_t>
  {
    using system_time_point = std::chrono::system_clock::time_point;
    using target_clock = typename value_t::clock;
    using target_duration = typename value_t::duration;

    static Infrastructure::value_ptr<json_value> to_json(const value_t& value)
    {
      auto time = std::chrono::floor<system_time_point::duration>(std::chrono::clock_cast<std::chrono::system_clock>(value));
      return json_serializer<system_time_point>::to_json(time);
    }

    static bool from_json(const json_value* json, value_t& value)
    {
      system_time_point time;
      if (!json_serializer<system_time_point>::from_json(json, time)) return false;

      //Check the range in floating point, which cannot overflow
      using range_duration = std::chrono::duration<double>;
      auto rangeTime = std::chrono::clock_cast<target_clock>(std::chrono::time_point_cast<range_duration>(time)).time_since_epoch();
      if (rangeTime < range_duration(target_duration::min()) || rangeTime > range_duration(target_duration::max())) return false;

      value = std::chrono::floor<target_duration>(std::chrono::clock_cast<target_clock>(time));
      return true;
    }

    static bool is_default(const value_t& value)
    {
      return value == value_t{};
    }
  };
}