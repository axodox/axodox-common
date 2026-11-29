#include "common_includes.h"
#include "Time.h"

using namespace std;
using namespace std::chrono;

namespace
{
  constexpr int64_t power_of_ten(uint32_t exponent)
  {
    int64_t result = 1;
    for (uint32_t i = 0; i < exponent; i++) result *= 10;
    return result;
  }

  //The number of decimal digits which represent the ticks of the system clock exactly, 7 for 100 nanosecond ticks
  constexpr auto fraction_digits = hh_mm_ss<system_clock::duration>::fractional_width;
  using fraction_duration = duration<int64_t, ratio<1, power_of_ten(fraction_digits)>>;

  //Reads exactly the given number of digits, the value is unsigned so that from_chars rejects a sign
  bool try_read_number(string_view& text, size_t digits, unsigned& value)
  {
    if (text.size() < digits) return false;

    auto end = text.data() + digits;
    auto [last, error] = from_chars(text.data(), end, value);
    if (error != errc{} || last != end) return false;

    text.remove_prefix(digits);
    return true;
  }

  bool try_read_character(string_view& text, string_view characters)
  {
    if (text.empty() || characters.find(text[0]) == string_view::npos) return false;

    text.remove_prefix(1);
    return true;
  }
}

namespace Axodox::Infrastructure
{
  std::string to_string(std::chrono::system_clock::time_point value)
  {
    auto wholeSeconds = floor<seconds>(value);
    auto wholeDays = floor<days>(wholeSeconds);
    year_month_day date{ wholeDays };
    hh_mm_ss time{ wholeSeconds - wholeDays };

    auto result = format("{:04}-{:02}-{:02}T{:02}:{:02}:{:02}",
      int(date.year()), unsigned(date.month()), unsigned(date.day()),
      time.hours().count(), time.minutes().count(), time.seconds().count());

    if constexpr (fraction_digits > 0)
    {
      auto fraction = floor<fraction_duration>(value - wholeSeconds).count();
      if (fraction > 0)
      {
        auto digits = format(".{:0{}}", fraction, fraction_digits);
        result += digits.substr(0, digits.find_last_not_of('0') + 1);
      }
    }

    result += 'Z';
    return result;
  }

  std::optional<std::chrono::system_clock::time_point> try_parse_time_point(std::string_view text)
  {
    //Date and time
    unsigned yearValue, monthValue, dayValue, hourValue, minuteValue, secondValue;
    if (!try_read_number(text, 4, yearValue) || !try_read_character(text, "-")
      || !try_read_number(text, 2, monthValue) || !try_read_character(text, "-")
      || !try_read_number(text, 2, dayValue) || !try_read_character(text, "Tt ")
      || !try_read_number(text, 2, hourValue) || !try_read_character(text, ":")
      || !try_read_number(text, 2, minuteValue) || !try_read_character(text, ":")
      || !try_read_number(text, 2, secondValue)) return nullopt;

    year_month_day date{ year{ int(yearValue) }, month{ monthValue }, day{ dayValue } };
    if (!date.ok() || hourValue > 23 || minuteValue > 59 || secondValue > 60) return nullopt;

    //Fraction, digits beyond nanoseconds are dropped
    nanoseconds fraction{};
    if (try_read_character(text, "."))
    {
      auto digits = min(text.find_first_not_of("0123456789"), text.size());
      if (digits == 0) return nullopt;

      auto readDigits = min<size_t>(digits, 9);
      unsigned value;
      if (!try_read_number(text, readDigits, value)) return nullopt;
      text.remove_prefix(digits - readDigits);

      fraction = nanoseconds(value * power_of_ten(uint32_t(9 - readDigits)));
    }

    //Offset, a time without one is local to somewhere unknown, so it is rejected
    minutes offset{};
    if (!try_read_character(text, "Zz"))
    {
      if (text.empty() || (text[0] != '+' && text[0] != '-')) return nullopt;
      auto isNegative = text[0] == '-';
      text.remove_prefix(1);

      unsigned offsetHours, offsetMinutes;
      if (!try_read_number(text, 2, offsetHours) || !try_read_character(text, ":")
        || !try_read_number(text, 2, offsetMinutes)
        || offsetHours > 23 || offsetMinutes > 59) return nullopt;

      offset = hours(offsetHours) + minutes(offsetMinutes);
      if (isNegative) offset = -offset;
    }

    if (!text.empty()) return nullopt;

    //Days, hours and minutes may have 32 bit counts, which overflow in minutes for late years, so add up in seconds
    auto utcSeconds = sys_seconds(sys_days(date)) + hours(hourValue) + minutes(minuteValue) + seconds(secondValue) - offset;

    //A clock with fine ticks may not reach every year, the fraction is less than a second so leave room for one more
    using clock_duration = system_clock::duration;
    if (utcSeconds.time_since_epoch() < duration_cast<seconds>(clock_duration::min())
      || utcSeconds.time_since_epoch() >= duration_cast<seconds>(clock_duration::max())) return nullopt;

    return system_clock::time_point(utcSeconds) + floor<clock_duration>(fraction);
  }
}
