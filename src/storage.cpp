#include "storage.hpp"

#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>

namespace
{

constexpr std::array<char, 4> kSignature = { 'A', 'S', 'N', 'L' };
constexpr std::uint32_t kFormatVersion = 1;

// 16-byte header: signature, version, CRC-32 of the payload, payload size.
constexpr std::size_t kHeaderSize = 16;

std::uint32_t
crc32 (const char *data, std::size_t size)
{
  static std::array<std::uint32_t, 256> table = []
    {
      std::array<std::uint32_t, 256> result{};
      for (std::uint32_t i = 0; i < 256; ++i)
        {
          std::uint32_t crc = i;
          for (int bit = 0; bit < 8; ++bit)
            {
              crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
            }
          result[i] = crc;
        }
      return result;
    }();

  std::uint32_t crc = 0xFFFFFFFFu;
  for (std::size_t i = 0; i < size; ++i)
    {
      crc = table[(crc ^ static_cast<unsigned char> (data[i])) & 0xFFu]
            ^ (crc >> 8);
    }
  return crc ^ 0xFFFFFFFFu;
}

void
appendU32 (std::string &out, std::uint32_t value)
{
  for (int shift = 0; shift < 32; shift += 8)
    {
      out.push_back (static_cast<char> ((value >> shift) & 0xFFu));
    }
}

void
appendU64 (std::string &out, std::uint64_t value)
{
  for (int shift = 0; shift < 64; shift += 8)
    {
      out.push_back (static_cast<char> ((value >> shift) & 0xFFu));
    }
}

void
appendStr (std::string &out, const std::string &value)
{
  appendU32 (out, static_cast<std::uint32_t> (value.size ()));
  out.append (value);
}

// Bounds-checked reader: any truncation or malformed length is reported as
// corruption instead of reading out of bounds.
class Reader
{
public:
  Reader (const char *data, std::size_t size)
      : m_data (data), m_size (size), m_pos (0)
  {
  }

  std::uint32_t
  readU32 ()
  {
    require (4);
    std::uint32_t value = 0;
    for (int shift = 0; shift < 32; shift += 8)
      {
        value |= static_cast<std::uint32_t> (
                     static_cast<unsigned char> (m_data[m_pos + shift / 8]))
                 << shift;
      }
    m_pos += 4;
    return value;
  }

  std::uint64_t
  readU64 ()
  {
    require (8);
    std::uint64_t value = 0;
    for (int shift = 0; shift < 64; shift += 8)
      {
        value |= static_cast<std::uint64_t> (
                     static_cast<unsigned char> (m_data[m_pos + shift / 8]))
                 << shift;
      }
    m_pos += 8;
    return value;
  }

  std::uint8_t
  readU8 ()
  {
    require (1);
    return static_cast<std::uint8_t> (m_data[m_pos++]);
  }

  std::string
  readStr ()
  {
    const std::uint32_t length = readU32 ();
    if (length > m_size - m_pos)
      {
        throw std::runtime_error ("File is corrupted (invalid string data)");
      }
    std::string value (m_data + m_pos, length);
    m_pos += length;
    return value;
  }

private:
  void
  require (std::size_t count) const
  {
    if (m_size - m_pos < count)
      {
        throw std::runtime_error (
            "File is corrupted (unexpected end of file)");
      }
  }

  const char *m_data;
  std::size_t m_size;
  std::size_t m_pos;
};

} // namespace

