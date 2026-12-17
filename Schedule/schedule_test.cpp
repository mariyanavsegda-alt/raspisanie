#include <gtest/gtest.h>
#include <cstdio>
#include <fstream>
#include "Schedule/json_schedule_repository.h"
#include "Schedule/schedule_json_parser.h"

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

TEST(ScheduleParserTest, ParsesValidJson) {
  CreateTempJson("test_valid.json", kValidJson);
  auto db = ParseScheduleJson("test_valid.json");
  ASSERT_TRUE(db.has_value());
  ASSERT_EQ(db->programs.size(), 1U);
  EXPECT_EQ(db->programs[0].name, "ИСТ");
  ASSERT_EQ(db->programs[0].groups.size(), 1U);
  EXPECT_EQ(db->programs[0].groups[0].days["Понедельник"].size(), 3U);
  std::remove("test_valid.json");
}

TEST(ScheduleParserTest, HandlesMissingFile) {
  auto db = ParseScheduleJson("no_such_file.json");
  EXPECT_FALSE(db.has_value());
}

TEST(ScheduleParserTest, HandlesCorruptedJson) {
  CreateTempJson("test_broken.json", "{ broken json }");
  auto db = ParseScheduleJson("test_broken.json");
  EXPECT_FALSE(db.has_value());
  std::remove("test_broken.json");
}

TEST(JsonScheduleRepositoryTest, FiltersByWeekParity) {
  CreateTempJson("test_repo.json", kValidJson);
  JsonScheduleRepository repo("test_repo.json");
  ASSERT_TRUE(repo.Load());

  auto odd_lessons =
      repo.GetDaySchedule("25 ИСТ-1-1", "Понедельник", LessonWeek::kOdd);
  ASSERT_EQ(odd_lessons.size(), 2U);
  EXPECT_EQ(odd_lessons[0].text, "Математика");
  EXPECT_EQ(odd_lessons[1].text, "Физкультура");

  auto even_lessons =
      repo.GetDaySchedule("25 ИСТ-1-1", "Понедельник", LessonWeek::kEven);
  ASSERT_EQ(even_lessons.size(), 2U);
  EXPECT_EQ(even_lessons[0].text, "Физика");
  EXPECT_EQ(even_lessons[1].text, "Физкультура");

  std::remove("test_repo.json");
}

}  // namespace
}  // namespace schedule_bot
