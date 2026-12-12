#pragma once

#include <sys/types.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// /proc/<pid>/maps
// ---------------------------------------------------------------------------

// One line of /proc/<pid>/maps.
struct Mapping {
  std::uint64_t start = 0;
  std::uint64_t end = 0;
  std::uint64_t offset = 0;
  std::string dev;
  std::uint64_t inode = 0;
  std::string perms;
  std::string path;
};

// Base and file identity of a shared object in a given process.
struct ObjectInfo {
  std::uint64_t base = 0;
  std::string dev;
  std::uint64_t inode = 0;
};

std::vector<Mapping> read_maps(pid_t pid);

bool is_executable(const Mapping& map);
bool is_writable(const Mapping& map);

std::string file_name_of(const std::string& path);

bool address_is_executable(const std::vector<Mapping>& maps,
                           std::uint64_t address);
bool address_is_writable(const std::vector<Mapping>& maps,
                         std::uint64_t address);

// Find the load base of a shared object identified by its file name: the
// mapping at file offset 0.  Throws if there is no such mapping.
ObjectInfo find_object(pid_t pid, const std::vector<Mapping>& maps,
                       const std::string& object_name);

// ---------------------------------------------------------------------------
// /proc/<pid>/mem
// ---------------------------------------------------------------------------

// Open /proc/<pid>/mem for reading and writing.
// The process must already be ptrace-stopped.
int open_target_memory(pid_t pid);
void close_target_memory(int fd);

void read_memory(int fd, std::uint64_t address, void* buffer,
                 std::size_t length);
void write_memory(int fd, std::uint64_t address, const void* buffer,
                  std::size_t length);

// ---------------------------------------------------------------------------
// PID lookup
// ---------------------------------------------------------------------------

// Return the PID of the first process whose executable path or file name is
// `name`, or -1 if no process matches.
pid_t find_pid_by_name(const std::string& name);