namespace storage
{

void
Save (const AppData &data, const std::string &path)
{
  std::string payload;
  payload.reserve (4096);

  appendU32 (payload, static_cast<std::uint32_t> (data.students.size ()));
  for (const auto &student : data.students)
    {
      appendStr (payload, student.id);
      appendStr (payload, student.name);
      appendStr (payload, student.groupId);
    }

  appendU32 (payload, static_cast<std::uint32_t> (data.groups.size ()));
  for (const auto &group : data.groups)
    {
      appendStr (payload, group.id);
      appendStr (payload, group.name);
    }

  appendU32 (payload, static_cast<std::uint32_t> (data.sessions.size ()));
  for (const auto &session : data.sessions)
    {
      appendU32 (payload, session.id);
      appendStr (payload, session.groupId);
      appendU64 (payload, static_cast<std::uint64_t> (
                              static_cast<std::int64_t> (session.timestamp)));
      payload.push_back (static_cast<char> (
          static_cast<std::uint8_t> (static_cast<int> (session.mode))));
    }

  appendU32 (payload, static_cast<std::uint32_t> (data.scores.size ()));
  for (const auto &score : data.scores)
    {
      appendU32 (payload, score.sessionId);
      appendStr (payload, score.studentId);
      std::uint64_t bits = 0;
      std::memcpy (&bits, &score.score, sizeof (bits));
      appendU64 (payload, bits);
    }

  appendU32 (payload, data.nextSessionId);

  std::string file;
  file.reserve (kHeaderSize + payload.size ());
  file.append (kSignature.data (), kSignature.size ());
  appendU32 (file, kFormatVersion);
  appendU32 (file, crc32 (payload.data (), payload.size ()));
  appendU32 (file, static_cast<std::uint32_t> (payload.size ()));
  file.append (payload);

  // Write to a temporary file first so a failure part-way through can never
  // destroy the previous contents of the target file.
  const std::string tmpPath = path + ".tmp";
  {
    std::ofstream out (tmpPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open ())
      {
        throw std::runtime_error ("Failed to create file: " + tmpPath);
      }
    out.write (file.data (), static_cast<std::streamsize> (file.size ()));
    out.flush ();
    if (!out)
      {
        std::error_code ignored;
        std::filesystem::remove (tmpPath, ignored);
        throw std::runtime_error ("Failed while writing file: " + path);
      }
  }

  std::error_code ec;
  std::filesystem::remove (path, ec);
  std::filesystem::rename (tmpPath, path, ec);
  if (ec)
    {
      std::error_code ignored;
      std::filesystem::remove (tmpPath, ignored);
      throw std::runtime_error ("Failed to save file: " + path);
    }
}

void
Load (AppData &data, const std::string &path)
{
  std::ifstream in (path, std::ios::binary);
  if (!in.is_open ())
    {
      throw std::runtime_error ("Failed to open file: " + path);
    }

  std::string bytes ((std::istreambuf_iterator<char> (in)),
                     std::istreambuf_iterator<char> ());
  if (in.bad ())
    {
      throw std::runtime_error ("Failed while reading file: " + path);
    }

  if (bytes.size () < kHeaderSize
      || std::memcmp (bytes.data (), kSignature.data (), kSignature.size ())
             != 0)
    {
      throw std::runtime_error ("Not a valid AsisNilai file: " + path);
    }

  Reader header (bytes.data (), bytes.size ());
  header.readU32 (); // signature, already verified above via memcmp
  const std::uint32_t version = header.readU32 ();
  if (version != kFormatVersion)
    {
      throw std::runtime_error ("Unsupported AsisNilai format version "
                                + std::to_string (version));
    }

  const std::uint32_t storedCrc = header.readU32 ();
  const std::uint32_t payloadSize = header.readU32 ();
  if (kHeaderSize + payloadSize != bytes.size ())
    {
      throw std::runtime_error ("File is corrupted (unexpected file size)");
    }

  const char *payload = bytes.data () + kHeaderSize;
  if (crc32 (payload, payloadSize) != storedCrc)
    {
      throw std::runtime_error ("File is corrupted (checksum mismatch)");
    }

  Reader reader (payload, payloadSize);

  AppData loaded;

  const std::uint32_t studentCount = reader.readU32 ();
  loaded.students.reserve (studentCount);
  for (std::uint32_t i = 0; i < studentCount; ++i)
    {
      Student student;
      student.id = reader.readStr ();
      student.name = reader.readStr ();
      student.groupId = reader.readStr ();
      loaded.students.push_back (std::move (student));
    }

  const std::uint32_t groupCount = reader.readU32 ();
  loaded.groups.reserve (groupCount);
  for (std::uint32_t i = 0; i < groupCount; ++i)
    {
      Group group;
      group.id = reader.readStr ();
      group.name = reader.readStr ();
      loaded.groups.push_back (std::move (group));
    }

  const std::uint32_t sessionCount = reader.readU32 ();
  loaded.sessions.reserve (sessionCount);
  for (std::uint32_t i = 0; i < sessionCount; ++i)
    {
      Session session;
      session.id = reader.readU32 ();
      session.groupId = reader.readStr ();
      session.timestamp = static_cast<std::time_t> (
          static_cast<std::int64_t> (reader.readU64 ()));
      const std::uint8_t rawMode = reader.readU8 ();
      if (rawMode > 1)
        {
          throw std::runtime_error (
              "File is corrupted (unknown consultation mode)");
        }
      session.mode = rawMode == 0 ? SessionMode::Online : SessionMode::Offline;
      loaded.sessions.push_back (std::move (session));
    }

  const std::uint32_t scoreCount = reader.readU32 ();
  loaded.scores.reserve (scoreCount);
  for (std::uint32_t i = 0; i < scoreCount; ++i)
    {
      SessionScore score;
      score.sessionId = reader.readU32 ();
      score.studentId = reader.readStr ();
      std::uint64_t bits = reader.readU64 ();
      std::memcpy (&score.score, &bits, sizeof (score.score));
      loaded.scores.push_back (std::move (score));
    }

  loaded.nextSessionId = reader.readU32 ();
  if (loaded.nextSessionId == 0)
    {
      loaded.nextSessionId = 1;
    }

  loaded.Sanitize ();
  data = std::move (loaded);
}

} // namespace storage
