#ifndef SCHEDULE_BOT_SCHEDULE_MODEL_H_
#define SCHEDULE_BOT_SCHEDULE_MODEL_H_

#include <map>
#include <string>
#include <vector>

namespace schedule_bot {

// Переименовано из WeekParity, чтобы не конфликтовать с enum из schedule_logic.h.
enum class LessonWeek { kBoth, kOdd, kEven };

struct Lesson {
  int pair = 0;
  int pair_end = 0;
  std::string time;
  LessonWeek week = LessonWeek::kBoth;
  std::string text;
};

struct Group {
  std::string name;
  std::map<std::string, std::vector<Lesson>> days;
};

struct Program {
  std::string name;
  std::vector<Group> groups;
};

struct ScheduleDb {
  std::vector<Program> programs;
  std::string last_updated;
};

}  // namespace schedule_bot

#endif  // SCHEDULE_BOT_SCHEDULE_MODEL_H_
