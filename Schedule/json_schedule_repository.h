#ifndef SCHEDULE_BOT_JSON_SCHEDULE_REPOSITORY_H_
#define SCHEDULE_BOT_JSON_SCHEDULE_REPOSITORY_H_

#include "Schedule/schedule_repository.h"

namespace schedule_bot {

class JsonScheduleRepository : public IScheduleRepository {
 public:
  explicit JsonScheduleRepository(const std::string& file_path);
  bool Load() override;
  std::vector<std::string> GetPrograms() const override;
  std::vector<std::string> GetGroups(
      const std::string& program) const override;
  std::vector<Lesson> GetDaySchedule(const std::string& group,
                                     const std::string& day,
                                     LessonWeek week) const override;
  std::string GetLastUpdated() const override;

 private:
  std::string file_path_;
  ScheduleDb db_;
  std::string last_updated_;
};

}  // namespace schedule_bot

#endif  // SCHEDULE_BOT_JSON_SCHEDULE_REPOSITORY_H_
