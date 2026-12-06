#include "common_includes.h"
#include "Include/Axodox.Infrastructure.h"
#include "Include/Axodox.Json.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Axodox::Json;
using namespace Axodox::Infrastructure;
using namespace std;
using namespace std::chrono;

namespace
{
  named_enum(animal_mood, calm, excited, grumpy);

  struct animal
  {
    static json_object_descriptor<animal> json_description;

    virtual ~animal() = default;

    string name;
    int age = 0;
    bool is_friendly = true;
    animal_mood mood = animal_mood::calm;
    vector<string> nicknames;
  };

  json_object_descriptor<animal> animal::json_description = describe_json_object<animal>("animal", "any creature", {
    { &animal::name,        "name",         {.schema = {.description = "given name", .pattern = "^[A-Za-z]+$"}} },
    { &animal::age,         "age",          {.schema = {.description = "in years",   .minimum = 0, .maximum = 200}} },
    { &animal::is_friendly, "is_friendly",  {.schema = {.description = "tame?"}} },
    { &animal::mood,        "mood",         {.schema = {.description = "current mood"}} },
    { &animal::nicknames,   "nicknames",    {.schema = {.description = "alternate names", .min_items = 0, .max_items = 5}} },
    });

  enum class color { brown, white, black };

  struct dog_training
  {
    static json_object_descriptor<dog_training> json_description;

    bool sit = false;
    bool paw = false;
  };

  json_object_descriptor<dog_training> dog_training::json_description = describe_json_object<dog_training>({
    { &dog_training::sit, "sit" },
    { &dog_training::paw, "paw" }
    });

  static_assert(std::same_as<json_schema_type<std::optional<std::string>>, json_optional_schema<std::string>>);
  static_assert(std::same_as<decltype(json_schema_type<std::optional<dog_training>>::value), json_schema_type<dog_training>>);

  struct dog : public animal
  {
    static json_object_descriptor<dog> json_description;

    int bark_volume = 5;
    color fur_color = color::brown;
    std::optional<dog_training> training;
  };

  json_object_descriptor<dog> dog::json_description = describe_json_object<dog, animal>("dog", "a dog", {
    { &dog::bark_volume, "bark_volume", {.schema = {.description = "0-10", .minimum = 0, .maximum = 10}} },
    { &dog::fur_color, "fur_color", {.schema = {.description = "Brown, white or black. "}}},
    { &dog::training, "training" }
    });

  struct dalmatian_dog : public dog
  {
    static json_object_descriptor<dalmatian_dog> json_description;

    int spot_count = 100;
  };

  json_object_descriptor<dalmatian_dog> dalmatian_dog::json_description = describe_json_object<dalmatian_dog, dog>("dalmatian_dog", "a spotted dog", {
    { &dalmatian_dog::spot_count, "spot_count", {.schema = {.minimum = 0}} },
    });

  struct horse : public animal
  {
    static json_object_descriptor<horse> json_description;

    string coat_color = "brown";
  };

  json_object_descriptor<horse> horse::json_description = describe_json_object<horse, animal>("horse", "a horse", {
    { &horse::coat_color, "coat_color" },
    });

  struct arabian_horse : public horse
  {
    static json_object_descriptor<arabian_horse> json_description;

    int lineage_score = 50;
  };

  json_object_descriptor<arabian_horse> arabian_horse::json_description = describe_json_object<arabian_horse, horse>("arabian_horse", "a noble horse", {
    { &arabian_horse::lineage_score, "lineage_score", {.schema = {.minimum = 0, .maximum = 100}} },
    });

  // Parallel hierarchy that uses a custom "type" discriminator instead of the default "$type".
  struct vehicle
  {
    static json_object_descriptor<vehicle> json_description;

    virtual ~vehicle() = default;

    string model;
    int wheels = 4;
  };

  json_object_descriptor<vehicle> vehicle::json_description = describe_json_object<vehicle>(
    json_object_options{ .name = "vehicle", .description = "any vehicle", .type_discriminator = "type" },
    {
      { &vehicle::model,  "model" },
      { &vehicle::wheels, "wheels", {.schema = {.minimum = 0}} },
    });

    struct car : public vehicle
    {
      static json_object_descriptor<car> json_description;

      int seats = 5;
    };

    json_object_descriptor<car> car::json_description = describe_json_object<car, vehicle>(
      json_object_options{ .name = "car", .description = "a passenger car" },
    {
      { &car::seats, "seats", {.schema = {.minimum = 1}} },
    });

    struct motorcycle : public vehicle
    {
      static json_object_descriptor<motorcycle> json_description;

      bool has_sidecar = false;
    };

    json_object_descriptor<motorcycle> motorcycle::json_description = describe_json_object<motorcycle, vehicle>(
      json_object_options{ .name = "motorcycle", .description = "a two-wheeler" },
    {
      { &motorcycle::has_sidecar, "has_sidecar" },
    });

    //Inherits "type" from vehicle through car, without either naming it.
    struct sports_car : public car
    {
      static json_object_descriptor<sports_car> json_description;

      int top_speed = 0;
    };

    json_object_descriptor<sports_car> sports_car::json_description = describe_json_object<sports_car, car>(
      json_object_options{ .name = "sports_car", .description = "a fast car" },
    {
      { &sports_car::top_speed, "top_speed" },
    });

    //Overrides the discriminator inherited from vehicle.
    struct truck : public vehicle
    {
      static json_object_descriptor<truck> json_description;

      int payload = 0;
    };

    json_object_descriptor<truck> truck::json_description = describe_json_object<truck, vehicle>(
      json_object_options{ .name = "truck", .description = "a lorry", .type_discriminator = "kind" },
    {
      { &truck::payload, "payload" },
    });

    //A descriptor which carries extra metadata alongside the json description. Derived objects must
    //not add serialized fields, the inherited property list describes them in full.
    template <typename T>
    struct labelled_descriptor : public json_object_descriptor<T>
    {
      const char* label = nullptr;

      labelled_descriptor(json_object_descriptor<T>&& base) :
        json_object_descriptor<T>(std::move(base))
      { }
    };

    struct labelled_object
    {
      string text;

      static labelled_descriptor<labelled_object> json_description;
    };

    labelled_descriptor<labelled_object> labelled_object::json_description = [] {
      labelled_descriptor<labelled_object> result{ describe_json_object<labelled_object>({
        { &labelled_object::text, "text" }
      }) };
      result.label = "a labelled object";
      return result;
    }();

    enum class numeric_enum { a, b, c };

    struct typeless_test_object
    {
      static json_object_descriptor<typeless_test_object> json_description;

      optional<json_object> optional_object;
      value_ptr<json_value> any_value;
      json_array some_array;
    };

    json_object_descriptor<typeless_test_object> typeless_test_object::json_description = describe_json_object<typeless_test_object>({
      { &typeless_test_object::optional_object, "optional_object", {.schema = {.description = "An optional object." }}},
      { &typeless_test_object::any_value,       "any_value",       {.schema = {.description = "Any value." }}},
      { &typeless_test_object::some_array,      "some_array",      {.schema = {.description = "An array.", .max_items = 10 }}}
      });

    struct hidden_defaults_test_object
    {
      static json_object_descriptor<hidden_defaults_test_object> json_description;

      bool flag = false;
      int number = 0;
      string text;
      vector<int> items;
      json_object object;
      std::optional<string> nullable;
    };

    json_object_descriptor<hidden_defaults_test_object> hidden_defaults_test_object::json_description = describe_json_object<hidden_defaults_test_object>({
      { &hidden_defaults_test_object::flag,     "flag",     {.is_required = false} },
      { &hidden_defaults_test_object::number,   "number",   {.is_required = false} },
      { &hidden_defaults_test_object::text,     "text",     {.is_required = false} },
      { &hidden_defaults_test_object::items,    "items",    {.is_required = false} },
      { &hidden_defaults_test_object::object,   "object",   {.is_required = false} },
      { &hidden_defaults_test_object::nullable, "nullable", {.is_required = false} }
      });

    struct unspecified_required_test_object
    {
      static json_object_descriptor<unspecified_required_test_object> json_description;

      bool flag = false;
      int number = 0;
      string text;
    };

    json_object_descriptor<unspecified_required_test_object> unspecified_required_test_object::json_description = describe_json_object<unspecified_required_test_object>({
      { &unspecified_required_test_object::flag,   "flag", {} },
      { &unspecified_required_test_object::number, "number", {} },
      { &unspecified_required_test_object::text,   "text", {} }
      });

    struct any_visible_variations_object
    {
      static json_object_descriptor<any_visible_variations_object> json_description;

      value_ptr<json_value> any;
      value_ptr<json_value> unrequied_any;
      optional<value_ptr<json_value>> optional_any;
      optional<value_ptr<json_value>> unrequired_optional_any;
    };

    json_object_descriptor<any_visible_variations_object> any_visible_variations_object::json_description = describe_json_object<any_visible_variations_object>({
      { &any_visible_variations_object::any, "any" },
      { &any_visible_variations_object::unrequied_any, "unrequied_any", {.is_required = false} },
      { &any_visible_variations_object::optional_any, "optional_any" },
      { &any_visible_variations_object::unrequired_optional_any,"unrequired_optional_any", {.is_required = false} }
      });

    json_object* as_object(const value_ptr<json_value>& v)
    {
      Assert::IsNotNull(v.get(), L"json value is null");
      Assert::AreEqual(int(json_type::object), int(v->type()), L"json value is not an object");
      return static_cast<json_object*>(v.get());
    }

    // Carries a binary buffer that should travel as a base64 string rather than the default array of numbers.
    struct binary_blob
    {
      static json_object_descriptor<binary_blob> json_description;

      string label;
      vector<uint8_t> data;
    };

    json_object_descriptor<binary_blob> binary_blob::json_description = describe_json_object<binary_blob>("binary_blob", "a labeled binary blob", {
      { &binary_blob::label, "label" },
      { &binary_blob::data,  "data",  json_base64_converter{} },
      });

    //A converter combined with options, which the trailing option argument makes possible.
    struct optional_blob
    {
      static json_object_descriptor<optional_blob> json_description;

      string label;
      vector<uint8_t> data;
    };

    json_object_descriptor<optional_blob> optional_blob::json_description = describe_json_object<optional_blob>({
      { &optional_blob::label, "label" },
      { &optional_blob::data, "data", json_base64_converter{}, {.is_required = false} }
      });

    //The same, spelled through the full option list, so both forms stay covered.
    struct explicit_binary_blob
    {
      static json_object_descriptor<explicit_binary_blob> json_description;

      vector<uint8_t> data;
    };

    json_object_descriptor<explicit_binary_blob> explicit_binary_blob::json_description = describe_json_object<explicit_binary_blob>({
      { &explicit_binary_blob::data, "data", json_property_options<vector<uint8_t>, json_base64_converter>{} }
      });

    // The same field type in all three required states, to pin down the serialization table.
    struct required_states_object
    {
      static json_object_descriptor<required_states_object> json_description;

      string always;
      string omitted;
      string unspecified;
    };

    json_object_descriptor<required_states_object> required_states_object::json_description = describe_json_object<required_states_object>({
      { &required_states_object::always,      "always",      {.is_required = true} },
      { &required_states_object::omitted,     "omitted",     {.is_required = false} },
      { &required_states_object::unspecified, "unspecified", {} }
      });

    // An optional adds null to the value range, so an engaged optional is never default even
    // when the value it holds is. Paired with the plain field for contrast.
    struct optional_defaults_object
    {
      static json_object_descriptor<optional_defaults_object> json_description;

      optional<string> optional_text;
      optional<int> optional_number;
      string plain_text;
      int plain_number = 0;
    };

    json_object_descriptor<optional_defaults_object> optional_defaults_object::json_description = describe_json_object<optional_defaults_object>({
      { &optional_defaults_object::optional_text,   "optional_text",   {.is_required = false} },
      { &optional_defaults_object::optional_number, "optional_number", {.is_required = false} },
      { &optional_defaults_object::plain_text,      "plain_text",      {.is_required = false} },
      { &optional_defaults_object::plain_number,    "plain_number",    {.is_required = false} }
      });

    // A converter which disagrees with the plain value based check, to prove the converter
    // is what decides. Encodes the number as a string and treats "n/a" as the default.
    struct not_available_converter
    {
      using json_schema_type = json_string_schema;

      static value_ptr<json_value> to_json(int value)
      {
        return value == -1 ? make_value<json_string>("n/a") : make_value<json_string>(std::to_string(value));
      }

      static bool from_json(const json_value* json, int& value)
      {
        if (!json || json->type() != json_type::string) return false;

        const auto& text = static_cast<const json_string*>(json)->value;
        value = text == "n/a" ? -1 : atoi(text.c_str());
        return true;
      }

      static bool is_default(int value)
      {
        return value == -1;
      }
    };

    struct custom_converter_defaults_object
    {
      static json_object_descriptor<custom_converter_defaults_object> json_description;

      int quantity = -1;
    };

    json_object_descriptor<custom_converter_defaults_object> custom_converter_defaults_object::json_description = describe_json_object<custom_converter_defaults_object>({
      { &custom_converter_defaults_object::quantity, "quantity", json_property_options<int, not_available_converter>{.is_required = false} }
      });

