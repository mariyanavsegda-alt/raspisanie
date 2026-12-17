#include "Schedule/schedule_json_parser.h"
#include <fstream>
#include <nlohmann/json.hpp>
#include "Logging/logger.h"

namespace schedule_bot {
namespace {

LessonWeek ParseWeek(const std::string& w) {
  if (w == "odd") return LessonWeek::kOdd;
  if (w == "even") return LessonWeek::kEven;
  return LessonWeek::kBoth;
}

}  // namespace

std::optional<ScheduleDb> ParseScheduleJson(const std::string& file_path) {
  std::ifstream file(file_path);
  if (!file) {
    LogError("storage", "failed to open schedule file: " + file_path);
    return std::nullopt;
  }

  nlohmann::json j;
  try {
    file >> j;
  } catch (const std::exception& e) {
    LogError("storage",
             "invalid or corrupted schedule json: " + std::string(e.what()));
    return std::nullopt;
  }

  if (!j.contains("programs") || !j["programs"].is_array()) {
    LogError("storage", "invalid schedule json: missing 'programs'");
    return std::nullopt;
  }

  ScheduleDb db;
  try {
    for (const auto& p_json : j["programs"]) {
      Program prog;
      prog.name = p_json.value("name", "Unknown");
      if (p_json.contains("groups") && p_json["groups"].is_array()) {
        for (const auto& g_json : p_json["groups"]) {
          Group grp;
          grp.name = g_json.value("name", "Unknown");
          if (g_json.contains("days") && g_json["days"].is_object()) {
            for (auto it = g_json["days"].begin();
                 it != g_json["days"].end(); ++it) {
              std::vector<Lesson> lessons;
              for (const auto& l_json : it.value()) {
                Lesson l;
                l.pair = l_json.value("pair", 0);
                l.pair_end = l_json.value("pair_end", 0);
                l.time = l_json.value("time", "");
                l.week = ParseWeek(l_json.value("week", "both"));
                l.text = l_json.value("text", "");
                lessons.push_back(std::move(l));
              }
              grp.days[it.key()] = std::move(lessons);
            }
          }
          prog.groups.push_back(std::move(grp));
        }
      }
      db.programs.push_back(std::move(prog));
    }
  } catch (const std::exception& e) {
    LogError("storage",
             "error parsing schedule json structure: " + std::string(e.what()));
    return std::nullopt;
  }

  return db;
}

}  // namespace schedule_bot
