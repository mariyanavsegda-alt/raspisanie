#ifndef SCHEDULE_BOT_SCHEDULE_SERVICE_H_
#define SCHEDULE_BOT_SCHEDULE_SERVICE_H_

#include <memory>
#include <string>
#include "Schedule/schedule_repository.h"

namespace schedule_bot {

class ScheduleService {
 public:
  ScheduleService(std::unique_ptr<IScheduleRepository> primary,
                  std::unique_ptr<IScheduleRepository> fallback);

  std::vector<std::string> GetPrograms() const;
  std::vector<std::string> GetGroups(const std::string& program) const;
  std::vector<Lesson> GetDay(const std::string& group, 
                             const std::string& day, 
                             WeekParity parity) const;
  std::string GetDataSourceInfo() const;

 private:
  std::unique_ptr<IScheduleRepository> active_repo_;
  std::string source_info_;
};

}  // namespace schedule_bot

#endif  // SCHEDULE_BOT_SCHEDULE_SERVICE_H_
