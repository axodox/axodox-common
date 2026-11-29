#include "common_includes.h"
#include "JsonNumber.h"

using namespace Axodox::Infrastructure;
using namespace std;

namespace Axodox::Json
{
  bool json_number::is_default() const
  {
    return value == 0.0;
  }

  void json_number::to_string(json_stream& stream) const
  {
    if (isfinite(value))
    {
      //The shortest text which reads back as the same double, so every integer up to 2^53 is written exactly
      char buffer[32];
      auto result = to_chars(begin(buffer), end(buffer), value);
      stream.write(string_view(buffer, result.ptr));
    }
    else
    {
      stream.write("null");
    }
  }

  Infrastructure::value_ptr<json_number> json_number::from_string(std::string_view& text)
  {
    double number;
    auto result = from_chars(text.data(), text.data() + text.size(), number);
    if (result.ec == errc{})
    {
      text = text.substr(size_t(result.ptr - text.data()));
      return make_value<json_number>(number);
    }
    else
    {
      return nullptr;
    }
  }
}