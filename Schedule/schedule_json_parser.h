#ifndef SCHEDULE_BOT_SCHEDULE_JSON_PARSER_H_
#define SCHEDULE_BOT_SCHEDULE_JSON_PARSER_H_

#include <optional>
#include <string>
#include "Schedule/schedule_model.h"

namespace schedule_bot {

std::optional<ScheduleDb> ParseScheduleJson(const std::string& file_path);

} 

#endif  
