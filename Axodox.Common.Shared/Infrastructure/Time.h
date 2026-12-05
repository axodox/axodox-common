#pragma once
#include "common_includes.h"
#include "Concepts.h"

namespace Axodox::Infrastructure
{
  //A time point which can be placed on the calendar, that is one of a clock convertible to the system clock,
  //such as the system, UTC or file clock. The steady clock and local time have no fixed relation to UTC.
  template<typename T>
  concept calendar_time_point = instantiation_of<T, std::chrono::time_point>
    && requires(const T & value) { std::chrono::clock_cast<std::chrono::system_clock>(value); };

  //Writes the time in UTC as an RFC 3339 date-time, which is the usual form of time points on the web,
  //such as 2026-11-29T14:05:30.123Z. The fraction is written with as few digits as represent it exactly,
  //so it is left out for whole seconds and has at most as many digits as the precision of the clock.
  AXODOX_COMMON_API std::string to_string(std::chrono::system_clock::time_point value);

  //Reads an RFC 3339 date-time, such as 2026-11-29T14:05:30.123+01:00. The date and time may be separated
  //by 'T', 't' or a space, the offset is 'Z', 'z' or +-hh:mm, and the fraction may have any number of digits,
  //those finer than the precision of the clock are truncated. A leap second is read as the first second of
  //the next minute. Empty when the text is not a date-time with an offset, or the clock cannot represent it.
  AXODOX_COMMON_API std::optional<std::chrono::system_clock::time_point> try_parse_time_point(std::string_view text);
}
