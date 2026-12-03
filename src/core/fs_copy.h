#pragma once
// Shared file copy helpers (save backups and "bring over from my old version"). No UI, no SDL.
// Copies are written to "<name>.importing" and renamed when complete, so a half-copied file never carries the real name;
// nothing is overwritten unless asked; a cancel or a full disk sets the partial file aside as "<name>.importing.failed".
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>

struct CopyProgress {
    std::atomic<uint64_t> done{0};
    std::atomic<uint64_t> total{0};
    std::atomic<bool> cancel{false};
};

uint64_t dirBytes(const std::filesystem::path& d);    // 0 when it does not exist
uint64_t fileBytes(const std::filesystem::path& f);
// Copies a file in chunks (a multi-GB save image reports progress and can be cancelled). Never overwrites unless `replace`.
bool copyFileChunked(const std::filesystem::path& from, const std::filesystem::path& to, bool replace, CopyProgress* p, std::string& err);
// Copies a folder tree. `skipTop`: names at the top level that are not copied. Existing files stay (never overwritten).
bool copyTree(const std::filesystem::path& from, const std::filesystem::path& to, const std::set<std::string>& skipTop, CopyProgress* p,
              std::string& err, int* files = nullptr);
