#include "Schedule/schedule_service.h"
#include <utility>
#include "Logging/logger.h"

namespace schedule_bot {

ScheduleService::ScheduleService(std::unique_ptr<IScheduleRepository> primary,
                                 std::unique_ptr<IScheduleRepository> fallback) {
  if (primary && primary->Load()) {
    active_repo_ = std::move(primary);
    source_info_ = active_repo_->GetLastUpdated();
    LogInfo("storage", "Loaded schedule from primary source");
  } else if (fallback && fallback->Load()) {
    active_repo_ = std::move(fallback);
    source_info_ = "Fallback: " + active_repo_->GetLastUpdated();
    LogWarning("storage",
               "Primary source failed, using fallback (ФТ-5.1)");
  } else {
    LogError("storage", "Failed to load schedule from any source");
  }
}

std::vector<std::string> ScheduleService::GetPrograms() const {
  return active_repo_ ? active_repo_->GetPrograms()
                      : std::vector<std::string>{};
}

std::vector<std::string> ScheduleService::GetGroups(
    const std::string& program) const {
  return active_repo_ ? active_repo_->GetGroups(program)
                      : std::vector<std::string>{};
}

std::vector<Lesson> ScheduleService::GetDay(const std::string& group,
                                            const std::string& day,
                                            LessonWeek week) const {
  return active_repo_ ? active_repo_->GetDaySchedule(group, day, week)
                      : std::vector<Lesson>{};
}

std::string ScheduleService::GetDataSourceInfo() const {
  return source_info_;
}

}  // namespace schedule_bot