    // A nested described object is default when every one of its own properties is omitted.
    struct nested_inner
    {
      static json_object_descriptor<nested_inner> json_description;

      string hideable;
      string always;
    };

    json_object_descriptor<nested_inner> nested_inner::json_description = describe_json_object<nested_inner>({
      { &nested_inner::hideable, "hideable", {.is_required = false} },
      { &nested_inner::always,   "always",   {.is_required = false} }
      });

    struct nested_outer
    {
      static json_object_descriptor<nested_outer> json_description;

      nested_inner inner;
    };

    json_object_descriptor<nested_outer> nested_outer::json_description = describe_json_object<nested_outer>({
      { &nested_outer::inner, "inner", {.is_required = false} }
      });

    struct timed_event
    {
      static json_object_descriptor<timed_event> json_description;

      system_clock::time_point start;
      utc_time<milliseconds> end;
      optional<sys_seconds> cancelled;
      milliseconds length{};
    };

    json_object_descriptor<timed_event> timed_event::json_description = describe_json_object<timed_event>({
      { &timed_event::start,     "start",     {.is_required = true, .schema = {.description = "when it begins"}} },
      { &timed_event::end,       "end",       {.is_required = false} },
      { &timed_event::cancelled, "cancelled", {.is_required = false} },
      { &timed_event::length,    "length",    {.is_required = false, .schema = {.description = "in milliseconds", .minimum = 0}} }
      });

    static_assert(json_converter<json_serializer<milliseconds>, milliseconds>);
    static_assert(is_same_v<json_schema_type<milliseconds>, json_number_schema>);
    static_assert(is_same_v<json_schema_type<duration<double>>, json_number_schema>);
    static_assert(is_same_v<json_schema_type<optional<seconds>>, json_optional_schema<seconds>>);

    //Owns its string form, so it travels as a string
    struct text_label
    {
      string text;

      string to_string() const { return text; }

      static optional<text_label> from_string(string_view value)
      {
        if (value.empty()) return nullopt;
        return text_label{ string(value) };
      }

      bool operator==(const text_label&) const = default;
    };

    struct tagged_record
    {
      static json_object_descriptor<tagged_record> json_description;

      uuid id;
      uuid parent;
      optional<uuid> origin;
      text_label label;
    };

    json_object_descriptor<tagged_record> tagged_record::json_description = describe_json_object<tagged_record>({
      { &tagged_record::id,     "id",     {.is_required = true, .schema = {.description = "identity"}} },
      { &tagged_record::parent, "parent", {.is_required = false} },
      { &tagged_record::origin, "origin", {.is_required = false} },
      { &tagged_record::label,  "label",  {.is_required = false, .schema = {.pattern = "^[a-z]+$"}} }
      });

    //Byte buffers without a converter, which are base64 by default
    struct default_blob
    {
      static json_object_descriptor<default_blob> json_description;

      vector<uint8_t> data;
      optional<vector<uint8_t>> extra;
      vector<vector<uint8_t>> chunks;
    };

    json_object_descriptor<default_blob> default_blob::json_description = describe_json_object<default_blob>({
      { &default_blob::data,   "data",   {.is_required = true, .schema = {.description = "payload"}} },
      { &default_blob::extra,  "extra",  {.is_required = false} },
      { &default_blob::chunks, "chunks", {.is_required = false} }
      });

    static_assert(json_converter<json_serializer<vector<uint8_t>>, vector<uint8_t>>);
    static_assert(is_same_v<json_schema_type<vector<uint8_t>>, json_base64_schema>);
    static_assert(is_same_v<json_type_metadata<vector<uint8_t>>::type, json_base64_schema>);
    static_assert(is_same_v<json_schema_type<optional<vector<uint8_t>>>, json_optional_schema<vector<uint8_t>>>);
    static_assert(is_same_v<json_schema_type<vector<int8_t>>, json_array_schema<int8_t>>, "only unsigned bytes are base64");

    static_assert(json_converter<json_serializer<uuid>, uuid>);
    static_assert(is_same_v<json_schema_type<uuid>, json_uuid_schema>);
    static_assert(is_same_v<json_schema_type<optional<uuid>>, json_optional_schema<uuid>>);
    static_assert(is_same_v<json_schema_type<text_label>, json_string_schema>);

    static_assert(json_converter<json_serializer<system_clock::time_point>, system_clock::time_point>);
    static_assert(json_converter<json_serializer<utc_time<milliseconds>>, utc_time<milliseconds>>);
    static_assert(json_converter<json_serializer<sys_days>, sys_days>);
    static_assert(json_converter<json_serializer<file_clock::time_point>, file_clock::time_point>);
    static_assert(json_converter<json_serializer<time_point<system_clock, duration<double>>>, time_point<system_clock, duration<double>>>);
    static_assert(!json_converter<json_serializer<steady_clock::time_point>, steady_clock::time_point>, "the steady clock has no calendar");
    static_assert(!json_converter<json_serializer<local_seconds>, local_seconds>, "a local time has no offset");
    static_assert(is_same_v<json_schema_type<system_clock::time_point>, json_date_time_schema>);
    static_assert(is_same_v<json_schema_type<utc_time<milliseconds>>, json_date_time_schema>);

    static_assert(json_converter<json_serializer<string>, string>);
    static_assert(json_converter<json_serializer<optional<int>>, optional<int>>);
    static_assert(json_converter<json_base64_converter, vector<uint8_t>>);
    static_assert(json_converter<not_available_converter, int>);

    // Missing is_default, so it must not satisfy the concept.
    struct incomplete_converter
    {
      static value_ptr<json_value> to_json(int value) { return make_value<json_number>(value); }
      static bool from_json(const json_value*, int&) { return false; }
    };

    static_assert(!json_converter<incomplete_converter, int>);
}

