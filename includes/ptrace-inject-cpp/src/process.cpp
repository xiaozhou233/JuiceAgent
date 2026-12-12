#include "process.h"

#include <fcntl.h>
#include <limits.h>
#include <unistd.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "common.h"

// ---------------------------------------------------------------------------
// /proc/<pid>/maps
// ---------------------------------------------------------------------------

bool is_executable(const Mapping& map) {
  return map.perms.size() >= 3 && map.perms[2] == 'x';
}

bool is_writable(const Mapping& map) {
  return map.perms.size() >= 2 && map.perms[1] == 'w';
}

std::vector<Mapping> read_maps(pid_t pid) {
  const std::string file = "/proc/" + std::to_string(pid) + "/maps";
  std::ifstream in(file);
  if (!in) {
    throw std::runtime_error("cannot open " + file);
  }

  std::vector<Mapping> maps;
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream iss(line);
    std::string range;
    std::string offset;
    std::string dev;
    std::string inode;

    Mapping map;
    if (!(iss >> range >> map.perms >> offset >> dev >> inode)) {
      continue;
    }

    const auto dash = range.find('-');
    if (dash == std::string::npos) {
      continue;
    }
    try {
      map.start = std::stoull(range.substr(0, dash), nullptr, 16);
      map.end = std::stoull(range.substr(dash + 1), nullptr, 16);
      map.offset = std::stoull(offset, nullptr, 16);
      map.inode = std::stoull(inode, nullptr, 10);
    } catch (const std::exception&) {
      continue;
    }
    map.dev = dev;

    // The file name may contain spaces, so take the rest of the line.
    std::string rest;
    std::getline(iss, rest);
    map.path = trim(rest);

    maps.push_back(map);
  }
  return maps;
}

std::string file_name_of(const std::string& path) {
  return std::filesystem::path(strip_deleted(path)).filename().string();
}

bool address_is_executable(const std::vector<Mapping>& maps,
                           std::uint64_t address) {
  for (const Mapping& map : maps) {
    if (address >= map.start && address < map.end) {
      return is_executable(map);
    }
  }
  return false;
}

bool address_is_writable(const std::vector<Mapping>& maps,
                         std::uint64_t address) {
  for (const Mapping& map : maps) {
    if (address >= map.start && address < map.end) {
      return is_writable(map);
    }
  }
  return false;
}

ObjectInfo find_object(pid_t pid, const std::vector<Mapping>& maps,
                       const std::string& object_name) {
  for (const Mapping& map : maps) {
    if (map.offset == 0 && file_name_of(map.path) == object_name) {
      return ObjectInfo{map.start, map.dev, map.inode};
    }
  }
  throw std::runtime_error("could not find the load base of " + object_name +
                           " in process " + std::to_string(pid));
}

// ---------------------------------------------------------------------------
// /proc/<pid>/mem
// ---------------------------------------------------------------------------

int open_target_memory(pid_t pid) {
  const std::string path = "/proc/" + std::to_string(pid) + "/mem";
  const int fd = open(path.c_str(), O_RDWR | O_CLOEXEC);
  if (fd == -1) {
    throw_errno("open " + path);
  }
  return fd;
}

void close_target_memory(int fd) {
  if (fd >= 0) {
    close(fd);
  }
}

void read_memory(int fd, std::uint64_t address, void* buffer,
                 std::size_t length) {
  auto* out = static_cast<std::uint8_t*>(buffer);
  std::size_t done = 0;
  while (done < length) {
    const ssize_t n =
        pread(fd, out + done, length - done, static_cast<off_t>(address + done));
    if (n == -1) {
      if (errno == EINTR) {
        continue;
      }
      throw_errno("pread from target memory at 0x" +
                  hex_string(address + done));
    }
    if (n == 0) {
      throw std::runtime_error("short read from target memory at 0x" +
                               hex_string(address + done));
    }
    done += static_cast<std::size_t>(n);
  }
}

void write_memory(int fd, std::uint64_t address, const void* buffer,
                  std::size_t length) {
  const auto* in = static_cast<const std::uint8_t*>(buffer);
  std::size_t done = 0;
  while (done < length) {
    const ssize_t n = pwrite(fd, in + done, length - done,
                             static_cast<off_t>(address + done));
    if (n == -1) {
      if (errno == EINTR) {
        continue;
      }
      throw_errno("pwrite to target memory at 0x" + hex_string(address + done));
    }
    if (n == 0) {
      throw std::runtime_error("short write to target memory at 0x" +
                               hex_string(address + done));
    }
    done += static_cast<std::size_t>(n);
  }
}

// ---------------------------------------------------------------------------
// PID lookup
// ---------------------------------------------------------------------------

pid_t find_pid_by_name(const std::string& name) {
  std::error_code ec;
  std::filesystem::directory_iterator iterator("/proc", ec);
  const std::filesystem::directory_iterator end;
  if (ec) {
    throw std::runtime_error("cannot open /proc: " + ec.message());
  }

  for (; iterator != end; iterator.increment(ec)) {
    if (ec) {
      break;
    }

    const std::string pid_text = iterator->path().filename().string();
    if (!all_digits(pid_text)) {
      continue;
    }

    char buffer[PATH_MAX + 1] = {};
    const ssize_t length =
        readlink((iterator->path() / "exe").c_str(), buffer, PATH_MAX);
    if (length <= 0) {
      continue;  // usually a permission problem
    }
    buffer[length] = '\0';

    const std::string executable = strip_deleted(buffer);
    const std::string executable_name =
        std::filesystem::path(executable).filename().string();
    if (executable_name == name || executable == name) {
      return static_cast<pid_t>(std::stoi(pid_text));
    }
  }
  return -1;
}
