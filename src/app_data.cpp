#include "app_data.hpp"

#include <algorithm>
#include <cstdio>
#include <numeric>
#include <set>

bool
GradeFilter::Matches (const Session &session) const
{
  if (!groupId.empty () && session.groupId != groupId)
    {
      return false;
    }
  if (!allModes && session.mode != mode)
    {
      return false;
    }
  if (hasFrom && session.timestamp < from)
    {
      return false;
    }
  if (hasTo && session.timestamp > to)
    {
      return false;
    }
  return true;
}

const Student *
AppData::FindStudent (const std::string &id) const
{
  auto it = std::find_if (students.begin (), students.end (),
                          [&id] (const Student &s) { return s.id == id; });
  return it == students.end () ? nullptr : &*it;
}

const Group *
AppData::FindGroup (const std::string &id) const
{
  auto it = std::find_if (groups.begin (), groups.end (),
                          [&id] (const Group &g) { return g.id == id; });
  return it == groups.end () ? nullptr : &*it;
}

Student *
AppData::FindStudent (const std::string &id)
{
  return const_cast<Student *> (
      static_cast<const AppData *> (this)->FindStudent (id));
}

Group *
AppData::FindGroup (const std::string &id)
{
  return const_cast<Group *> (
      static_cast<const AppData *> (this)->FindGroup (id));
}

Session *
AppData::FindSession (std::uint32_t id)
{
  return const_cast<Session *> (
      static_cast<const AppData *> (this)->FindSession (id));
}

const Session *
AppData::FindSession (std::uint32_t id) const
{
  auto it = std::find_if (sessions.begin (), sessions.end (),
                          [&id] (const Session &s) { return s.id == id; });
  return it == sessions.end () ? nullptr : &*it;
}

bool
AppData::HasStudent (const std::string &id) const
{
  return FindStudent (id) != nullptr;
}

bool
AppData::HasGroup (const std::string &id) const
{
  return FindGroup (id) != nullptr;
}

std::uint32_t
AppData::NextSessionId ()
{
  return nextSessionId++;
}

std::vector<const Student *>
AppData::MembersOf (const std::string &groupId) const
{
  std::vector<const Student *> members;
  for (const auto &student : students)
    {
      if (student.groupId == groupId)
        {
          members.push_back (&student);
        }
    }
  return members;
}

std::vector<const Session *>
AppData::SessionsOfGroup (const std::string &groupId) const
{
  std::vector<const Session *> result;
  for (const auto &session : sessions)
    {
      if (session.groupId == groupId)
        {
          result.push_back (&session);
        }
    }
  std::sort (result.begin (), result.end (),
             [] (const Session *a, const Session *b)
               {
                 return std::make_pair (a->timestamp, a->id)
                        < std::make_pair (b->timestamp, b->id);
               });
  return result;
}

std::vector<const Session *>
AppData::AllSessionsOrdered () const
{
  std::vector<const Session *> result;
  result.reserve (sessions.size ());
  for (const auto &session : sessions)
    {
      result.push_back (&session);
    }
  std::sort (result.begin (), result.end (),
             [] (const Session *a, const Session *b)
               {
                 return std::make_pair (a->timestamp, a->id)
                        < std::make_pair (b->timestamp, b->id);
               });
  return result;
}

std::vector<const SessionScore *>
AppData::ScoresOfSession (std::uint32_t sessionId) const
{
  std::vector<const SessionScore *> result;
  for (const auto &score : scores)
    {
      if (score.sessionId == sessionId)
        {
          result.push_back (&score);
        }
    }
  return result;
}

SessionStats
AppData::StatsForSession (std::uint32_t sessionId) const
{
  SessionStats stats;
  for (const auto &score : scores)
    {
      if (score.sessionId == sessionId)
        {
          stats.gradedCount++;
          stats.average += score.score;
        }
    }
  if (stats.gradedCount > 0)
    {
      stats.average /= stats.gradedCount;
    }
  return stats;
}