namespace Axodox::Common::Tests
{
  TEST_CLASS(JsonSerializationTests)
  {
  public:
    TEST_METHOD(TestDescriptorRegistration)
    {
      Assert::AreEqual("animal", animal::json_description.name());
      Assert::AreEqual("dog", dog::json_description.name());
      Assert::AreEqual("dalmatian_dog", dalmatian_dog::json_description.name());
      Assert::AreEqual("horse", horse::json_description.name());
      Assert::AreEqual("arabian_horse", arabian_horse::json_description.name());

      // animal sees every descendant.
      auto& animal_derived = animal::json_description.derived_descriptors();
      Assert::IsTrue(animal_derived.contains(type_index(typeid(dog))));
      Assert::IsTrue(animal_derived.contains(type_index(typeid(dalmatian_dog))));
      Assert::IsTrue(animal_derived.contains(type_index(typeid(horse))));
      Assert::IsTrue(animal_derived.contains(type_index(typeid(arabian_horse))));

      // dog sees only its own subtree.
      auto& dog_derived = dog::json_description.derived_descriptors();
      Assert::IsTrue(dog_derived.contains(type_index(typeid(dalmatian_dog))));
      Assert::IsFalse(dog_derived.contains(type_index(typeid(horse))));
      Assert::IsFalse(dog_derived.contains(type_index(typeid(arabian_horse))));

      // dalmatian_dog inherits all properties from dog and animal.
      auto& props = dalmatian_dog::json_description.properties();
      Assert::AreEqual(size_t(9), props.size()); // 5 from animal + 3 from dog + 1 own
    }

    TEST_METHOD(TestRoundTripDirectAnimal)
    {
      animal source;
      source.name = "Felix";
      source.age = 7;
      source.is_friendly = false;
      source.mood = animal_mood::grumpy;
      source.nicknames = { "Fluffy", "Mr. Cat" };

      auto text = stringify_json(source);
      auto parsed = try_parse_json<animal>(text);

      Assert::IsTrue(parsed.has_value(), L"animal failed to parse back");
      Assert::AreEqual(source.name, parsed->name);
      Assert::AreEqual(source.age, parsed->age);
      Assert::AreEqual(source.is_friendly, parsed->is_friendly);
      Assert::IsTrue(source.mood == parsed->mood);
      Assert::AreEqual(source.nicknames.size(), parsed->nicknames.size());
      Assert::AreEqual(source.nicknames[0], parsed->nicknames[0]);
      Assert::AreEqual(source.nicknames[1], parsed->nicknames[1]);
    }

    TEST_METHOD(TestRoundTripDirectDog)
    {
      dog source;
      source.name = "Rex";
      source.age = 3;
      source.bark_volume = 8;
      source.fur_color = color::white;
      source.training = dog_training{ .sit = true, .paw = false };

      auto text = stringify_json(source);
      auto parsed = try_parse_json<dog>(text);

      Assert::IsTrue(parsed.has_value(), L"dog failed to parse back");
      Assert::AreEqual(source.name, parsed->name);
      Assert::AreEqual(source.age, parsed->age);
      Assert::AreEqual(source.bark_volume, parsed->bark_volume);
      Assert::IsTrue(source.fur_color == parsed->fur_color);
      Assert::IsTrue(parsed->training.has_value(), L"training optional was dropped");
      Assert::AreEqual(source.training->sit, parsed->training->sit);
      Assert::AreEqual(source.training->paw, parsed->training->paw);
    }

    TEST_METHOD(TestRoundTripDirectDogWithoutTraining)
    {
      dog source;
      source.name = "Buddy";
      source.age = 2;
      // training left as std::nullopt

      auto text = stringify_json(source);
      auto parsed = try_parse_json<dog>(text);

      Assert::IsTrue(parsed.has_value(), L"dog failed to parse back");
      Assert::IsFalse(parsed->training.has_value(), L"empty optional should round-trip as nullopt");
    }

    TEST_METHOD(TestRoundTripDirectDalmatian)
    {
      dalmatian_dog source;
      source.name = "Pongo";
      source.bark_volume = 6;
      source.fur_color = color::black;
      source.spot_count = 101;

      auto text = stringify_json(source);
      auto parsed = try_parse_json<dalmatian_dog>(text);

      Assert::IsTrue(parsed.has_value(), L"dalmatian failed to parse back");
      Assert::AreEqual(source.name, parsed->name);
      Assert::AreEqual(source.bark_volume, parsed->bark_volume);
      Assert::IsTrue(source.fur_color == parsed->fur_color);
      Assert::AreEqual(source.spot_count, parsed->spot_count);
    }

    TEST_METHOD(TestPolymorphicSerializeIncludesType)
    {
      value_ptr<animal> source = make_value<dog>();
      source->name = "Rex";
      static_cast<dog&>(*source).bark_volume = 9;

      auto json = json_serializer<value_ptr<animal>>::to_json(source);
      auto* obj = as_object(json);

      string type;
      Assert::IsTrue(obj->try_get_value<string>("$type", type), L"$type missing");
      Assert::AreEqual<string>("dog", type);
    }

    TEST_METHOD(TestPolymorphicRoundTripDogAsAnimal)
    {
      value_ptr<animal> source = make_value<dog>();
      source->name = "Rex";
      source->age = 4;
      static_cast<dog&>(*source).bark_volume = 7;
      static_cast<dog&>(*source).fur_color = color::black;

      auto text = stringify_json(source);
      auto parsed = try_parse_json<value_ptr<animal>>(text);

      Assert::IsTrue(parsed.has_value(), L"polymorphic dog failed to parse");
      Assert::IsNotNull(parsed->get(), L"parsed pointer is null");

      auto* parsed_dog = dynamic_cast<dog*>(parsed->get());
      Assert::IsNotNull(parsed_dog, L"parsed value is not a dog");
      Assert::AreEqual<string>("Rex", parsed_dog->name);
      Assert::AreEqual(4, parsed_dog->age);
      Assert::AreEqual(7, parsed_dog->bark_volume);
      Assert::IsTrue(color::black == parsed_dog->fur_color);
    }

    TEST_METHOD(TestPolymorphicParsedValueKeepsItsTypeWhenCopied)
    {
      value_ptr<animal> source = make_value<dog>();
      static_cast<dog&>(*source).bark_volume = 7;

      auto text = stringify_json(source);
      auto parsed = try_parse_json<value_ptr<animal>>(text);
      Assert::IsTrue(parsed.has_value());

      auto copy = *parsed;
      auto* copied_dog = dynamic_cast<dog*>(copy.get());
      Assert::IsNotNull(copied_dog, L"the copy should still be a dog");
      Assert::AreEqual(7, copied_dog->bark_volume);
    }

    TEST_METHOD(TestPolymorphicRoundTripDalmatianAsAnimal)
    {
      value_ptr<animal> source = make_value<dalmatian_dog>();
      source->name = "Pongo";
      static_cast<dalmatian_dog&>(*source).spot_count = 99;

      auto text = stringify_json(source);
      auto parsed = try_parse_json<value_ptr<animal>>(text);

      Assert::IsTrue(parsed.has_value());
      auto* spotted = dynamic_cast<dalmatian_dog*>(parsed->get());
      Assert::IsNotNull(spotted, L"parsed value is not a dalmatian");
      Assert::AreEqual<string>("Pongo", spotted->name);
      Assert::AreEqual(99, spotted->spot_count);
    }

    TEST_METHOD(TestPolymorphicReadIntoStandardPointers)
    {
      value_ptr<animal> source = make_value<dalmatian_dog>();
      source->name = "Pongo";
      static_cast<dalmatian_dog&>(*source).spot_count = 99;

      auto text = stringify_json(source);

      auto unique = try_parse_json<unique_ptr<animal>>(text);
      Assert::IsTrue(unique.has_value());
      auto* uniqueSpotted = dynamic_cast<dalmatian_dog*>(unique->get());
      Assert::IsNotNull(uniqueSpotted, L"unique_ptr value is not a dalmatian");
      Assert::AreEqual(99, uniqueSpotted->spot_count);

      auto shared = try_parse_json<shared_ptr<animal>>(text);
      Assert::IsTrue(shared.has_value());
      auto* sharedSpotted = dynamic_cast<dalmatian_dog*>(shared->get());
      Assert::IsNotNull(sharedSpotted, L"shared_ptr value is not a dalmatian");
      Assert::AreEqual(99, sharedSpotted->spot_count);
    }

    TEST_METHOD(TestPointerReadForwardsThePropertyReason)
    {
      //The pointer overload forwards the reason from the object read rather than flattening it.
      string_view text = R"({ "always": 42 })";
      auto json = json_value::from_string(text);

      unique_ptr<required_states_object> target;
      auto result = required_states_object::json_description.from_json(json.get(), target);

      Assert::IsFalse(bool(result), L"read should fail");
      Assert::AreNotEqual(string::npos, result.error().find("always"), L"reason should name the offending property");
    }

    TEST_METHOD(TestPointerReadReportsUnknownDiscriminator)
    {
      //A $type naming no known derived type is reported by name.
      string_view text = R"({ "$type": "unicorn", "name": "Rex" })";
      auto json = json_value::from_string(text);

      unique_ptr<animal> target;
      auto result = animal::json_description.from_json(json.get(), target);

      Assert::IsFalse(bool(result), L"read should fail");
      Assert::AreNotEqual(string::npos, result.error().find("unicorn"), L"reason should name the unknown type");
    }

    TEST_METHOD(TestPointerReadAcceptsNull)
    {
      string_view text = "null";
      auto json = json_value::from_string(text);

      unique_ptr<required_states_object> target;
      auto result = required_states_object::json_description.from_json(json.get(), target);

      Assert::IsTrue(bool(result), L"null should read as an empty pointer");
      Assert::IsTrue(target == nullptr);
    }

    TEST_METHOD(TestParseIgnoresComments)
    {
      string_view text = R"(// leading comment
        {
          /* block comment */ "name": "Rex", // trailing comment
          "values": [1, /* inline */ 2 // end of line
            , 3],
          "path": "a//b/*c*/" /* comment
          spanning lines */
        } // final comment)";
      auto json = json_value::from_string(text);

      auto object = as_object(json);
      Assert::AreEqual(size_t(3), object->value.size());
      Assert::AreEqual<string>("Rex", static_cast<json_string*>(object->get_value("name"))->value);
      Assert::AreEqual<string>("a//b/*c*/", static_cast<json_string*>(object->get_value("path"))->value);
      Assert::AreEqual(size_t(3), static_cast<json_array*>(object->get_value("values"))->value.size());

      json_skip_whitespace(text);
      Assert::IsTrue(text.empty(), L"trailing comment should be skipped");
    }

    TEST_METHOD(TestCompactOutputIsUnchanged)
    {
      string_view text = R"({ "values": [1, 2, {}, []] })";
      auto json = json_value::from_string(text);

      Assert::AreEqual<string>(R"({"values":[1,2,{},[]]})", json->to_string());
    }

    TEST_METHOD(TestIndentedOutput)
    {
      string_view text = R"({ "values": [1, { "name": "Rex" }, {}, []] })";
      auto json = json_value::from_string(text);

      Assert::AreEqual<string>(
        "{\n"
        "  \"values\": [\n"
        "    1,\n"
        "    {\n"
        "      \"name\": \"Rex\"\n"
        "    },\n"
        "    {},\n"
        "    []\n"
        "  ]\n"
        "}", json->to_string({ .is_indented = true }));
    }

    TEST_METHOD(TestIndentationDepthIsConfigurable)
    {
      json_array array{ { make_value<json_number>(1.0) } };

      json_stream stream{ { .is_indented = true, .indentation_depth = 4 } };
      array.to_string(stream);

      Assert::AreEqual<string>("[\n    1\n]", stream.to_string());
    }

    TEST_METHOD(TestLineEndingIsConfigurable)
    {
      json_array array{ { make_value<json_number>(1.0) } };
      Assert::AreEqual<string>("[\r\n  1\r\n]", array.to_string({ .is_indented = true, .line_ending = "\r\n" }));
      Assert::AreEqual<string>("[1]", array.to_string({ .line_ending = "\r\n" }));
    }

    TEST_METHOD(TestTryAsChecksTheType)
    {
      string_view text = R"({ "name": "Rex" })";
      auto json = json_value::from_string(text);
      const json_value& constJson = *json;

      Assert::IsNotNull(json->try_as<json_object>());
      Assert::IsNull(json->try_as<json_array>());
      Assert::IsNull(json->try_as<json_null>());
      Assert::IsNotNull(constJson.try_as<json_object>());
      Assert::IsTrue(json->as<json_object>().get_value("name")->try_as<json_string>()->value == "Rex");
    }

    TEST_METHOD(TestAsThrowsForAnotherType)
    {
      json_null null;
      const json_value& constNull = null;

      Assert::IsTrue(&null.as<json_null>() == &null);
      Assert::ExpectException<std::bad_cast>([&] { null.as<json_string>(); });
      Assert::ExpectException<std::bad_cast>([&] { constNull.as<json_number>(); });
    }

    TEST_METHOD(TestStringifyJsonAcceptsOptions)
    {
      Assert::AreEqual<string>("[\n  1\n]", stringify_json(vector<int>{ 1 }, { .is_indented = true }));
      Assert::AreEqual<string>("[1]", stringify_json(vector<int>{ 1 }));
    }

    TEST_METHOD(TestEscapeString)
    {
      Assert::AreEqual<string>(R"(a\"b\\c\n\u0001)", json_escape_string("a\"b\\c\n\x01"));
      Assert::AreEqual<string>("plain", json_escape_string("plain"));
    }

    TEST_METHOD(TestUnescapeString)
    {
      Assert::AreEqual<string>("a\"b\\c\n\x01", *json_unescape_string(R"(a\"b\\c\n\u0001)"));
      Assert::AreEqual<string>("\xC3\xA9\xF0\x9F\x98\x80", *json_unescape_string(R"(é😀)"));
      Assert::IsFalse(json_unescape_string(R"(trailing\)").has_value());
      Assert::IsFalse(json_unescape_string(R"(\u12)").has_value());
    }

    TEST_METHOD(TestEscapeRoundTrip)
    {
      string text = "quote\" backslash\\ path/to tab\t line\r\n control\x1f";
      Assert::AreEqual(text, *json_unescape_string(json_escape_string(text)));
    }

    TEST_METHOD(TestStreamWritesIntoExistingStringStream)
    {
      stringstream target;
      target << "prefix:";

      json_stream stream{ target };
      json_boolean{ true }.to_string(stream);

      Assert::AreEqual<string>("prefix:true", target.str());
      Assert::AreEqual<string>("prefix:true", stream.to_string());
    }

    TEST_METHOD(TestParseFailsOnLoneSlash)
    {
      string_view text = R"({ / "name": "Rex" })";
      Assert::IsNull(json_value::from_string(text).get());
    }

    TEST_METHOD(TestParseDecodesEscapes)
    {
      string_view text = R"("\u00e9\u4E2D\ud83d\ude00\b\f\/\\\"\n" tail)";
      auto json = json_string::from_string(text);

      Assert::IsNotNull(json.get());
      Assert::AreEqual<string>("\xC3\xA9\xE4\xB8\xAD\xF0\x9F\x98\x80\b\f/\\\"\n", json->value);
      Assert::AreEqual<string_view>(" tail", text);
    }

    TEST_METHOD(TestParseReplacesUnpairedSurrogates)
    {
      string_view high = R"("\ud83dx")";
      Assert::AreEqual<string>("\xEF\xBF\xBDx", json_string::from_string(high)->value);

      string_view low = R"("\ude00")";
      Assert::AreEqual<string>("\xEF\xBF\xBD", json_string::from_string(low)->value);
    }

    TEST_METHOD(TestParseFailsOnInvalidUnicodeEscape)
    {
      string_view invalidDigit = R"("\u12g4")";
      Assert::IsNull(json_string::from_string(invalidDigit).get());

      string_view truncated = R"("\u12")";
      Assert::IsNull(json_string::from_string(truncated).get());
    }

    TEST_METHOD(TestControlCharactersAreEscaped)
    {
      json_string value{ "a\x1b" "b\b\f\x7f" };
      Assert::AreEqual<string>("\"a\\u001bb\\b\\f\x7f\"", value.to_string());

      auto text = value.to_string();
      string_view view = text;
      Assert::AreEqual(value.value, json_string::from_string(view)->value);
    }

    TEST_METHOD(TestPropertyNamesAreEscaped)
    {
      json_object object;
      object.set_value("C:\\a\"b", 1.0);

      auto text = object.to_string();
      Assert::AreEqual<string>(R"({"C:\\a\"b":1})", text);

