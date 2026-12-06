#include "report.hpp"

#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "session_mode.hpp"
#include "utils.hpp"

namespace
{

std::string
escapeHtml (const std::string &text)
{
  std::string out;
  out.reserve (text.size ());
  for (char c : text)
    {
      switch (c)
        {
        case '&':
          out.append ("&amp;");
          break;
        case '<':
          out.append ("&lt;");
          break;
        case '>':
          out.append ("&gt;");
          break;
        case '\"':
          out.append ("&quot;");
          break;
        default:
          out.push_back (c);
        }
    }
  return out;
}

std::string
formatScore (double score)
{
  char buffer[32];
  std::snprintf (buffer, sizeof (buffer), "%.2f", score);
  return buffer;
}

std::string
groupLabel (const AppData &data, const std::string &groupId)
{
  const Group *group = data.FindGroup (groupId);
  if (group == nullptr)
    {
      return escapeHtml (groupId);
    }
  return escapeHtml (group->name) + " <span class=\"muted\">("
         + escapeHtml (group->id) + ")</span>";
}

std::string
page (const std::string &title, const std::string &body)
{
  return "<!DOCTYPE html>\n"
         "<html>\n"
         "<head>\n"
         "<meta charset=\"utf-8\">\n"
         "<title>"
         + escapeHtml (title)
         + "</title>\n"
           "<style>\n"
           "body{font-family:-apple-system,'Segoe UI',Arial,sans-serif;"
           "font-size:13px;color:#111;max-width:960px;margin:24px auto;"
           "padding:0 16px;}\n"
           "h1{font-size:20px;margin:0 0 4px;}\n"
           "h2{font-size:16px;margin:24px 0 4px;border-bottom:1px solid #999;"
           "padding-bottom:4px;}\n"
           "h3{font-size:13px;margin:14px 0 4px;}\n"
           "p{margin:4px 0;}\n"
           ".meta{color:#666;font-size:12px;}\n"
           ".muted{color:#666;font-weight:normal;font-size:12px;}\n"
           "table{border-collapse:collapse;width:100%;margin:6px 0 4px;"
           "font-size:12px;}\n"
           "th,td{border:1px solid #bbb;padding:3px 8px;text-align:left;}\n"
           "th{background:#eee;}\n"
           "td.num,th.num{text-align:right;white-space:nowrap;}\n"
           "tfoot td{background:#f5f5f5;font-weight:bold;}\n"
           ".stats{background:#f5f5f5;border:1px solid #bbb;padding:6px 10px;"
           "display:inline-block;margin:6px 0;}\n"
           "@media print{body{max-width:none;margin:0;}"
           "h2{page-break-after:avoid;}tr{page-break-inside:avoid;}}\n"
           "</style>\n"
           "</head>\n"
           "<body>\n"
         + body
         + "\n</body>\n"
           "</html>\n";
}

std::string
metaLine (const AppData &data)
{
  return "<p class=\"meta\">Generated "
         + escapeHtml (utils::formatTimestamp (std::time (nullptr)))
         + " &middot; " + std::to_string (data.students.size ())
         + " students, " + std::to_string (data.groups.size ()) + " groups, "
         + std::to_string (data.sessions.size ())
         + " consultation sessions</p>";
}

// One group section: member grades plus the full session history with a
// grade column per member.
std::string
groupSection (const AppData &data, const std::string &groupId)
{
  const Group *group = data.FindGroup (groupId);
  if (group == nullptr)
    {
      return "";
    }

  const auto members = data.MembersOf (groupId);
  const auto sessions = data.SessionsOfGroup (groupId);

  std::string out = "<h2>" + escapeHtml (group->name)
                    + " <span class=\"muted\">(" + escapeHtml (group->id)
                    + ")</span></h2>\n";
  out += "<p class=\"meta\">" + std::to_string (members.size ())
         + " members &middot; " + std::to_string (sessions.size ())
         + " sessions</p>\n";

  if (!members.empty ())
    {
      out += "<table>\n<thead><tr><th>Student ID</th><th>Name</th>"
             "<th class=\"num\">Sessions</th><th class=\"num\">Cumulative</th>"
             "<th class=\"num\">Average</th></tr></thead>\n<tbody>\n";
      for (const auto *member : members)
        {
          const StudentStats stats
              = data.StatsForStudent (member->id, GradeFilter{});
          out += "<tr><td>" + escapeHtml (member->id) + "</td><td>"
                 + escapeHtml (member->name) + "</td><td class=\"num\">"
                 + std::to_string (stats.sessionCount)
                 + "</td><td class=\"num\">" + formatScore (stats.cumulative)
                 + "</td><td class=\"num\">"
                 + (stats.sessionCount > 0 ? formatScore (stats.average)
                                           : "&mdash;")
                 + "</td></tr>\n";
        }
      out += "</tbody>\n</table>\n";
    }

  out += "<h3>Consultation history</h3>\n";
  if (sessions.empty ())
    {
      out += "<p class=\"meta\">No consultation sessions recorded.</p>\n";
      return out;
    }

  out += "<table>\n<thead><tr><th>Date &amp; time</th><th>Mode</th>";
  for (const auto *member : members)
    {
      out += "<th class=\"num\">" + escapeHtml (member->name)
             + " <span class=\"muted\">(" + escapeHtml (member->id)
             + ")</span></th>";
    }
  out += "</tr></thead>\n<tbody>\n";

  for (const auto *session : sessions)
    {
      out += "<tr><td>"
             + escapeHtml (utils::formatTimestamp (session->timestamp))
             + "</td><td>" + std::string (sessionModeName (session->mode))
             + "</td>";
      for (const auto *member : members)
        {
          const SessionScore *found = nullptr;
          for (const auto &score : data.scores)
            {
              if (score.sessionId == session->id
                  && score.studentId == member->id)
                {
                  found = &score;
                  break;
                }
            }
          out += "<td class=\"num\">";
          out += found != nullptr ? formatScore (found->score) : "&mdash;";
          out += "</td>";
        }
      out += "</tr>\n";
    }

  out += "</tbody>\n";
  if (!members.empty ())
    {
      out += "<tfoot>\n<tr><td colspan=\"2\">Cumulative</td>";
      for (const auto *member : members)
        {
          const StudentStats stats
              = data.StatsForStudent (member->id, GradeFilter{});
          out += "<td class=\"num\">"
                 + (stats.sessionCount > 0 ? formatScore (stats.cumulative)
                                           : "&mdash;")
                 + "</td>";
        }
      out += "</tr>\n<tr><td colspan=\"2\">Average</td>";
      for (const auto *member : members)
        {
          const StudentStats stats
              = data.StatsForStudent (member->id, GradeFilter{});
          out += "<td class=\"num\">"
                 + (stats.sessionCount > 0 ? formatScore (stats.average)
                                           : "&mdash;")
                 + "</td>";
        }
      out += "</tr>\n</tfoot>\n";
    }
  out += "</table>\n";
  return out;
}

std::string
recapSection (const AppData &data)
{
  std::string out = "<h2>Grade recapitulation</h2>\n";
  out += "<table>\n<thead><tr><th>Student ID</th><th>Name</th><th>Group</th>"
         "<th class=\"num\">Sessions</th><th class=\"num\">Cumulative</th>"
         "<th class=\"num\">Average</th></tr></thead>\n<tbody>\n";
  for (const auto &student : data.students)
    {
      const StudentStats stats
          = data.StatsForStudent (student.id, GradeFilter{});
      std::string groupCell = "&mdash;";
      if (!student.groupId.empty ())
        {
          const Group *group = data.FindGroup (student.groupId);
          groupCell = group != nullptr ? escapeHtml (group->name) : "&mdash;";
        }
      out += "<tr><td>" + escapeHtml (student.id) + "</td><td>"
             + escapeHtml (student.name) + "</td><td>" + groupCell
             + "</td><td class=\"num\">" + std::to_string (stats.sessionCount)
             + "</td><td class=\"num\">" + formatScore (stats.cumulative)
             + "</td><td class=\"num\">"
             + (stats.sessionCount > 0 ? formatScore (stats.average)
                                       : "&mdash;")
             + "</td></tr>\n";
    }
  out += "</tbody>\n</table>\n";

  out += "<h3>Group summary</h3>\n";
  out += "<table>\n<thead><tr><th>Group</th><th>Name</th>"
         "<th class=\"num\">Graded students</th><th "
         "class=\"num\">Sessions</th>"
         "<th class=\"num\">Group average</th></tr></thead>\n<tbody>\n";
  for (const auto &group : data.groups)
    {
      const auto members = data.MembersOf (group.id);
      double averageSum = 0.0;
      int gradedStudents = 0;
      for (const auto *member : members)
        {
          const StudentStats stats
              = data.StatsForStudent (member->id, GradeFilter{});
          if (stats.sessionCount > 0)
            {
              averageSum += stats.average;
              ++gradedStudents;
            }
        }
      const auto groupSessions = data.SessionsOfGroup (group.id);
      out += "<tr><td>" + escapeHtml (group.id) + "</td><td>"
             + escapeHtml (group.name) + "</td><td class=\"num\">"
             + std::to_string (gradedStudents) + "</td><td class=\"num\">"
             + std::to_string (groupSessions.size ())
             + "</td><td class=\"num\">"
             + (gradedStudents > 0 ? formatScore (averageSum / gradedStudents)
                                   : "&mdash;")
             + "</td></tr>\n";
    }
  out += "</tbody>\n</table>\n";
  return out;
}

} // namespace

