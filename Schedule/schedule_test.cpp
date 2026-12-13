#include <catch2/catch_test_macros.hpp>
#include "Schedule/schedule_json_parser.h"
#include "Schedule/json_schedule_repository.h"
#include <fstream>

namespace schedule_bot {
namespace {

const char* kValidJson = R"({
  "programs": [
    {
      "name": "ИСТ",
      "groups": [
        {
          "name": "25 ИСТ-1-1",
          "days": {
            "Понедельник": [
              {"pair": 1, "pair_end": 1, "time": "8:00", "week": "odd", "text": "Математика"},
              {"pair": 2, "pair_end": 2, "time": "9:45", "week": "even", "text": "Физика"},
              {"pair": 3, "pair_end": 3, "time": "11:35", "week": "both", "text": "Физкультура"}
            ]
          }
        }
      ]
    }
  ]
})";

void CreateTempJson(const std::string& path, const std::string& content) {
  std::ofstream out(path);
  out << content;
}

}  // namespace

TEST_CASE("ParseScheduleJson parses valid JSON", "[schedule][parser]") {
  CreateTempJson("test_valid.json", kValidJson);
  auto db = ParseScheduleJson("test_valid.json");
  
  REQUIRE(db.has_value());
  REQUIRE(db->programs.size() == 1);
  CHECK(db->programs[0].name == "ИСТ");
  REQUIRE(db->programs[0].groups.size() == 1);
  CHECK(db->programs[0].groups[0].days["Понедельник"].size() == 3);
  
  std::remove("test_valid.json");
}

TEST_CASE("ParseScheduleJson handles missing file", "[schedule][parser]") {
  auto db = ParseScheduleJson("no_such_file.json");
  CHECK_FALSE(db.has_value());
}

TEST_CASE("ParseScheduleJson handles corrupted JSON", "[schedule][parser]") {
  CreateTempJson("test_broken.json", "{ broken json }");
  auto db = ParseScheduleJson("test_broken.json");
  CHECK_FALSE(db.has_value());
  std::remove("test_broken.json");
}

TEST_CASE("JsonScheduleRepository filters by week parity", "[schedule][repo]") {
  CreateTempJson("test_repo.json", kValidJson);
  JsonScheduleRepository repo("test_repo.json");
  REQUIRE(repo.Load());

  auto odd_lessons = repo.GetDaySchedule("25 ИСТ-1-1", "Понедельник", WeekParity::kOdd);
  REQUIRE(odd_lessons.size() == 2);
  CHECK(odd_lessons[0].text == "Математика");
  CHECK(odd_lessons[1].text == "Физкультура");

  auto even_lessons = repo.GetDaySchedule("25 ИСТ-1-1", "Понедельник", WeekParity::kEven);
  REQUIRE(even_lessons.size() == 2);
  CHECK(even_lessons[0].text == "Физика");
  CHECK(even_lessons[1].text == "Физкультура");

  std::remove("test_repo.json");
}

}  // namespace schedule_bot