      string_view view = text;
      auto json = json_value::from_string(view);
      Assert::IsTrue(as_object(json)->value.contains("C:\\a\"b"));
    }

    TEST_METHOD(TestPolymorphicRejectsSiblingType)
    {
      // A dog payload aimed at value_ptr<horse>: must reject.
      value_ptr<animal> source_dog = make_value<dog>();
      source_dog->name = "Rex";
      auto dog_text = stringify_json(source_dog);

      auto parsed = try_parse_json<value_ptr<horse>>(dog_text);
      Assert::IsFalse(parsed.has_value(), L"horse pointer accepted a dog payload");
    }

    TEST_METHOD(TestPolymorphicRejectsCousinType)
    {
      // An arabian_horse payload aimed at value_ptr<dog>: must reject.
      value_ptr<animal> source_horse = make_value<arabian_horse>();
      source_horse->name = "Bucephalus";
      auto horse_text = stringify_json(source_horse);

      auto parsed = try_parse_json<value_ptr<dog>>(horse_text);
      Assert::IsFalse(parsed.has_value(), L"dog pointer accepted an arabian_horse payload");
    }

    TEST_METHOD(TestPolymorphicAcceptsDescendantOfStaticType)
    {
      // A dalmatian_dog payload aimed at value_ptr<dog>: must produce a dalmatian_dog.
      value_ptr<animal> source = make_value<dalmatian_dog>();
      source->name = "Pongo";
      static_cast<dalmatian_dog&>(*source).spot_count = 102;
      auto text = stringify_json(source);

      auto parsed = try_parse_json<value_ptr<dog>>(text);
      Assert::IsTrue(parsed.has_value(), L"value_ptr<dog> rejected a dalmatian payload");
      auto* spotted = dynamic_cast<dalmatian_dog*>(parsed->get());
      Assert::IsNotNull(spotted, L"value_ptr<dog> did not produce a dalmatian");
      Assert::AreEqual(102, spotted->spot_count);
    }

    TEST_METHOD(TestSchemaForAnimal)
    {
      auto schema = animal::json_description.to_json();
      auto* root = as_object(schema);

      // Root is an object schema.
      Assert::AreEqual<string>("object", root->get_value<string>("type"));

      // Properties present.
      auto* properties = as_object(root->at("properties"));
      Assert::AreEqual(size_t(5), properties->value.size());

      // String property: name (with pattern).
      auto* name_schema = as_object(properties->at("name"));
      Assert::AreEqual<string>("string", name_schema->get_value<string>("type"));
      Assert::AreEqual<string>("^[A-Za-z]+$", name_schema->get_value<string>("pattern"));

      // Number property: age (with bounds).
      auto* age_schema = as_object(properties->at("age"));
      Assert::AreEqual<string>("number", age_schema->get_value<string>("type"));
      Assert::AreEqual(0.0, age_schema->get_value<double>("minimum"));
      Assert::AreEqual(200.0, age_schema->get_value<double>("maximum"));

      // Boolean property.
      auto* friendly_schema = as_object(properties->at("is_friendly"));
      Assert::AreEqual<string>("boolean", friendly_schema->get_value<string>("type"));

      // Enum property: mood (named_enum -> string with "enum" array).
      auto* mood_schema = as_object(properties->at("mood"));
      Assert::AreEqual<string>("string", mood_schema->get_value<string>("type"));
      auto enum_values = mood_schema->get_value<vector<string>>("enum");
      Assert::AreEqual(size_t(3), enum_values.size());
      Assert::IsTrue(ranges::find(enum_values, "calm") != enum_values.end());
      Assert::IsTrue(ranges::find(enum_values, "excited") != enum_values.end());
      Assert::IsTrue(ranges::find(enum_values, "grumpy") != enum_values.end());

      // Array property: nicknames (with item type and bounds).
      auto* nicknames_schema = as_object(properties->at("nicknames"));
      Assert::AreEqual<string>("array", nicknames_schema->get_value<string>("type"));
      Assert::AreEqual(0.0, nicknames_schema->get_value<double>("minItems"));
      Assert::AreEqual(5.0, nicknames_schema->get_value<double>("maxItems"));
      auto* items_schema = as_object(nicknames_schema->at("items"));
      Assert::AreEqual<string>("string", items_schema->get_value<string>("type"));
    }

    TEST_METHOD(TestSchemaForDogIncludesInheritedProperties)
    {
      auto schema = dog::json_description.to_json();
      auto* root = as_object(schema);
      auto* properties = as_object(root->at("properties"));

      // Inherited from animal:
      Assert::IsTrue(properties->value.contains("name"));
      Assert::IsTrue(properties->value.contains("age"));
      Assert::IsTrue(properties->value.contains("mood"));
      // Dog's own:
      Assert::IsTrue(properties->value.contains("bark_volume"));
      Assert::IsTrue(properties->value.contains("fur_color"));
      Assert::IsTrue(properties->value.contains("training"));

      auto* bark_schema = as_object(properties->at("bark_volume"));
      Assert::AreEqual<string>("number", bark_schema->get_value<string>("type"));
      Assert::AreEqual(0.0, bark_schema->get_value<double>("minimum"));
      Assert::AreEqual(10.0, bark_schema->get_value<double>("maximum"));

      // fur_color is a numeric enum class, so it serializes as a number.
      auto* fur_schema = as_object(properties->at("fur_color"));
      Assert::AreEqual<string>("number", fur_schema->get_value<string>("type"));

      // training is std::optional<dog_training>: it surfaces as the underlying described object, which may also be null.
      auto* training_schema = as_object(properties->at("training"));
      Assert::IsTrue(training_schema->get_value<vector<string>>("type") == vector<string>{ "object", "null" });
      auto* training_props = as_object(training_schema->at("properties"));
      Assert::IsTrue(training_props->value.contains("sit"));
      Assert::IsTrue(training_props->value.contains("paw"));
    }

    TEST_METHOD(TestExtendedDescriptorCarriesItsOwnMetadata)
    {
      Assert::AreEqual<string>("a labelled object", labelled_object::json_description.label);
      Assert::AreEqual(size_t{ 1 }, labelled_object::json_description.properties().size());
    }

    TEST_METHOD(TestExtendedDescriptorStillSerializes)
    {
      //json_serializer must accept a descriptor which is a derived type, not just json_object_descriptor itself.
      labelled_object source{ .text = "hello" };

      auto json = json_serializer<labelled_object>::to_json(source);
      auto* object = as_object(json);
      Assert::AreEqual<string>("hello", object->get_value<string>("text"));

      labelled_object target;
      Assert::IsTrue(bool(labelled_object::json_description.from_json(target, json.get())));
      Assert::AreEqual<string>("hello", target.text);
    }

    TEST_METHOD(TestConverterCanBeGivenWithoutAnOptionList)
    {
      binary_blob source{ .label = "blob", .data = { 'f', 'o', 'o' } };

      auto json = json_serializer<binary_blob>::to_json(source);
      auto* object = as_object(json);

      //Reaching base64 proves the converter was applied, a plain vector would serialize as an array.
      Assert::AreEqual<string>("Zm9v", object->get_value<string>("data"));
    }

    TEST_METHOD(TestConverterCanBeCombinedWithOptions)
    {
      optional_blob empty{ .label = "empty" };

      auto json = json_serializer<optional_blob>::to_json(empty);
      auto* object = as_object(json);

      //is_required = false alongside the converter, so an empty buffer is omitted.
      Assert::IsFalse(object->value.contains("data"), L"an empty blob should be omitted");
      Assert::AreEqual<string>("empty", object->get_value<string>("label"));
    }

    TEST_METHOD(TestConverterCombinedWithOptionsStillEncodes)
    {
      optional_blob filled{ .label = "filled", .data = { 'f', 'o', 'o' } };

      auto json = json_serializer<optional_blob>::to_json(filled);
      auto* object = as_object(json);

      //The converter still applies when the value is present.
      Assert::AreEqual<string>("Zm9v", object->get_value<string>("data"));
    }

    TEST_METHOD(TestConverterGivenAloneMatchesTheOptionListForm)
    {
      binary_blob viaArgument{ .data = { 'f', 'o', 'o' } };
      explicit_binary_blob viaOptions{ .data = { 'f', 'o', 'o' } };

      auto fromArgument = as_object(json_serializer<binary_blob>::to_json(viaArgument))->get_value<string>("data");
      auto fromOptions = as_object(json_serializer<explicit_binary_blob>::to_json(viaOptions))->get_value<string>("data");

      Assert::AreEqual(fromOptions, fromArgument);
    }

    TEST_METHOD(TestConverterGivenAloneRoundTrips)
    {
      binary_blob source{ .label = "blob", .data = { 1, 2, 3, 250 } };

      auto json = stringify_json(json_serializer<binary_blob>::to_json(source));
      auto parsed = try_parse_json<binary_blob>(json);

      Assert::IsTrue(parsed.has_value(), L"blob did not round-trip");
      Assert::IsTrue(source.data == parsed->data);
    }

    TEST_METHOD(TestFindPropertyReturnsTheNamedProperty)
    {
      auto* property = required_states_object::json_description.find_property("always");

      Assert::IsNotNull(property, L"the property should have been found");
      Assert::AreEqual<string>("always", property->name());
      Assert::IsTrue(property->is_required() == true, L"the found property should carry its options");
    }

    TEST_METHOD(TestFindPropertyReturnsNullWhenAbsent)
    {
      Assert::IsNull(required_states_object::json_description.find_property("nonexistent"));
    }

    TEST_METHOD(TestFindPropertyFindsInheritedProperties)
    {
      //dog inherits name and age from animal, both must be reachable through the derived descriptor.
      Assert::IsNotNull(dog::json_description.find_property("name"), L"inherited property should be found");
      Assert::IsNotNull(dog::json_description.find_property("bark_volume"), L"own property should be found");
    }

    TEST_METHOD(TestFindPropertyIsCaseSensitive)
    {
      Assert::IsNull(required_states_object::json_description.find_property("Always"));
    }

    TEST_METHOD(TestReadSucceedsWhenRequiredPropertyIsPresent)
    {
      string_view text = R"({ "always": "here" })";
      auto json = json_value::from_string(text);

      required_states_object target;
      auto result = required_states_object::json_description.from_json(target, json.get());

      Assert::IsTrue(bool(result), L"read should succeed");
      Assert::AreEqual<string>("here", target.always);
    }

    TEST_METHOD(TestReadFailsWhenRequiredPropertyIsMissing)
    {
      // "always" is required, the other two are not, so only its absence is an error.
      string_view text = R"({ "omitted": "a", "unspecified": "b" })";
      auto json = json_value::from_string(text);

      required_states_object target;
      auto result = required_states_object::json_description.from_json(target, json.get());

      Assert::IsFalse(bool(result), L"read should fail");
      Assert::AreNotEqual(string::npos, result.error().find("always"), L"error should name the missing property");
    }

    TEST_METHOD(TestReadSucceedsWhenOnlyOptionalPropertiesAreMissing)
    {
      string_view text = R"({ "always": "here" })";
      auto json = json_value::from_string(text);

      required_states_object target;
      Assert::IsTrue(bool(required_states_object::json_description.from_json(target, json.get())));
    }

    TEST_METHOD(TestReadReportsPropertyWhichCouldNotBeParsed)
    {
      // "always" is a string, so a number cannot be read into it.
      string_view text = R"({ "always": 42 })";
      auto json = json_value::from_string(text);

      required_states_object target;
      auto result = required_states_object::json_description.from_json(target, json.get());

      Assert::IsFalse(bool(result), L"read should fail");
      Assert::AreNotEqual(string::npos, result.error().find("always"), L"error should name the offending property");
    }

    TEST_METHOD(TestBoolReadMirrorsExpectedRead)
    {
      string_view text = R"({ "omitted": "a" })";
      auto json = json_value::from_string(text);

      required_states_object target;
      Assert::IsFalse(bool(required_states_object::json_description.from_json(target, json.get())));
    }

    TEST_METHOD(TestCustomTypeDiscriminatorIsConfigured)
    {
      // Only vehicle names the discriminator; car and motorcycle inherit it.
      Assert::AreEqual<string>("type", vehicle::json_description.type_discriminator());
      Assert::AreEqual<string>("type", car::json_description.type_discriminator());
      Assert::AreEqual<string>("type", motorcycle::json_description.type_discriminator());

      // Default discriminator on the unrelated hierarchy is unaffected.
      Assert::AreEqual<string>("$type", animal::json_description.type_discriminator());
    }

    TEST_METHOD(TestTypeDiscriminatorIsInheritedThroughMultipleLevels)
    {
      Assert::AreEqual<string>("type", sports_car::json_description.type_discriminator());
    }

    TEST_METHOD(TestDerivedTypeCanOverrideInheritedTypeDiscriminator)
    {
      Assert::AreEqual<string>("kind", truck::json_description.type_discriminator());

      // Overriding on the derived type must not affect its base or its siblings.
      Assert::AreEqual<string>("type", vehicle::json_description.type_discriminator());
      Assert::AreEqual<string>("type", car::json_description.type_discriminator());
    }

    TEST_METHOD(TestDerivedTypeWithoutDiscriminatorDefaultsWhenBaseHasNone)
    {
      // dog derives from animal, which never sets one, so both keep the default.
      Assert::AreEqual<string>("$type", dog::json_description.type_discriminator());
      Assert::AreEqual<string>("$type", dalmatian_dog::json_description.type_discriminator());
    }

    TEST_METHOD(TestInheritedDiscriminatorIsUsedWhenSerializing)
    {
      value_ptr<vehicle> source = make_value<sports_car>();
      source->model = "Speedster";
      static_cast<sports_car&>(*source).top_speed = 300;

      auto json = json_serializer<value_ptr<vehicle>>::to_json(source);
      auto* obj = as_object(json);

      string type;
      Assert::IsTrue(obj->try_get_value<string>("type", type), L"inherited 'type' discriminator missing");
      Assert::AreEqual<string>("sports_car", type);
      Assert::IsFalse(obj->value.contains("$type"), L"default discriminator must not be emitted");
    }

    TEST_METHOD(TestCustomTypeDiscriminatorSerializeUsesCustomKey)
    {
      value_ptr<vehicle> source = make_value<car>();
      source->model = "Roadster";
      static_cast<car&>(*source).seats = 2;

      auto json = json_serializer<value_ptr<vehicle>>::to_json(source);
      auto* obj = as_object(json);

      // The custom "type" key carries the discriminator; "$type" must not be emitted.
      string type;
      Assert::IsTrue(obj->try_get_value<string>("type", type), L"custom 'type' discriminator missing");
      Assert::AreEqual<string>("car", type);

      json_value* dollar_type;
      Assert::IsFalse(obj->try_get_value("$type", dollar_type), L"unexpected '$type' present");
    }

    TEST_METHOD(TestCustomTypeDiscriminatorPolymorphicRoundTrip)
    {
      value_ptr<vehicle> source = make_value<motorcycle>();
      source->model = "Scrambler";
      source->wheels = 2;
      static_cast<motorcycle&>(*source).has_sidecar = true;

      auto text = stringify_json(source);

      // Sanity check: serialized text uses "type", not "$type".
      Assert::IsTrue(text.find("\"type\"") != string::npos, L"serialized payload missing custom 'type' key");
      Assert::IsTrue(text.find("\"$type\"") == string::npos, L"serialized payload contains '$type'");

      auto parsed = try_parse_json<value_ptr<vehicle>>(text);
      Assert::IsTrue(parsed.has_value(), L"polymorphic motorcycle failed to parse");

      auto* parsed_motorcycle = dynamic_cast<motorcycle*>(parsed->get());
      Assert::IsNotNull(parsed_motorcycle, L"parsed value is not a motorcycle");
      Assert::AreEqual<string>("Scrambler", parsed_motorcycle->model);
      Assert::AreEqual(2, parsed_motorcycle->wheels);
      Assert::IsTrue(parsed_motorcycle->has_sidecar);
    }

    TEST_METHOD(TestCustomTypeDiscriminatorIgnoresDollarType)
    {
      // A payload that uses the legacy "$type" key must not be honored when the descriptor
      // declares a different discriminator: the parse should fall back to the static type.
      auto text = string{ R"({"$type":"motorcycle","model":"Imposter","wheels":4,"seats":3})" };

      auto parsed = try_parse_json<value_ptr<vehicle>>(text);
      Assert::IsTrue(parsed.has_value(), L"vehicle payload failed to parse");

      // No discriminator under the configured key -> we get the base type, not the motorcycle.
      Assert::IsNull(dynamic_cast<motorcycle*>(parsed->get()), L"'$type' was honored despite custom discriminator");
      Assert::AreEqual<string>("Imposter", (*parsed)->model);
    }

    TEST_METHOD(TestNumericEnumSerialization)
    {
      auto json = stringify_json(numeric_enum::b);
      auto value = try_parse_json<numeric_enum>(json);
      Assert::IsTrue(value.has_value());
      Assert::IsTrue(*value == numeric_enum::b);
    }

    TEST_METHOD(TestNonFiniteNumberSerialization)
    {
      Assert::AreEqual<string_view>("null", stringify_json(numeric_limits<double>::quiet_NaN()));
      Assert::AreEqual<string_view>("null", stringify_json(numeric_limits<double>::infinity()));
      Assert::AreEqual<string_view>("null", stringify_json(-numeric_limits<double>::infinity()));
    }

    TEST_METHOD(TestNonFiniteNumberKeepsDocumentParsable)
    {
      json_object object;
      object.set_value("altitude", numeric_limits<double>::quiet_NaN());

      auto json = stringify_json(object);
      Assert::AreEqual<string_view>("{\"altitude\":null}", json);
      Assert::IsTrue(try_parse_json<json_object>(json).has_value());
    }

    template<typename value_t = value_ptr<json_value>>
    void TestSerialization(std::string_view text)
    {
      auto value = try_parse_json<value_t>(text);
      auto json = stringify_json(value);
      Assert::AreEqual<std::string_view>(text, json);
    }

    TEST_METHOD(TestTypelessValueSerialization)
    {
      TestSerialization("{}");
      TestSerialization("null");
      TestSerialization("1.14");
      TestSerialization("true");
      TestSerialization("\"asd\"");
      TestSerialization("[\"asd\",\"qwe\"]");
      TestSerialization("{\"list\":[\"asd\",\"qwe\"]}");
    }

    TEST_METHOD(TestTypelessArraySerialization)
    {
      TestSerialization<optional<json_array>>("[\"asd\",\"qwe\"]");
      TestSerialization<json_array>("[\"asd\",\"qwe\"]");
    }

    TEST_METHOD(TestTypelessObjectSerialization)
    {
      TestSerialization<optional<json_object>>("{\"list\":[\"asd\",\"qwe\"]}");
      TestSerialization<json_object>("{\"list\":[\"asd\",\"qwe\"]}");
    }

    TEST_METHOD(TestTypelessSchema)
    {
      TestSerialization<typeless_test_object>("{\"optional_object\":{\"a\":5.6,\"b\":true},\"any_value\":1.2,\"some_array\":[1,2,3,false,\"asd\"]}");

      auto schema = typeless_test_object::json_description.to_json()->to_string();
      Assert::AreEqual<string_view>("{\"type\":\"object\",\"properties\":{\"optional_object\":{\"type\":[\"object\",\"null\"],\"description\":\"An optional object.\"},\"any_value\":{\"description\":\"Any value.\"},\"some_array\":{\"type\":\"array\",\"description\":\"An array.\",\"maxItems\":10,\"items\":{}}}}", schema);
    }

    TEST_METHOD(TestHiddenDefaultsAllSkippedWhenDefault)
    {
      // Every property is required=false, every field carries its type's default value:
      // bool=false, number=0, string="", array=[], object={}, optional=nullopt(null).
      hidden_defaults_test_object source;
      auto json = stringify_json(source);
      Assert::AreEqual<string_view>("{}", json);
    }

    TEST_METHOD(TestHiddenDefaultsNonDefaultsRetained)
    {
      hidden_defaults_test_object source;
      source.flag = true;
      source.number = 42;
      source.text = "hi";
      source.items = { 1, 2 };
      source.object.set_value("k", string("v"));
      source.nullable = "set";

      auto json = stringify_json(source);
      auto parsed = try_parse_json<hidden_defaults_test_object>(json);
      Assert::IsTrue(parsed.has_value(), L"hidden_defaults_test_object failed to round-trip");
      Assert::IsTrue(parsed->flag);
      Assert::AreEqual(42, parsed->number);
      Assert::AreEqual(string("hi"), parsed->text);
      Assert::AreEqual(size_t(2), parsed->items.size());
      Assert::IsTrue(parsed->object.value.contains("k"));
      Assert::IsTrue(parsed->nullable.has_value());
      Assert::AreEqual(string("set"), parsed->nullable.value());
    }

    TEST_METHOD(TestHiddenDefaultsPerTypeIndividually)
    {
      // Flipping one field at a time should make exactly that one field appear in the JSON.
      auto property_count = [](const string& json)
      {
        auto parsed = try_parse_json<json_object>(json);
        Assert::IsTrue(parsed.has_value(), L"json_object parse failed");
        return parsed->value.size();
      };

      {
        hidden_defaults_test_object source;
        source.flag = true;
        Assert::AreEqual(size_t(1), property_count(stringify_json(source)), L"bool default-skipping broken");
      }
      {
        hidden_defaults_test_object source;
        source.number = 1;
        Assert::AreEqual(size_t(1), property_count(stringify_json(source)), L"number default-skipping broken");
      }
      {
        hidden_defaults_test_object source;
        source.text = "x";
        Assert::AreEqual(size_t(1), property_count(stringify_json(source)), L"string default-skipping broken");
      }
      {
        hidden_defaults_test_object source;
        source.items = { 1 };
        Assert::AreEqual(size_t(1), property_count(stringify_json(source)), L"array default-skipping broken");
      }
      {
        hidden_defaults_test_object source;
        source.object.set_value("k", string("v"));
        Assert::AreEqual(size_t(1), property_count(stringify_json(source)), L"object default-skipping broken");
      }
      {
        hidden_defaults_test_object source;
        source.nullable = "x";
        Assert::AreEqual(size_t(1), property_count(stringify_json(source)), L"null default-skipping broken");
      }
      {
        hidden_defaults_test_object source;
        source.nullable = "";
        Assert::AreEqual(size_t(1), property_count(stringify_json(source)), L"null default-skipping when value is default broken");
      }
    }

    TEST_METHOD(TestUnspecifiedRequiredSerializesAllAndSchemaRequiresNone)
    {
      // Properties without an explicit `required` flag should always serialize,
      // even when their values match the type's default.
      unspecified_required_test_object source;
      auto json = stringify_json(source);
      auto parsed_object = try_parse_json<json_object>(json);
      Assert::IsTrue(parsed_object.has_value(), L"unspecified_required object failed to parse");
      Assert::AreEqual(size_t(3), parsed_object->value.size(), L"all properties should serialize when required is unset");
      Assert::IsTrue(parsed_object->value.contains("flag"));
      Assert::IsTrue(parsed_object->value.contains("number"));
      Assert::IsTrue(parsed_object->value.contains("text"));

      // The schema must not declare any property as required.
      auto schema = unspecified_required_test_object::json_description.to_json();
      auto* root = as_object(schema);
      json_value* required;
      Assert::IsFalse(root->try_get_value("required", required), L"schema must not list a required property when none are explicitly required");
    }

    TEST_METHOD(TestAnyVisibilityVariations)
    {
      auto any_default_value = try_parse_json<value_ptr<json_value>>("0");
      auto any_value = try_parse_json<value_ptr<json_value>>("1");

      {
        any_visible_variations_object variations;

        auto json = stringify_json(variations);
        auto parsed = try_parse_json<json_object>(json);
        Assert::IsTrue(parsed.has_value(), L"any_visible_variations_object failed to parse");
        Assert::IsTrue(parsed->value.contains("any"));
        Assert::IsFalse(parsed->value.contains("unrequied_any"));
        Assert::IsTrue(parsed->value.contains("optional_any"));
        Assert::IsFalse(parsed->value.contains("unrequired_optional_any"));
      }

      {
        any_visible_variations_object variations;
        variations.any = *any_default_value;
        variations.unrequied_any = *any_default_value;
        variations.optional_any = *any_default_value;
        variations.unrequired_optional_any = *any_default_value;

        auto json = stringify_json(variations);
        auto parsed = try_parse_json<json_object>(json);
        Assert::IsTrue(parsed.has_value(), L"any_visible_variations_object failed to parse");
        Assert::IsTrue(parsed->value.contains("any"));
        Assert::IsFalse(parsed->value.contains("unrequied_any"));
        Assert::IsTrue(parsed->value.contains("optional_any"));
        Assert::IsTrue(parsed->value.contains("unrequired_optional_any"));
      }

      {
        any_visible_variations_object variations;
        variations.any = *any_value;
        variations.unrequied_any = *any_value;
        variations.optional_any = *any_value;
        variations.unrequired_optional_any = *any_value;

        auto json = stringify_json(variations);
        auto parsed = try_parse_json<json_object>(json);
        Assert::IsTrue(parsed.has_value(), L"any_visible_variations_object failed to parse");
        Assert::IsTrue(parsed->value.contains("any"));
        Assert::IsTrue(parsed->value.contains("unrequied_any"));
        Assert::IsTrue(parsed->value.contains("optional_any"));
        Assert::IsTrue(parsed->value.contains("unrequired_optional_any"));
      }
    }

    // The base64 codec itself is covered in TextTests; here we only confirm json_base64_converter
    // is correctly wired into the serialization path.
    TEST_METHOD(TestBase64RejectsNonStringJson)
    {
      json_number number{ 42.0 };
      vector<uint8_t> result{ 1, 2, 3 };
      Assert::IsFalse(json_base64_converter::from_json(&number, result), L"non-string json was accepted");
      Assert::IsFalse(json_base64_converter::from_json(nullptr, result), L"null json was accepted");
    }

    TEST_METHOD(TestBase64PropertyRoundTrip)
    {
      binary_blob source;
      source.label = "snapshot";
      source.data = { 0x00, 0x01, 0x02, 0xfd, 0xfe, 0xff, 0x42 };

      auto text = stringify_json(source);

      // The buffer travels as a base64 string, not a JSON array of numbers.
      Assert::IsTrue(text.find("\"data\":\"") != string::npos, L"data property is not encoded as a string");
      Assert::IsTrue(text.find('[') == string::npos, L"data property leaked as a numeric array");

      auto parsed = try_parse_json<binary_blob>(text);
      Assert::IsTrue(parsed.has_value(), L"binary_blob failed to parse back");
      Assert::AreEqual(source.label, parsed->label);
      Assert::IsTrue(source.data == parsed->data, L"binary payload did not round-trip");
    }

    // json_value::is_default() drives which properties are omitted from the output. The
    // hidden defaults tests above cover it through the serializer; these exercise each
    // override directly, including the cases where "default" and "empty" differ.
    TEST_METHOD(TestIsDefaultForDefaultConstructedValues)
    {
      Assert::IsTrue(json_null{}.is_default(), L"null is not default");
      Assert::IsTrue(json_boolean{}.is_default(), L"default boolean is not default");
      Assert::IsTrue(json_number{}.is_default(), L"default number is not default");
      Assert::IsTrue(json_string{}.is_default(), L"default string is not default");
      Assert::IsTrue(json_array{}.is_default(), L"default array is not default");
      Assert::IsTrue(json_object{}.is_default(), L"default object is not default");
    }

    TEST_METHOD(TestIsDefaultForNonDefaultValues)
    {
      Assert::IsFalse(json_boolean{ true }.is_default(), L"true is default");
      Assert::IsFalse(json_number{ 1. }.is_default(), L"1 is default");
      Assert::IsFalse(json_number{ -1. }.is_default(), L"-1 is default");
      Assert::IsFalse(json_string{ "a" }.is_default(), L"\"a\" is default");

      json_array array;
      array.value.push_back(make_value<json_null>());
      Assert::IsFalse(array.is_default(), L"array holding a null item is default");

      json_object object;
      object.set_value("key", value_ptr<json_value>(make_value<json_null>()));
      Assert::IsFalse(object.is_default(), L"object holding a null property is default");
    }

    TEST_METHOD(TestIsDefaultEdgeCases)
    {
      // A whitespace only string carries information, an empty one does not.
      Assert::IsFalse(json_string{ " " }.is_default(), L"a space is default");
      Assert::IsTrue(json_string{ "" }.is_default(), L"the empty string is not default");

      // Negative zero compares equal to zero, so it counts as default.
      Assert::IsTrue(json_number{ -0. }.is_default(), L"negative zero is not default");

      // Values near zero are not zero.
      Assert::IsFalse(json_number{ numeric_limits<double>::denorm_min() }.is_default(), L"the smallest subnormal is default");
    }

    TEST_METHOD(TestIsDefaultThroughBaseReference)
    {
      // The dispatch has to work through json_value, which is how the serializer calls it.
      auto expect_default = [](value_ptr<json_value> value, bool isDefault, const wchar_t* message)
      {
        const json_value& base = *value;
        Assert::AreEqual(isDefault, base.is_default(), message);
      };

      expect_default(make_value<json_null>(), true, L"null dispatched wrong");
      expect_default(make_value<json_boolean>(false), true, L"false dispatched wrong");
      expect_default(make_value<json_boolean>(true), false, L"true dispatched wrong");
      expect_default(make_value<json_number>(0.), true, L"0 dispatched wrong");
      expect_default(make_value<json_number>(42.), false, L"42 dispatched wrong");
      expect_default(make_value<json_string>(""), true, L"empty string dispatched wrong");
      expect_default(make_value<json_string>("x"), false, L"\"x\" dispatched wrong");
      expect_default(make_value<json_array>(), true, L"empty array dispatched wrong");
      expect_default(make_value<json_object>(), true, L"empty object dispatched wrong");
    }

    TEST_METHOD(TestJsonValueIsDefaultHelperTreatsNullPointerAsDefault)
    {
      // The serializer tests possibly empty value_ptrs, so the free function has to
      // tolerate a null pointer where a virtual call could not.
      Assert::IsTrue(json_value_is_default(nullptr), L"a null pointer is not default");

      auto value = make_value<json_string>("text");
      Assert::IsFalse(json_value_is_default(value.get()), L"\"text\" is default");
    }

    // required=true  -> always serialize, listed as required in the schema
    // required=false -> omit while default, not listed
    // unset          -> always serialize, not listed
    TEST_METHOD(TestRequiredStatesWithDefaultValues)
    {
      required_states_object source;
      auto parsed = try_parse_json<json_object>(stringify_json(source));
      Assert::IsTrue(parsed.has_value(), L"required_states_object failed to parse");

      Assert::IsTrue(parsed->value.contains("always"), L"required property was omitted while default");
      Assert::IsFalse(parsed->value.contains("omitted"), L"not required property was kept while default");
      Assert::IsTrue(parsed->value.contains("unspecified"), L"unspecified property was omitted while default");
    }

    TEST_METHOD(TestRequiredStatesWithNonDefaultValues)
    {
      required_states_object source;
      source.always = "a";
      source.omitted = "b";
      source.unspecified = "c";

      auto parsed = try_parse_json<json_object>(stringify_json(source));
      Assert::IsTrue(parsed.has_value(), L"required_states_object failed to parse");

      // Every cell of the table which is not "omit" has to serialize.
      Assert::AreEqual(size_t(3), parsed->value.size(), L"a non default property was omitted");
    }

    TEST_METHOD(TestRequiredStateAppearsInSchema)
    {
      auto schema = required_states_object::json_description.to_json();
      auto* root = as_object(schema);

      json_value* required;
      Assert::IsTrue(root->try_get_value("required", required), L"schema is missing the required list");
      Assert::AreEqual(int(json_type::array), int(required->type()), L"required is not an array");

      // Only the explicitly required property is listed, the other two are not.
      auto& entries = static_cast<const json_array*>(required)->value;
      Assert::AreEqual(size_t(1), entries.size(), L"unexpected number of required properties");
      Assert::AreEqual<string_view>("always", static_cast<const json_string*>(entries[0].get())->value);
    }

    TEST_METHOD(TestEngagedOptionalIsNeverDefault)
    {
      // An optional can hold null in addition to the normal values, so being engaged is
      // itself meaningful - even when the contained value is the type's default.
      optional_defaults_object source;
      source.optional_text = "";
      source.optional_number = 0;

      auto parsed = try_parse_json<json_object>(stringify_json(source));
      Assert::IsTrue(parsed.has_value(), L"optional_defaults_object failed to parse");

      Assert::IsTrue(parsed->value.contains("optional_text"), L"engaged optional holding \"\" was omitted");
      Assert::IsTrue(parsed->value.contains("optional_number"), L"engaged optional holding 0 was omitted");

      // The plain fields carrying the same values are omitted, which is the contrast.
      Assert::IsFalse(parsed->value.contains("plain_text"), L"plain default string was kept");
      Assert::IsFalse(parsed->value.contains("plain_number"), L"plain default number was kept");
    }

    TEST_METHOD(TestDisengagedOptionalIsDefault)
    {
      optional_defaults_object source;

      auto parsed = try_parse_json<json_object>(stringify_json(source));
      Assert::IsTrue(parsed.has_value(), L"optional_defaults_object failed to parse");
      Assert::AreEqual(size_t(0), parsed->value.size(), L"an absent optional should be omitted");
    }

    TEST_METHOD(TestEngagedOptionalRoundTripsThroughNull)
    {
      optional_defaults_object source;
      source.optional_text = "";

      auto text = stringify_json(source);
      auto parsed = try_parse_json<optional_defaults_object>(text);
      Assert::IsTrue(parsed.has_value(), L"optional_defaults_object failed to round-trip");
      Assert::IsTrue(parsed->optional_text.has_value(), L"engaged optional came back absent");
      Assert::AreEqual(string(""), parsed->optional_text.value());
      Assert::IsFalse(parsed->optional_number.has_value(), L"absent optional came back engaged");
    }

    TEST_METHOD(TestConverterDecidesWhatIsDefault)
    {
      // -1 is the converter's default even though it is not the C++ default, and 0 is a
      // normal value even though it is. Only the converter can know this.
      custom_converter_defaults_object source;

      auto parsed = try_parse_json<json_object>(stringify_json(source));
      Assert::IsTrue(parsed.has_value(), L"custom_converter_defaults_object failed to parse");
      Assert::IsFalse(parsed->value.contains("quantity"), L"the converter's default value was kept");

      source.quantity = 0;
      parsed = try_parse_json<json_object>(stringify_json(source));
      Assert::IsTrue(parsed.has_value(), L"custom_converter_defaults_object failed to parse");
      Assert::IsTrue(parsed->value.contains("quantity"), L"a non default value was omitted");
      Assert::AreEqual<string_view>("0", static_cast<const json_string*>(parsed->value.at("quantity").get())->value);
    }

    TEST_METHOD(TestNestedObjectIsDefaultWhenAllPropertiesAreOmitted)
    {
      nested_outer source;

      // Every inner property is omittable and at its default, so inner contributes nothing
      // and is itself omitted.
      Assert::IsTrue(nested_inner::json_description.is_default(source.inner), L"an all-default inner object is not default");
      Assert::AreEqual<string_view>("{}", stringify_json(source));

      // One non-default inner property makes the whole inner object non-default.
      source.inner.hideable = "x";
      Assert::IsFalse(nested_inner::json_description.is_default(source.inner), L"an inner object with a set property is default");

      auto parsed = try_parse_json<json_object>(stringify_json(source));
      Assert::IsTrue(parsed.has_value(), L"nested_outer failed to parse");
      Assert::IsTrue(parsed->value.contains("inner"), L"a non default inner object was omitted");
    }

    TEST_METHOD(TestDescriptorIsDefaultAgreesWithSerialization)
    {
      // is_default() replaced a serialize-then-inspect implementation, so the two must not
      // disagree - including for a type whose properties are always serialized.
      auto agrees = [](const auto& object)
      {
        using object_t = std::decay_t<decltype(object)>;
        auto viaDescriptor = object_t::json_description.is_default(object);
        auto viaSerialization = json_serializer<object_t>::to_json(object)->is_default();
        Assert::AreEqual(viaSerialization, viaDescriptor, L"is_default disagrees with serialization");
      };

      agrees(nested_inner{});
      agrees(nested_inner{ .hideable = "x" });
      agrees(nested_outer{});
      agrees(nested_outer{ .inner = {.always = "y" } });
      agrees(required_states_object{});
      agrees(optional_defaults_object{});
      agrees(optional_defaults_object{ .optional_text = "" });
    }

    TEST_METHOD(TestBase64ConverterReportsEmptyBufferAsDefault)
    {
      Assert::IsTrue(json_base64_converter::is_default({}), L"an empty buffer is not default");
      Assert::IsFalse(json_base64_converter::is_default({ 0x00 }), L"a buffer holding a zero byte is default");
    }

    TEST_METHOD(TestIsDefaultMatchesParsedValues)
    {
      // Parsed documents go down the same path as constructed ones.
      auto is_default = [](const char* text)
      {
        string_view remaining = text;
        auto value = json_value::from_string(remaining);
        Assert::IsNotNull(value.get(), L"failed to parse test input");
        return value->is_default();
      };

      Assert::IsTrue(is_default("null"), L"parsed null is not default");
      Assert::IsTrue(is_default("false"), L"parsed false is not default");
      Assert::IsTrue(is_default("0"), L"parsed 0 is not default");
      Assert::IsTrue(is_default("\"\""), L"parsed empty string is not default");
      Assert::IsTrue(is_default("[]"), L"parsed empty array is not default");
      Assert::IsTrue(is_default("{}"), L"parsed empty object is not default");

      Assert::IsFalse(is_default("true"), L"parsed true is default");
      Assert::IsFalse(is_default("3.5"), L"parsed 3.5 is default");
      Assert::IsFalse(is_default("\"asd\""), L"parsed \"asd\" is default");
      Assert::IsFalse(is_default("[0]"), L"parsed [0] is default");
      Assert::IsFalse(is_default("{\"a\":0}"), L"parsed {\"a\":0} is default");
    }

    TEST_METHOD(TestSchemaValidation)
    {
      auto validate = [](string text) {
        string_view view = text;
        auto json = json_value::from_string(view);
        return json_object_schema<animal>{}.validate(*json);
      };

      Assert::IsTrue(bool(validate(R"({"name":"Rex","age":3,"mood":"Grumpy","nicknames":["R"]})")), L"valid object rejected");
      Assert::IsFalse(bool(validate(R"({"name":"Rex 2"})")), L"pattern mismatch accepted");
      Assert::IsFalse(bool(validate(R"({"age":300})")), L"value above maximum accepted");
      Assert::IsFalse(bool(validate(R"({"mood":"sleepy"})")), L"unknown enum name accepted");
      Assert::IsFalse(bool(validate(R"({"nicknames":["a","b","c","d","e","f"]})")), L"too many items accepted");
      Assert::IsFalse(bool(validate(R"({"nicknames":[1]})")), L"item of wrong type accepted");
      Assert::IsFalse(bool(validate(R"({"is_friendly":1})")), L"wrong type accepted");

      Assert::AreEqual<string>("'age': Must be between 0 and 200.", validate(R"({"age":300})").error());
      Assert::AreEqual<string>("'nicknames': Item 0: Must be a string.", validate(R"({"nicknames":[1]})").error());
    }

    TEST_METHOD(TestOptionalSchemaTakesNull)
    {
      //Optionals serialize as null when empty, so their schema has to accept it
      auto validate = [](string text) {
        string_view view = text;
        auto json = json_value::from_string(view);
        return json_object_schema<dog>{}.validate(*json);
      };

      Assert::IsTrue(bool(validate(R"({"training":null})")), L"null optional rejected");
      Assert::IsTrue(bool(validate(R"({"training":{"sit":true}})")), L"engaged optional rejected");
      Assert::IsFalse(bool(validate(R"({"training":"yes"})")), L"optional of the wrong type accepted");
    }

    TEST_METHOD(TestOptionalRejectsInvalidValues)
    {
      optional<uuid> id;
      json_string invalid{ "not-a-guid" };
      json_string valid{ "01234567-89ab-cdef-0123-456789abcdef" };

      Assert::IsFalse(json_serializer<optional<uuid>>::from_json(&invalid, id), L"invalid uuid accepted");
      Assert::IsFalse(id.has_value(), L"invalid uuid left an engaged optional");

      Assert::IsTrue(json_serializer<optional<uuid>>::from_json(&valid, id), L"valid uuid rejected");
      Assert::IsTrue(id == uuid{ "01234567-89ab-cdef-0123-456789abcdef" });
    }

    TEST_METHOD(TestNamedEnumRejectsUnknownNames)
    {
      animal_mood mood = animal_mood::calm;
      json_string known{ "Grumpy" };
      json_string unknown{ "sleepy" };

      Assert::IsTrue(json_serializer<animal_mood>::from_json(&known, mood), L"known name rejected");
      Assert::IsTrue(mood == animal_mood::grumpy);

      Assert::IsFalse(json_serializer<animal_mood>::from_json(&unknown, mood), L"unknown name accepted");
      Assert::IsTrue(try_parse_json<animal>(R"({"mood":"grumpy"})").has_value(), L"object with a known name rejected");
      Assert::IsFalse(try_parse_json<animal>(R"({"mood":"sleepy"})").has_value(), L"object with an unknown name parsed");
    }

    TEST_METHOD(TestStringMapRoundTrip)
    {
      unordered_map<string, animal_mood> moods{ { "Rex", animal_mood::grumpy }, { "Bella", animal_mood::calm } };

      auto json = json_serializer<unordered_map<string, animal_mood>>::to_json(moods);
      Assert::IsTrue(json->type() == json_type::object, L"map not written as an object");
      Assert::AreEqual<string>("grumpy", as_object(json)->get_value<string>("Rex"));

      auto parsed = try_parse_json<unordered_map<string, animal_mood>>(stringify_json(moods));
      Assert::IsTrue(parsed.has_value(), L"map not parsed");
      Assert::IsTrue(*parsed == moods, L"map changed in the round trip");

      auto ordered = try_parse_json<map<string, int>>(R"({"b":2,"a":1})");
      Assert::IsTrue(ordered.has_value(), L"ordered map not parsed");
      Assert::IsTrue(*ordered == map<string, int>{ { "a", 1 }, { "b", 2 } });

      Assert::IsTrue(json_serializer<map<string, int>>::is_default({}), L"empty map is not default");
      Assert::IsFalse(try_parse_json<map<string, int>>("[1]").has_value(), L"array parsed as a map");
    }

    TEST_METHOD(TestNamedEnumMapRoundTrip)
    {
      unordered_map<animal_mood, int> counts{ { animal_mood::calm, 3 }, { animal_mood::grumpy, 1 } };

      //The keys are written by their names
      auto json = json_serializer<unordered_map<animal_mood, int>>::to_json(counts);
      Assert::AreEqual(3, as_object(json)->get_value<int>("calm"));

      auto parsed = try_parse_json<unordered_map<animal_mood, int>>(stringify_json(counts));
      Assert::IsTrue(parsed.has_value(), L"map not parsed");
      Assert::IsTrue(*parsed == counts, L"map changed in the round trip");

      //Names are read case-insensitively, and the entries with an unknown name are left out like those with an unreadable value
      auto lenient = try_parse_json<map<animal_mood, int>>(R"({"Calm":1,"sleepy":2,"excited":"three"})");
      Assert::IsTrue(lenient.has_value(), L"map with an unknown key not parsed");
      Assert::IsTrue(*lenient == map<animal_mood, int>{ { animal_mood::calm, 1 } });
    }

    TEST_METHOD(TestStringMapSchema)
    {
      static_assert(is_same_v<json_schema_type<unordered_map<string, int>>, json_map_schema<int>>);
      static_assert(is_same_v<json_schema_type<map<string, vector<string>>>, json_map_schema<vector<string>>>);

      //Every property shares the schema of the values
      auto schema = json_map_schema<int>{}.to_json();
      Assert::AreEqual<string>("object", as_object(schema)->get_value<string>("type"));
      Assert::AreEqual<string>("number", as_object(as_object(schema)->at("additionalProperties"))->get_value<string>("type"));

      auto validate = [](string text) {
        string_view view = text;
        auto json = json_value::from_string(view);

        json_map_schema<int> schema;
        schema.max_properties = 2;
        return schema.validate(*json);
      };

      Assert::IsTrue(bool(validate(R"({"a":1,"b":2})")), L"valid map rejected");
      Assert::IsFalse(bool(validate(R"({"a":"one"})")), L"value of the wrong type accepted");
      Assert::IsFalse(bool(validate(R"({"a":1,"b":2,"c":3})")), L"too many properties accepted");
      Assert::IsFalse(bool(validate("[1]")), L"array accepted as a map");
      Assert::AreEqual<string>("'a': Must be a number.", validate(R"({"a":"one"})").error());
    }

    TEST_METHOD(TestNamedEnumMapSchema)
    {
      static_assert(is_same_v<json_schema_type<map<animal_mood, int>>, json_map_schema<int, animal_mood>>);

      //The property names are the names of the enum
      auto schema = json_map_schema<int, animal_mood>{}.to_json();
      auto propertyNames = as_object(as_object(schema)->at("propertyNames"));
      Assert::AreEqual<string>("string", propertyNames->get_value<string>("type"));
      Assert::IsTrue(propertyNames->get_value<vector<string>>("enum") == vector<string>{ "calm", "excited", "grumpy" });

      auto validate = [](string text) {
        string_view view = text;
        auto json = json_value::from_string(view);
        return json_map_schema<int, animal_mood>{}.validate(*json);
      };

      Assert::IsTrue(bool(validate(R"({"calm":1,"Grumpy":2})")), L"valid map rejected");
      Assert::AreEqual<string>("'sleepy' is not a valid key: Must be one of: calm, excited, grumpy.", validate(R"({"sleepy":1})").error());
    }

    TEST_METHOD(TestConverterDeclaresThePropertySchema)
    {
      static_assert(is_same_v<json_schema_type<int, not_available_converter>, json_string_schema>);
      static_assert(is_same_v<json_schema_type<int>, json_number_schema>);
      //A converter which keeps the json form of the type needs no schema of its own
      static_assert(is_same_v<json_schema_type<vector<uint8_t>, json_base64_converter>, json_base64_schema>);

      //The schema describes the json form the converter writes, not the C++ type of the field.
      auto schema = json_object_schema<custom_converter_defaults_object>{}.to_json();
      auto* properties = as_object(as_object(schema)->at("properties"));
      Assert::AreEqual<string>("string", as_object(properties->at("quantity"))->get_value<string>("type"));

      auto validate = [](string text) {
        string_view view = text;
        auto json = json_value::from_string(view);
        return json_object_schema<custom_converter_defaults_object>{}.validate(*json);
      };

      Assert::IsTrue(bool(validate(R"({"quantity":"n/a"})")), L"converted value rejected");
      Assert::IsFalse(bool(validate(R"({"quantity":3})")), L"unconverted value accepted");
    }

    TEST_METHOD(TestTimePointRoundTrip)
    {
      system_clock::time_point value = sys_days{ 2026y / November / 29 } + 14h + 5min + 30s + 123ms;

      Assert::AreEqual<string>(R"("2026-11-29T14:05:30.123Z")", stringify_json(value));

      auto parsed = try_parse_json<system_clock::time_point>(R"("2026-11-29T15:05:30.123+01:00")");
      Assert::IsTrue(parsed.has_value(), L"time point not parsed");
      Assert::IsTrue(value == *parsed, L"time point changed in the round trip");
    }

    TEST_METHOD(TestTimePointRejectsInvalidJson)
    {
      Assert::IsFalse(try_parse_json<system_clock::time_point>(R"("yesterday")").has_value(), L"text accepted as a time point");
      Assert::IsFalse(try_parse_json<system_clock::time_point>(R"("2026-11-29T14:05:30")").has_value(), L"time without offset accepted");
      Assert::IsFalse(try_parse_json<system_clock::time_point>("1795961130").has_value(), L"number accepted as a time point");
      Assert::IsFalse(try_parse_json<system_clock::time_point>("null").has_value(), L"null accepted as a time point");

      system_clock::time_point value;
      Assert::IsFalse(json_serializer<system_clock::time_point>::from_json(nullptr, value), L"missing json accepted");
    }

    TEST_METHOD(TestTimePointIsDefaultAtTheEpoch)
    {
      Assert::IsTrue(json_serializer<system_clock::time_point>::is_default({}));
      Assert::IsFalse(json_serializer<system_clock::time_point>::is_default(system_clock::now()));
    }

    TEST_METHOD(TestTimePointProperties)
    {
      timed_event source;
      source.start = sys_days{ 2026y / November / 29 } + 14h;

      //Default time points which are not required are left out
      auto text = stringify_json(source);
      Assert::AreEqual<string>(R"({"start":"2026-11-29T14:00:00Z"})", text);

      source.end = clock_cast<utc_clock>(sys_days{ 2026y / November / 29 } + 16h + 250ms);
      source.cancelled = sys_days{ 2026y / November / 28 };
      source.length = 2h;
      text = stringify_json(source);

      auto parsed = try_parse_json<timed_event>(text);
      Assert::IsTrue(parsed.has_value(), L"object not parsed");
      Assert::IsTrue(source.start == parsed->start);
      Assert::IsTrue(source.end == parsed->end);
      Assert::IsTrue(source.cancelled == parsed->cancelled);
      Assert::IsTrue(source.length == parsed->length);
    }

    TEST_METHOD(TestOtherClocksAreConvertedToUtc)
    {
      //The UTC clock counts leap seconds, so its value differs from the system time, but the text must not
      auto systemTime = sys_days{ 2026y / November / 29 } + 14h + 5min + 30s + 123ms;
      auto utcTime = clock_cast<utc_clock>(systemTime);
      Assert::AreNotEqual(systemTime.time_since_epoch().count(), utcTime.time_since_epoch().count());
      Assert::AreEqual<string>(R"("2026-11-29T14:05:30.123Z")", stringify_json(utcTime));

      auto parsedUtc = try_parse_json<utc_time<milliseconds>>(R"("2026-11-29T15:05:30.123+01:00")");
      Assert::IsTrue(parsedUtc.has_value(), L"utc time not parsed");
      Assert::IsTrue(utcTime == *parsedUtc, L"utc time changed in the round trip");

      file_clock::time_point fileTime = clock_cast<file_clock>(systemTime);
      Assert::AreEqual<string>(R"("2026-11-29T14:05:30.123Z")", stringify_json(fileTime));
      Assert::IsTrue(fileTime == try_parse_json<file_clock::time_point>(R"("2026-11-29T14:05:30.123Z")"), L"file time changed in the round trip");
    }

    TEST_METHOD(TestOtherPrecisionsAreTruncated)
    {
      auto midnight = sys_days{ 2026y / November / 29 };

      //Coarser types are written at their own precision and read truncated to it
      Assert::AreEqual<string>(R"("2026-11-29T00:00:00Z")", stringify_json(midnight));
      Assert::IsTrue(sys_days{ 2026y / November / 30 } == try_parse_json<sys_days>(R"("2026-11-29T23:00:00-02:00")"), L"day of the UTC time");
      Assert::IsTrue(sys_days{ 1969y / December / 31 } == try_parse_json<sys_days>(R"("1969-12-31T23:59:59Z")"), L"truncation before the epoch");

      //Finer types go through the system clock, so they are limited to its precision
      Assert::AreEqual<string>(R"("2026-11-29T00:00:00.0000001Z")", stringify_json(sys_time<nanoseconds>(midnight) + 150ns));
      Assert::AreEqual<string>(R"("1969-12-31T23:59:59.9999998Z")", stringify_json(sys_time<nanoseconds>(-150ns)), L"truncation before the epoch");
      Assert::IsTrue(sys_time<nanoseconds>(midnight) + 123456700ns == try_parse_json<sys_time<nanoseconds>>(R"("2026-11-29T00:00:00.123456789Z")"));

      //Floating point time points take the value as it is
      auto floating = try_parse_json<time_point<system_clock, duration<double>>>(R"("1970-01-01T00:00:01.25Z")");
      Assert::IsTrue(floating.has_value(), L"floating point time point not parsed");
      Assert::AreEqual(1.25, floating->time_since_epoch().count());
      Assert::AreEqual<string>(R"("1970-01-01T00:00:01.25Z")", stringify_json(*floating));
    }

    TEST_METHOD(TestTimesOutsideTheRangeOfTheTypeAreRejected)
    {
      //Nanoseconds in 64 bits span the years 1677 to 2262
      Assert::IsFalse(try_parse_json<sys_time<nanoseconds>>(R"("9999-12-31T23:59:59Z")").has_value(), L"time after the range accepted");
      Assert::IsFalse(try_parse_json<sys_time<nanoseconds>>(R"("1000-01-01T00:00:00Z")").has_value(), L"time before the range accepted");
      Assert::IsTrue(try_parse_json<sys_time<nanoseconds>>(R"("2262-01-01T00:00:00Z")").has_value(), L"time inside the range rejected");

      //Wrong json is rejected like for the system clock
      Assert::IsFalse(try_parse_json<utc_seconds>("1795961130").has_value(), L"number accepted as a time point");
      Assert::IsTrue(json_serializer<utc_seconds>::is_default({}));
    }

    TEST_METHOD(TestDurationCountsItsOwnUnit)
    {
      Assert::AreEqual<string>("1500", stringify_json(1500ms));
      Assert::AreEqual<string>("90", stringify_json(90s));
      Assert::AreEqual<string>("1.5", stringify_json(duration<double>(1.5)));

      Assert::IsTrue(1500ms == try_parse_json<milliseconds>("1500"));
      Assert::IsTrue(-3min == try_parse_json<minutes>("-3"));
      Assert::IsTrue(duration<double>(2.5) == try_parse_json<duration<double>>("2.5"));
      Assert::IsTrue(duration<float, milli>(0.25f) == try_parse_json<duration<float, milli>>("0.25"));

      Assert::IsTrue(json_serializer<milliseconds>::is_default(0ms));
      Assert::IsFalse(json_serializer<milliseconds>::is_default(1ms));
    }

    TEST_METHOD(TestDurationTruncatesFractions)
    {
      Assert::IsTrue(1ms == try_parse_json<milliseconds>("1.9"));
      Assert::IsTrue(-1ms == try_parse_json<milliseconds>("-1.9"));
      Assert::IsTrue(duration<uint32_t>(0) == try_parse_json<duration<uint32_t>>("-0.5"), L"truncates to zero before the range check");
    }

    TEST_METHOD(TestDurationKeepsCountsUpToTheSafeIntegerLimit)
    {
      //Json numbers are doubles, which hold every integer up to 2^53 exactly
      auto limit = nanoseconds(int64_t(1) << 53);
      Assert::AreEqual<string>("9007199254740992", stringify_json(limit));
      Assert::IsTrue(limit == try_parse_json<nanoseconds>(stringify_json(limit)));
      Assert::IsTrue(limit - 1ns == try_parse_json<nanoseconds>(stringify_json(limit - 1ns)));
      Assert::IsTrue(-limit == try_parse_json<nanoseconds>(stringify_json(-limit)));
    }

    TEST_METHOD(TestDurationRejectsCountsOutsideItsRange)
    {
      Assert::IsTrue(duration<int8_t>(127) == try_parse_json<duration<int8_t>>("127"));
      Assert::IsTrue(duration<int8_t>(-128) == try_parse_json<duration<int8_t>>("-128"));
      Assert::IsTrue(duration<int8_t>(127) == try_parse_json<duration<int8_t>>("127.9"), L"fraction above the maximum");
      Assert::IsFalse(try_parse_json<duration<int8_t>>("128").has_value(), L"count above the maximum accepted");
      Assert::IsFalse(try_parse_json<duration<int8_t>>("-129").has_value(), L"count below the minimum accepted");
      Assert::IsFalse(try_parse_json<duration<uint32_t>>("-1").has_value(), L"negative count accepted for an unsigned duration");

      //The largest 64 bit integer rounds up to 2^63 as a double, which no longer fits
      Assert::IsFalse(try_parse_json<nanoseconds>("9223372036854775807").has_value(), L"2^63 accepted");
      Assert::IsFalse(try_parse_json<nanoseconds>("1e300").has_value(), L"huge count accepted");
      Assert::IsTrue(try_parse_json<nanoseconds>("-9223372036854775808").has_value(), L"minimum of 64 bits rejected");
    }

    TEST_METHOD(TestDurationRejectsOtherJson)
    {
      Assert::IsFalse(try_parse_json<milliseconds>(R"("1500")").has_value(), L"string accepted as a duration");
      Assert::IsFalse(try_parse_json<milliseconds>("null").has_value(), L"null accepted as a duration");
      Assert::IsFalse(try_parse_json<milliseconds>("true").has_value(), L"boolean accepted as a duration");

      milliseconds value;
      Assert::IsFalse(json_serializer<milliseconds>::from_json(nullptr, value), L"missing json accepted");
    }

    TEST_METHOD(TestDurationSchema)
    {
      auto schema = timed_event::json_description.to_json();
      auto* length = as_object(as_object(as_object(schema)->at("properties"))->at("length"));
      Assert::AreEqual<string>("number", length->get_value<string>("type"));
      Assert::AreEqual<string>("in milliseconds", length->get_value<string>("description"));
      Assert::AreEqual(0.0, length->get_value<double>("minimum"));

      auto validate = [](string text) {
        string_view view = text;
        auto json = json_value::from_string(view);
        return json_object_schema<timed_event>{}.validate(*json);
      };

      Assert::IsTrue(bool(validate(R"({"start":"2026-11-29T14:00:00Z","length":1500})")), L"valid duration rejected");
      Assert::AreEqual<string>("'length': Must be at least 0.", validate(R"({"start":"2026-11-29T14:00:00Z","length":-1})").error());
      Assert::AreEqual<string>("'length': Must be a number.", validate(R"({"start":"2026-11-29T14:00:00Z","length":"1500"})").error());
    }

    TEST_METHOD(TestByteVectorIsBase64ByDefault)
    {
      vector<uint8_t> data{ 'f', 'o', 'o' };
      Assert::AreEqual<string>(R"("Zm9v")", stringify_json(data));
      Assert::AreEqual<string>(R"("")", stringify_json(vector<uint8_t>{}));

      auto parsed = try_parse_json<vector<uint8_t>>(R"("Zm9v")");
      Assert::IsTrue(parsed.has_value(), L"base64 not parsed");
      Assert::IsTrue(data == *parsed, L"bytes changed in the round trip");

      Assert::IsFalse(try_parse_json<vector<uint8_t>>("[102,111,111]").has_value(), L"array of numbers accepted");
      Assert::IsFalse(try_parse_json<vector<uint8_t>>(R"("Zm9v!")").has_value(), L"invalid base64 accepted");

      //Other element types are still arrays
      Assert::AreEqual<string>("[1,2]", stringify_json(vector<int8_t>{ 1, 2 }));
      Assert::AreEqual<string>("[1,2]", stringify_json(vector<uint16_t>{ 1, 2 }));
    }

    TEST_METHOD(TestByteVectorsNestInsideOtherTypes)
    {
      vector<vector<uint8_t>> chunks{ { 'f', 'o', 'o' }, { 'b', 'a', 'r' } };
      Assert::AreEqual<string>(R"(["Zm9v","YmFy"])", stringify_json(chunks));
      Assert::IsTrue(chunks == try_parse_json<vector<vector<uint8_t>>>(R"(["Zm9v","YmFy"])"));

      map<string, vector<uint8_t>> named{ { "a", { 'f', 'o', 'o' } } };
      Assert::AreEqual<string>(R"({"a":"Zm9v"})", stringify_json(named));
      Assert::IsTrue(named == try_parse_json<map<string, vector<uint8_t>>>(R"({"a":"Zm9v"})"));

      optional<vector<uint8_t>> maybe{ vector<uint8_t>{ 'f', 'o', 'o' } };
      Assert::AreEqual<string>(R"("Zm9v")", stringify_json(maybe));
    }

    TEST_METHOD(TestByteVectorProperties)
    {
      default_blob source;
      Assert::AreEqual<string>(R"({"data":""})", stringify_json(source), L"empty buffers which are not required are left out");

      source.data = { 0x00, 0x01, 0xfe, 0xff };
      source.extra = vector<uint8_t>{ 'f', 'o', 'o' };
      source.chunks = { { 'b', 'a', 'r' } };

      auto parsed = try_parse_json<default_blob>(stringify_json(source));
      Assert::IsTrue(parsed.has_value(), L"object not parsed");
      Assert::IsTrue(source.data == parsed->data);
      Assert::IsTrue(source.extra == parsed->extra);
      Assert::IsTrue(source.chunks == parsed->chunks);
    }

    TEST_METHOD(TestBase64Schema)
    {
      auto schema = default_blob::json_description.to_json();
      auto* properties = as_object(as_object(schema)->at("properties"));

      auto* data = as_object(properties->at("data"));
      Assert::AreEqual<string>("string", data->get_value<string>("type"));
      Assert::AreEqual<string>("base64", data->get_value<string>("contentEncoding"));
      Assert::AreEqual<string>("payload", data->get_value<string>("description"));

      auto* extra = as_object(properties->at("extra"));
      Assert::IsTrue(extra->get_value<vector<string>>("type") == vector<string>{ "string", "null" });
      Assert::AreEqual<string>("base64", extra->get_value<string>("contentEncoding"));

      auto* chunks = as_object(properties->at("chunks"));
      Assert::AreEqual<string>("array", chunks->get_value<string>("type"));
      Assert::AreEqual<string>("base64", as_object(chunks->at("items"))->get_value<string>("contentEncoding"));

      //The converter writes the same form, so it gets the same schema
      auto blobSchema = binary_blob::json_description.to_json();
      auto* blobData = as_object(as_object(as_object(blobSchema)->at("properties"))->at("data"));
      Assert::AreEqual<string>("base64", blobData->get_value<string>("contentEncoding"));
    }

    TEST_METHOD(TestBase64SchemaValidation)
    {
      auto validate = [](string text) {
        string_view view = text;
        auto json = json_value::from_string(view);
        return json_object_schema<default_blob>{}.validate(*json);
      };

      Assert::IsTrue(bool(validate(R"({"data":"Zm9v","extra":null,"chunks":["YmFy",""]})")), L"valid object rejected");
      Assert::AreEqual<string>("'data': Must be base64 encoded data.", validate(R"({"data":"Zm9v!"})").error());
      Assert::AreEqual<string>("'data': Must be a string.", validate(R"({"data":[1,2,3]})").error());
      Assert::AreEqual<string>("'extra': Must be base64 encoded data.", validate(R"({"data":"","extra":"???"})").error());
      Assert::AreEqual<string>("'chunks': Item 1: Must be base64 encoded data.", validate(R"({"data":"","chunks":["YmFy","Y"]})").error());
    }

    TEST_METHOD(TestUuidRoundTrip)
    {
      uuid id{ "01234567-89AB-CDEF-0123-456789ABCDEF" };
      Assert::AreEqual<string>(R"("01234567-89ab-cdef-0123-456789abcdef")", stringify_json(id), L"uuid is not written in lowercase");

      auto parsed = try_parse_json<uuid>(R"("01234567-89ab-cdef-0123-456789abcdef")");
      Assert::IsTrue(parsed.has_value(), L"uuid not parsed");
      Assert::IsTrue(id == *parsed, L"uuid changed in the round trip");
    }

    TEST_METHOD(TestUuidRejectsInvalidJson)
    {
      Assert::IsFalse(try_parse_json<uuid>(R"("not-a-uuid")").has_value(), L"text accepted as a uuid");
      Assert::IsFalse(try_parse_json<uuid>(R"("0123456789abcdef0123456789abcdef")").has_value(), L"uuid without hyphens accepted");
      Assert::IsFalse(try_parse_json<uuid>("12").has_value(), L"number accepted as a uuid");
      Assert::IsFalse(try_parse_json<uuid>("null").has_value(), L"null accepted as a uuid");

      uuid value;
      Assert::IsFalse(json_serializer<uuid>::from_json(nullptr, value), L"missing json accepted");
    }

    TEST_METHOD(TestNilUuidIsDefault)
    {
      Assert::IsTrue(json_serializer<uuid>::is_default(uuid{}), L"nil uuid is not default");
      Assert::IsFalse(json_serializer<uuid>::is_default(uuid{ "00000000-0000-0000-0000-000000000001" }), L"non-nil uuid is default");

      //A nil uuid which is not required is left out, a required one is written
      tagged_record source;
      Assert::AreEqual<string>(R"({"id":"00000000-0000-0000-0000-000000000000"})", stringify_json(source));
    }

    TEST_METHOD(TestUuidProperties)
    {
      tagged_record source;
      source.id = uuid{ "01234567-89ab-cdef-0123-456789abcdef" };
      source.parent = uuid{ "fedcba98-7654-3210-fedc-ba9876543210" };
      source.origin = uuid{ "00000000-0000-0000-0000-000000000000" };
      source.label = { "draft" };

      auto parsed = try_parse_json<tagged_record>(stringify_json(source));
      Assert::IsTrue(parsed.has_value(), L"object not parsed");
      Assert::IsTrue(source.id == parsed->id);
      Assert::IsTrue(source.parent == parsed->parent);
      Assert::IsTrue(source.origin == parsed->origin, L"engaged optional holding the nil uuid was lost");
      Assert::IsTrue(source.label == parsed->label);
    }

    TEST_METHOD(TestUuidSchema)
    {
      auto schema = tagged_record::json_description.to_json();
      auto* properties = as_object(as_object(schema)->at("properties"));

      auto* id = as_object(properties->at("id"));
      Assert::AreEqual<string>("string", id->get_value<string>("type"));
      Assert::AreEqual<string>("uuid", id->get_value<string>("format"));
      Assert::AreEqual<string>("identity", id->get_value<string>("description"));

      auto* origin = as_object(properties->at("origin"));
      Assert::IsTrue(origin->get_value<vector<string>>("type") == vector<string>{ "string", "null" });
      Assert::AreEqual<string>("uuid", origin->get_value<string>("format"));

      auto* label = as_object(properties->at("label"));
      Assert::AreEqual<string>("string", label->get_value<string>("type"));
      Assert::AreEqual<string>("^[a-z]+$", label->get_value<string>("pattern"));
    }

    TEST_METHOD(TestUuidSchemaValidation)
    {
      auto validate = [](string text) {
        string_view view = text;
        auto json = json_value::from_string(view);
        return json_object_schema<tagged_record>{}.validate(*json);
      };

      Assert::IsTrue(bool(validate(R"({"id":"01234567-89AB-cdef-0123-456789abcdef","origin":null,"label":"draft"})")), L"valid object rejected");
      Assert::AreEqual<string>("'id': Must be a UUID, such as 01234567-89ab-cdef-0123-456789abcdef.", validate(R"({"id":"01234567"})").error());
      Assert::AreEqual<string>("'origin': Must be a UUID, such as 01234567-89ab-cdef-0123-456789abcdef.", validate(R"({"id":"01234567-89ab-cdef-0123-456789abcdef","origin":"none"})").error());
      Assert::AreEqual<string>("'id': Must be a string.", validate(R"({"id":12})").error());
      Assert::AreEqual<string>("'label': Must match the pattern ^[a-z]+$.", validate(R"({"id":"01234567-89ab-cdef-0123-456789abcdef","label":"Draft 2"})").error());
    }

    TEST_METHOD(TestTimePointSchema)
    {
      auto schema = timed_event::json_description.to_json();
      auto* properties = as_object(as_object(schema)->at("properties"));

      auto* start = as_object(properties->at("start"));
      Assert::AreEqual<string>("string", start->get_value<string>("type"));
      Assert::AreEqual<string>("date-time", start->get_value<string>("format"));
      Assert::AreEqual<string>("when it begins", start->get_value<string>("description"));

      auto* cancelled = as_object(properties->at("cancelled"));
      Assert::IsTrue(cancelled->get_value<vector<string>>("type") == vector<string>{ "string", "null" });
      Assert::AreEqual<string>("date-time", cancelled->get_value<string>("format"));
    }

    TEST_METHOD(TestTimePointSchemaValidation)
    {
      auto validate = [](string text) {
        string_view view = text;
        auto json = json_value::from_string(view);
        return json_object_schema<timed_event>{}.validate(*json);
      };

      Assert::IsTrue(bool(validate(R"({"start":"2026-11-29T14:00:00Z","end":"2026-11-29T16:00:00.5+01:00","cancelled":null})")), L"valid object rejected");
      Assert::IsFalse(bool(validate(R"({"start":"2026-11-29"})")), L"date without time accepted");
      Assert::IsFalse(bool(validate(R"({"start":1795961130})")), L"number accepted");
      Assert::IsFalse(bool(validate(R"({"end":"2026-11-29T14:00:00Z"})")), L"missing required time point accepted");

      Assert::AreEqual<string>("'start': Must be an RFC 3339 date-time, such as 2026-11-29T14:05:30Z.", validate(R"({"start":"soon"})").error());
      Assert::AreEqual<string>("'cancelled': Must be an RFC 3339 date-time, such as 2026-11-29T14:05:30Z.", validate(R"({"start":"2026-11-29T14:00:00Z","cancelled":"never"})").error());
    }
  };
}