namespace report
{

std::string
BuildFullReport (const AppData &data)
{
  std::string body = "<h1>Consultation Report</h1>\n";
  body += metaLine (data);
  for (const auto &group : data.groups)
    {
      body += groupSection (data, group.id);
    }
  if (data.groups.empty ())
    {
      body += "<p class=\"meta\">No groups defined yet.</p>\n";
    }
  body += recapSection (data);
  return page ("Consultation Report", body);
}

std::string
BuildGroupReport (const AppData &data, const std::string &groupId)
{
  const Group *group = data.FindGroup (groupId);
  if (group == nullptr)
    {
      return "";
    }
  std::string body = "<h1>Group Report: " + escapeHtml (group->name)
                     + " <span class=\"muted\">(" + escapeHtml (group->id)
                     + ")</span></h1>\n";
  body += metaLine (data);
  body += groupSection (data, groupId);
  return page ("Group Report - " + group->name, body);
}

std::string
BuildStudentReport (const AppData &data, const std::string &studentId)
{
  const Student *student = data.FindStudent (studentId);
  if (student == nullptr)
    {
      return "";
    }

  std::string body = "<h1>Student Report: " + escapeHtml (student->name)
                     + " <span class=\"muted\">(" + escapeHtml (student->id)
                     + ")</span></h1>\n";
  body += metaLine (data);

  std::string groupCell = "Not assigned to any group";
  if (!student->groupId.empty ())
    {
      const Group *group = data.FindGroup (student->groupId);
      if (group != nullptr)
        {
          groupCell = escapeHtml (group->name) + " <span class=\"muted\">("
                      + escapeHtml (group->id) + ")</span>";
        }
    }
  body += "<p>Group: " + groupCell + "</p>\n";

  const StudentStats stats = data.StatsForStudent (student->id, GradeFilter{});
  body += "<p class=\"stats\">Sessions: " + std::to_string (stats.sessionCount)
          + " &middot; Cumulative: " + formatScore (stats.cumulative)
          + " &middot; Average: "
          + (stats.sessionCount > 0 ? formatScore (stats.average) : "&mdash;")
          + "</p>\n";

  body += "<h2>Consultation history</h2>\n";
  body += "<table>\n<thead><tr><th>Date &amp; time</th><th>Group</th>"
          "<th>Mode</th><th class=\"num\">Grade</th></tr></thead>\n<tbody>\n";
  for (const auto &score : data.scores)
    {
      if (score.studentId != student->id)
        {
          continue;
        }
      const Session *session = data.FindSession (score.sessionId);
      if (session == nullptr)
        {
          continue;
        }
      body += "<tr><td>"
              + escapeHtml (utils::formatTimestamp (session->timestamp))
              + "</td><td>" + groupLabel (data, session->groupId) + "</td><td>"
              + std::string (sessionModeName (session->mode))
              + "</td><td class=\"num\">" + formatScore (score.score)
              + "</td></tr>\n";
    }
  body += "</tbody>\n</table>\n";
  return page ("Student Report - " + student->name, body);
}

std::string
BuildRecapReport (const AppData &data)
{
  std::string body = "<h1>Grade Recapitulation</h1>\n";
  body += metaLine (data);
  body += recapSection (data);
  return page ("Grade Recapitulation", body);
}

void
WriteFile (const std::string &html, const std::string &path)
{
  std::ofstream out (path, std::ios::binary | std::ios::trunc);
  if (!out.is_open ())
    {
      throw std::runtime_error ("Failed to create file: " + path);
    }
  out.write (html.data (), static_cast<std::streamsize> (html.size ()));
  out.flush ();
  if (!out)
    {
      throw std::runtime_error ("Failed while writing file: " + path);
    }
}

} // namespace report
