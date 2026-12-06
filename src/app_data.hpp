#pragma once

#include <cstdint>
#include <ctime>
#include <string>
#include <vector>

#include "group.hpp"
#include "session.hpp"
#include "session_score.hpp"
#include "student.hpp"

// Constraints applied when listing sessions or calculating grades.
struct GradeFilter
{
  std::time_t from = 0;
  std::time_t to = 0;
  bool hasFrom = false;
  bool hasTo = false;
  bool allModes = true;
  SessionMode mode = SessionMode::Online;
  std::string groupId; // empty means all groups

  [[nodiscard]] bool Matches (const Session &session) const;
};

struct StudentStats
{
  int sessionCount = 0;
  double cumulative = 0.0;
  double average = 0.0;
};

struct SessionStats
{
  int gradedCount = 0;
  double average = 0.0;
};

// Holds every record of one document and enforces referential integrity:
// scores always reference an existing student and session, sessions always
// reference an existing group, and a student belongs to at most one group.
class AppData
{
public:
  std::vector<Student> students;
  std::vector<Group> groups;
  std::vector<Session> sessions;
  std::vector<SessionScore> scores;
  std::uint32_t nextSessionId = 1;

  [[nodiscard]] const Student *FindStudent (const std::string &id) const;
  [[nodiscard]] const Group *FindGroup (const std::string &id) const;
  [[nodiscard]] const Session *FindSession (std::uint32_t id) const;
  [[nodiscard]] Student *FindStudent (const std::string &id);
  [[nodiscard]] Group *FindGroup (const std::string &id);
  [[nodiscard]] Session *FindSession (std::uint32_t id);
  [[nodiscard]] bool HasStudent (const std::string &id) const;
  [[nodiscard]] bool HasGroup (const std::string &id) const;

  std::uint32_t NextSessionId ();

  [[nodiscard]] std::vector<const Student *>
  MembersOf (const std::string &groupId) const;

  // Sessions of one group, ordered chronologically.
  [[nodiscard]] std::vector<const Session *>
  SessionsOfGroup (const std::string &groupId) const;

  // All sessions of every group, ordered chronologically.
  [[nodiscard]] std::vector<const Session *> AllSessionsOrdered () const;

  [[nodiscard]] std::vector<const SessionScore *>
  ScoresOfSession (std::uint32_t sessionId) const;

  [[nodiscard]] SessionStats StatsForSession (std::uint32_t sessionId) const;

  // Grade summary of one student across all sessions (any group they
  // belonged to) that satisfy the filter.
  [[nodiscard]] StudentStats StatsForStudent (const std::string &studentId,
                                              const GradeFilter &filter) const;

  // Renames a student and updates every grade reference to it. Group IDs
  // are assigned automatically and never change.
  void RenameStudent (const std::string &oldId, const std::string &newId);

  // Generates the next free predefined group ID: "G01", "G02", ... Group
  // IDs do not follow the group name.
  [[nodiscard]] std::string NextGroupId () const;

  // Cascade deletes: removing a student drops their grades, removing a
  // group drops its sessions and grades and unassigns its members,
  // removing a session drops its grades.
  void RemoveStudent (const std::string &id);
  void RemoveGroup (const std::string &id);
  void RemoveSession (std::uint32_t id);
  void RemoveScoresOfSession (std::uint32_t sessionId);

  // Drops dangling references after loading a file so a partially
  // inconsistent document can never crash or corrupt further edits.
  void Sanitize ();
};
