#include "Schedule/json_schedule_repository.h"
#include "Schedule/schedule_json_parser.h"
#include <algorithm>

namespace schedule_bot {

JsonScheduleRepository::JsonScheduleRepository(const std::string& file_path)
    : file_path_(file_path) {}

bool JsonScheduleRepository::Load() {
  auto parsed = ParseScheduleJson(file_path_);
  if (!parsed) return false;
  db_ = std::move(*parsed);
  last_updated_ = "Loaded from file: " + file_path_;
  return true;
}

std::vector<std::string> JsonScheduleRepository::GetPrograms() const {
  std::vector<std::string> res;
  for (const auto& p : db_.programs) res.push_back(p.name);
  return res;
}

std::vector<std::string> JsonScheduleRepository::GetGroups(const std::string& program) const {
  std::vector<std::string> res;
  for (const auto& p : db_.programs) {
    if (p.name == program) {
      for (const auto& g : p.groups) res.push_back(g.name);
      break;
    }
  }
  return res;
}

std::vector<Lesson> JsonScheduleRepository::GetDaySchedule(
    const std::string& group, const std::string& day, WeekParity parity) const {
  std::vector<Lesson> result;
  for (const auto& p : db_.programs) {
    for (const auto& g : p.groups) {
      if (g.name == group) {
        auto it = g.days.find(day);
        if (it != g.days.end()) {
          for (const auto& l : it->second) {
            if (l.week == WeekParity::kBoth || l.week == parity) {
              result.push_back(l);
            }
          }
        }
        return result;
      }
    }
  }
  return result;
}

std::string JsonScheduleRepository::GetLastUpdated() const {
  return last_updated_;
}

}  // namespace schedule_bot
