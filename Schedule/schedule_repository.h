#ifndef SCHEDULE_BOT_SCHEDULE_REPOSITORY_H_
#define SCHEDULE_BOT_SCHEDULE_REPOSITORY_H_

#include <string>
#include <vector>
#include "Schedule/schedule_model.h"

namespace schedule_bot {

class IScheduleRepository {
 public:
  virtual ~IScheduleRepository() = default;

  virtual bool Load() = 0;
  virtual std::vector<std::string> GetPrograms() const = 0;
  virtual std::vector<std::string> GetGroups(
      const std::string& program) const = 0;
  virtual std::vector<Lesson> GetDaySchedule(const std::string& group,
                                             const std::string& day,
                                             LessonWeek week) const = 0;
  virtual std::string GetLastUpdated() const = 0;
};

}  // namespace schedule_bot

#endif  // SCHEDULE_BOT_SCHEDULE_REPOSITORY_H_