StudentStats
AppData::StatsForStudent (const std::string &studentId,
                          const GradeFilter &filter) const
{
  StudentStats stats;
  for (const auto &score : scores)
    {
      if (score.studentId != studentId)
        {
          continue;
        }
      const Session *session = FindSession (score.sessionId);
      if (session == nullptr || !filter.Matches (*session))
        {
          continue;
        }
      stats.sessionCount++;
      stats.cumulative += score.score;
    }
  if (stats.sessionCount > 0)
    {
      stats.average = stats.cumulative / stats.sessionCount;
    }
  return stats;
}

void
AppData::RenameStudent (const std::string &oldId, const std::string &newId)
{
  for (auto &student : students)
    {
      if (student.id == oldId)
        {
          student.id = newId;
        }
    }
  for (auto &score : scores)
    {
      if (score.studentId == oldId)
        {
          score.studentId = newId;
        }
    }
}

std::string
AppData::NextGroupId () const
{
  std::set<std::string> used;
  for (const auto &group : groups)
    {
      used.insert (group.id);
    }

  // "G01", "G02", ... zero-padded to two digits; past 99 the number keeps
  // its natural width ("G100"). Reuses the first free slot, so deleting a
  // group frees its ID for the next one.
  for (int number = 1;; ++number)
    {
      char candidate[16];
      std::snprintf (candidate, sizeof (candidate), "G%02d", number);
      if (used.count (candidate) == 0)
        {
          return candidate;
        }
    }
}

void
AppData::RemoveScoresOfSession (std::uint32_t sessionId)
{
  scores.erase (std::remove_if (scores.begin (), scores.end (),
                                [sessionId] (const SessionScore &score)
                                  { return score.sessionId == sessionId; }),
                scores.end ());
}

void
AppData::RemoveStudent (const std::string &id)
{
  students.erase (std::remove_if (students.begin (), students.end (),
                                  [&id] (const Student &s)
                                    { return s.id == id; }),
                  students.end ());
  scores.erase (std::remove_if (scores.begin (), scores.end (),
                                [&id] (const SessionScore &score)
                                  { return score.studentId == id; }),
                scores.end ());
}

void
AppData::RemoveGroup (const std::string &id)
{
  for (auto it = sessions.begin (); it != sessions.end ();)
    {
      if (it->groupId == id)
        {
          RemoveScoresOfSession (it->id);
          it = sessions.erase (it);
        }
      else
        {
          ++it;
        }
    }
  for (auto &student : students)
    {
      if (student.groupId == id)
        {
          student.groupId.clear ();
        }
    }
  groups.erase (std::remove_if (groups.begin (), groups.end (),
                                [&id] (const Group &g) { return g.id == id; }),
                groups.end ());
}

void
AppData::RemoveSession (std::uint32_t id)
{
  RemoveScoresOfSession (id);
  sessions.erase (std::remove_if (sessions.begin (), sessions.end (),
                                  [id] (const Session &s)
                                    { return s.id == id; }),
                  sessions.end ());
}

void
AppData::Sanitize ()
{
  sessions.erase (std::remove_if (sessions.begin (), sessions.end (),
                                  [this] (const Session &session)
                                    { return !HasGroup (session.groupId); }),
                  sessions.end ());

  scores.erase (std::remove_if (scores.begin (), scores.end (),
                                [this] (const SessionScore &score)
                                  {
                                    return FindSession (score.sessionId)
                                               == nullptr
                                           || !HasStudent (score.studentId);
                                  }),
                scores.end ());

  for (auto &student : students)
    {
      if (!student.groupId.empty () && !HasGroup (student.groupId))
        {
          student.groupId.clear ();
        }
    }

  std::uint32_t maxId = 0;
  for (const auto &session : sessions)
    {
      maxId = std::max (maxId, session.id);
    }
  nextSessionId = std::max (nextSessionId, maxId + 1);
}
