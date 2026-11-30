#include "common_includes.h"
#include "Include/Axodox.Collections.h"
#include "Include/Axodox.Json.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Axodox::Collections;
using namespace Axodox::Json;
using namespace std;

namespace
{
  using string_map = ordered_map<string, int>;

  vector<string> keys_of(const string_map& map)
  {
    vector<string> result;
    for (auto& [key, value] : map)
    {
      result.push_back(key);
    }
    return result;
  }

  void assert_keys(const string_map& map, initializer_list<string> expected)
  {
    Assert::IsTrue(keys_of(map) == vector<string>(expected), L"the keys are not in the expected order");
    Assert::AreEqual(expected.size(), map.size());

    //The index has to agree with the list
    for (auto& key : expected)
    {
      Assert::IsTrue(map.contains(key));
    }
  }
}

namespace Axodox::Common::Tests
{
  TEST_CLASS(OrderedMapTests)
  {
  public:
    TEST_METHOD(TestIteratesInInsertionOrder)
    {
      string_map map;
      map["c"] = 1;
      map["a"] = 2;
      map.emplace("b", 3);
      map.try_emplace("d", 4);
      map.insert({ "e", 5 });

      assert_keys(map, { "c", "a", "b", "d", "e" });
    }

    TEST_METHOD(TestExistingKeyKeepsItsPosition)
    {
      string_map map{ { "a", 1 }, { "b", 2 } };

      map["a"] = 10;
      Assert::IsFalse(map.emplace("b", 20).second);
      Assert::IsFalse(map.try_emplace("a", 30).second);
      Assert::IsFalse(map.insert_or_assign("b", 40).second);

      assert_keys(map, { "a", "b" });
      Assert::AreEqual(10, map.at("a"));
      Assert::AreEqual(40, map.at("b"));
    }

    TEST_METHOD(TestDuplicateKeysOfInitializerAreIgnored)
    {
      string_map map{ { "a", 1 }, { "b", 2 }, { "a", 3 } };

      assert_keys(map, { "a", "b" });
      Assert::AreEqual(1, map.at("a"));
    }

    TEST_METHOD(TestErase)
    {
      string_map map{ { "a", 1 }, { "b", 2 }, { "c", 3 }, { "d", 4 } };

      Assert::AreEqual(size_t(1), map.erase("b"));
      Assert::AreEqual(size_t(0), map.erase("b"));
      assert_keys(map, { "a", "c", "d" });

      auto next = map.erase(map.find("a"));
      Assert::AreEqual(string("c"), next->first);
      assert_keys(map, { "c", "d" });

      //A key erased and added again goes to the end
      map["a"] = 5;
      assert_keys(map, { "c", "d", "a" });

      map.erase(map.begin(), map.end());
      Assert::IsTrue(map.empty());
    }

    TEST_METHOD(TestFind)
    {
      string_map map{ { "a", 1 } };

      Assert::IsTrue(map.find("a") != map.end());
      Assert::IsTrue(map.find("b") == map.end());
      Assert::AreEqual(size_t(1), map.count("a"));
      Assert::AreEqual(size_t(0), map.count("b"));
      Assert::ExpectException<out_of_range>([&] { map.at("b"); });

      const auto& constMap = map;
      Assert::AreEqual(1, constMap.find("a")->second);
    }

    TEST_METHOD(TestTransparentLookup)
    {
      ordered_map<string, int, string_hasher, equal_to<>> map{ { "a", 1 } };

      string_view key = "a";
      Assert::IsTrue(map.contains(key));
      Assert::IsTrue(map.find(key) != map.end());
      Assert::AreEqual(size_t(1), map.count("a"));
      Assert::IsFalse(map.contains(string_view("b")));
    }

    TEST_METHOD(TestReferencesStayValid)
    {
      string_map map;
      auto& value = map["a"];
      auto it = map.find("a");

      for (auto i = 0; i < 1000; i++)
      {
        map[to_string(i)] = i;
      }

      value = 42;
      Assert::AreEqual(42, it->second);
      Assert::AreEqual(42, map.at("a"));
    }

    TEST_METHOD(TestCopyIsIndependent)
    {
      string_map map{ { "a", 1 }, { "b", 2 } };
      auto copy = map;

      copy["a"] = 10;
      copy.erase("b");
      copy["c"] = 3;

      assert_keys(map, { "a", "b" });
      Assert::AreEqual(1, map.at("a"));
      assert_keys(copy, { "a", "c" });

      map = copy;
      assert_keys(map, { "a", "c" });
      Assert::AreEqual(10, map.at("a"));
    }

    TEST_METHOD(TestMoveAndSwap)
    {
      string_map map{ { "a", 1 }, { "b", 2 } };

      auto moved = std::move(map);
      assert_keys(moved, { "a", "b" });

      string_map other{ { "c", 3 } };
      swap(moved, other);
      assert_keys(moved, { "c" });
      assert_keys(other, { "a", "b" });

      other = string_map{ { "d", 4 } };
      assert_keys(other, { "d" });
    }

    TEST_METHOD(TestEqualityIgnoresOrder)
    {
      string_map a{ { "a", 1 }, { "b", 2 } };
      string_map b{ { "b", 2 }, { "a", 1 } };
      string_map c{ { "a", 1 }, { "b", 3 } };

      Assert::IsTrue(a == b);
      Assert::IsFalse(a == c);
    }

    TEST_METHOD(TestJsonObjectKeepsPropertyOrder)
    {
      string_view text = R"({"zebra":1,"apple":2,"mango":{"y":true,"x":false}})";
      auto json = json_value::from_string(text);

      Assert::AreEqual<string>(R"({"zebra":1,"apple":2,"mango":{"y":true,"x":false}})", json->to_string());

      json_object object;
      object.set_value("b", 1);
      object.set_value("a", 2);
      object.set_value("b", 3);
      Assert::AreEqual<string>(R"({"b":3,"a":2})", object.to_string());
    }
  };
}
