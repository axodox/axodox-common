#include "common_includes.h"
#include "Include/Axodox.Infrastructure.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Axodox::Infrastructure;
using namespace std;
using namespace std::chrono;

namespace
{
  //2026-11-29T14:05:30Z
  const system_clock::time_point sample_time = sys_days{ 2026y / November / 29 } + 14h + 5min + 30s;

  system_clock::time_point parse(string_view text)
  {
    auto result = try_parse_time_point(text);
    Assert::IsTrue(result.has_value(), (L"could not parse " + wstring(text.begin(), text.end())).c_str());
    return *result;
  }

  void assert_rejected(string_view text)
  {
    Assert::IsFalse(try_parse_time_point(text).has_value(), (L"accepted " + wstring(text.begin(), text.end())).c_str());
  }
}

namespace Axodox::Common::Tests
{
  TEST_CLASS(TimeTests)
  {
  public:
    TEST_METHOD(TestFormatsWithTheShortestExactFraction)
    {
      Assert::AreEqual<string>("2026-11-29T14:05:30Z", to_string(sample_time));
      Assert::AreEqual<string>("2026-11-29T14:05:30.123Z", to_string(sample_time + 123ms));
      Assert::AreEqual<string>("2026-11-29T14:05:30.12Z", to_string(sample_time + 120ms));
      Assert::AreEqual<string>("2026-11-29T14:05:30.000123Z", to_string(sample_time + 123us));
      Assert::AreEqual<string>("2026-11-29T14:05:30.0000001Z", to_string(sample_time + system_clock::duration(1)), L"a single tick of the clock");
      Assert::AreEqual<string>("2026-11-29T00:00:00Z", to_string(sys_days{ 2026y / November / 29 }));
    }

    TEST_METHOD(TestFormatsTimesBeforeTheEpoch)
    {
      Assert::AreEqual<string>("1969-12-31T23:59:59Z", to_string(system_clock::time_point(-1s)));
      Assert::AreEqual<string>("1969-12-31T23:59:59.999Z", to_string(system_clock::time_point(-1ms)));
      Assert::AreEqual<string>("0001-01-01T00:00:00Z", to_string(sys_days{ 1y / January / 1 }));
    }

    TEST_METHOD(TestParsesUtc)
    {
      Assert::IsTrue(sample_time == parse("2026-11-29T14:05:30Z"));
      Assert::IsTrue(sample_time + 123ms == parse("2026-11-29T14:05:30.123Z"));
    }

    TEST_METHOD(TestParsesOffsets)
    {
      Assert::IsTrue(sample_time == parse("2026-11-29T15:05:30+01:00"));
      Assert::IsTrue(sample_time == parse("2026-11-29T08:35:30-05:30"));
      Assert::IsTrue(sample_time == parse("2026-11-30T00:05:30+10:00"), L"offset crossing the date");
      Assert::IsTrue(sample_time == parse("2026-11-29T14:05:30-00:00"));
    }

    TEST_METHOD(TestParsesLowercaseAndSpaceSeparator)
    {
      Assert::IsTrue(sample_time == parse("2026-11-29t14:05:30z"));
      Assert::IsTrue(sample_time == parse("2026-11-29 14:05:30Z"));
    }

    TEST_METHOD(TestParsesFractionsOfAnyLength)
    {
      Assert::IsTrue(sample_time + 100ms == parse("2026-11-29T14:05:30.1Z"));
      Assert::IsTrue(sample_time + 123ms == parse("2026-11-29T14:05:30.123000000000Z"));
    }

    TEST_METHOD(TestParseTruncatesToThePrecisionOfTheClock)
    {
      Assert::IsTrue(sample_time + 1234567 * system_clock::duration(1) == parse("2026-11-29T14:05:30.123456789Z"));
      Assert::IsTrue(system_clock::time_point(-1s) == parse("1969-12-31T23:59:59.00000001Z"), L"truncation before the epoch");
    }

    TEST_METHOD(TestParsesLeapSecondAsTheNextMinute)
    {
      Assert::IsTrue(sys_days{ 2017y / January / 1 } == parse("2016-12-31T23:59:60Z"));
    }

    TEST_METHOD(TestRejectsMalformedText)
    {
      assert_rejected("");
      assert_rejected("2026-11-29");
      assert_rejected("2026-11-29T14:05:30");
      assert_rejected("2026-11-29T14:05Z");
      assert_rejected("2026-11-29T14:05:30.Z");
      assert_rejected("2026-11-29T14:05:30+0100");
      assert_rejected("2026-11-29T14:05:30+01");
      assert_rejected("2026-11-29T14:05:30Z ");
      assert_rejected(" 2026-11-29T14:05:30Z");
      assert_rejected("2026-11-29_14:05:30Z");
      assert_rejected("26-11-29T14:05:30Z");
      assert_rejected("2026-1-29T14:05:30Z");
      assert_rejected("+2026-11-29T14:05:30Z");
      assert_rejected("2026-11-29T-1:05:30Z");
      assert_rejected("2026-11-29T+1:05:30Z");
      assert_rejected("2026-11-29T14:05:30+-1:00");
      assert_rejected("2026-11-29T14:05:30.+1Z");
    }

    TEST_METHOD(TestRejectsInvalidDatesAndTimes)
    {
      assert_rejected("2026-13-01T00:00:00Z");
      assert_rejected("2026-00-01T00:00:00Z");
      assert_rejected("2026-02-29T00:00:00Z");
      assert_rejected("2026-11-31T00:00:00Z");
      assert_rejected("2026-11-29T24:00:00Z");
      assert_rejected("2026-11-29T14:60:00Z");
      assert_rejected("2026-11-29T14:05:61Z");
      assert_rejected("2026-11-29T14:05:30+24:00");
      assert_rejected("2026-11-29T14:05:30+01:60");

      Assert::IsTrue(sys_days{ 2024y / February / 29 } == parse("2024-02-29T00:00:00Z"), L"leap day rejected");
    }

    TEST_METHOD(TestCoversEveryFourDigitYear)
    {
      for (auto text : { "0000-01-01T00:00:00Z", "9999-12-31T23:59:59.9999999Z" })
      {
        Assert::AreEqual<string>(text, to_string(parse(text)));
      }
    }

    TEST_METHOD(TestRoundTripsTheSystemClock)
    {
      auto now = system_clock::now();
      Assert::IsTrue(now == parse(to_string(now)), L"system clock round trip lost precision");
    }
  };
}
