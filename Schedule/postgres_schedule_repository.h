#ifndef SCHEDULE_BOT_POSTGRES_SCHEDULE_REPOSITORY_H_
#define SCHEDULE_BOT_POSTGRES_SCHEDULE_REPOSITORY_H_

#include "Schedule/schedule_repository.h"

namespace schedule_bot {

class PostgresScheduleRepository : public IScheduleRepository {
 public:
  explicit PostgresScheduleRepository(const std::string& conninfo);
  ~PostgresScheduleRepository() override;

  bool Load() override;
  std::vector<std::string> GetPrograms() const override;
  std::vector<std::string> GetGroups(
      const std::string& program) const override;
  std::vector<Lesson> GetDaySchedule(const std::string& group,
                                     const std::string& day,
                                     LessonWeek week) const override;
  std::string GetLastUpdated() const override;

 private:
  std::string conninfo_;
  ScheduleDb db_;
  std::string last_updated_;
};

}  // namespace schedule_bot

#endif  // SCHEDULE_BOT_POSTGRES_SCHEDULE_REPOSITORY_H_
