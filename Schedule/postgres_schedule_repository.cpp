#include "Schedule/postgres_schedule_repository.h"
#include <libpq-fe.h>
#include <string>
#include "Logging/logger.h"

namespace schedule_bot {
namespace {

LessonWeek ParseWeekStr(const char* w) {
  if (!w) return LessonWeek::kBoth;
  std::string s(w);
  if (s == "odd") return LessonWeek::kOdd;
  if (s == "even") return LessonWeek::kEven;
  return LessonWeek::kBoth;
}

}  // namespace

PostgresScheduleRepository::PostgresScheduleRepository(
    const std::string& conninfo)
    : conninfo_(conninfo) {}

PostgresScheduleRepository::~PostgresScheduleRepository() = default;

bool PostgresScheduleRepository::Load() {
  PGconn* conn = PQconnectdb(conninfo_.c_str());
  if (PQstatus(conn) != CONNECTION_OK) {
    LogError("storage",
             "PostgreSQL connection failed: " +
                 std::string(PQerrorMessage(conn)));
    PQfinish(conn);
    return false;
  }

  const char* query = R"(
    SELECT p.name, g.name, l.day, l.pair, l.pair_end, l.time, l.week, l.text
    FROM programs p
    JOIN groups g ON g.program_id = p.id
    LEFT JOIN lessons l ON l.group_id = g.id
    ORDER BY p.name, g.name, l.day, l.pair;
  )";

  PGresult* res = PQexec(conn, query);
  if (PQresultStatus(res) != PGRES_TUPLES_OK) {
    LogError("storage",
             "PostgreSQL query failed: " + std::string(PQerrorMessage(conn)));
    PQclear(res);
    PQfinish(conn);
    return false;
  }

  db_ = ScheduleDb();
  Program* current_p = nullptr;
  Group* current_g = nullptr;

  for (int i = 0; i < PQntuples(res); ++i) {
    std::string p_name = PQgetvalue(res, i, 0);
    std::string g_name = PQgetvalue(res, i, 1);

    if (!current_p || current_p->name != p_name) {
      db_.programs.push_back({p_name, {}});
      current_p = &db_.programs.back();
      current_g = nullptr;
    }
    if (!current_g || current_g->name != g_name) {
      current_p->groups.push_back({g_name, {}});
      current_g = &current_p->groups.back();
    }

    if (!PQgetisnull(res, i, 2)) {
      Lesson l;
      std::string day = PQgetvalue(res, i, 2);
      l.pair = std::stoi(PQgetvalue(res, i, 3));
      l.pair_end = std::stoi(PQgetvalue(res, i, 4));
      l.time = PQgetvalue(res, i, 5);
      l.week = ParseWeekStr(PQgetvalue(res, i, 6));
      l.text = PQgetvalue(res, i, 7);
      current_g->days[day].push_back(std::move(l));
    }
  }

  PQclear(res);
  PQfinish(conn);
  last_updated_ = "Loaded from PostgreSQL";
  return true;
}

std::vector<std::string> PostgresScheduleRepository::GetPrograms() const {
  std::vector<std::string> res;
  for (const auto& p : db_.programs) res.push_back(p.name);
  return res;
}

std::vector<std::string> PostgresScheduleRepository::GetGroups(
    const std::string& program) const {
  std::vector<std::string> res;
  for (const auto& p : db_.programs) {
    if (p.name == program) {
      for (const auto& g : p.groups) res.push_back(g.name);
      break;
    }
  }
  return res;
}

std::vector<Lesson> PostgresScheduleRepository::GetDaySchedule(
    const std::string& group, const std::string& day, LessonWeek week) const {
  std::vector<Lesson> result;
  for (const auto& p : db_.programs) {
    for (const auto& g : p.groups) {
      if (g.name == group) {
        auto it = g.days.find(day);
        if (it != g.days.end()) {
          for (const auto& l : it->second) {
            if (l.week == LessonWeek::kBoth || l.week == week) {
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

std::string PostgresScheduleRepository::GetLastUpdated() const {
  return last_updated_;
}

}  // namespace schedule_bot
