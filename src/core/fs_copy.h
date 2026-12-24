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
// The game's emulated Xbox hard disk (saves\Partition0-5.img): sparse, almost empty files of up to 2.4 GB that the game creates at
// start. Every copy made here keeps them sparse; backups store them compressed (0.4.5.1: plain copies took about 5 GB each).
bool isDiskImage(const std::string& name);
// What a disk image is counted as in a "needs about X GB" line: it takes far less on disk than its length.
uint64_t estimatedBytes(const std::filesystem::path& f);
uint64_t allocatedBytes(const std::filesystem::path& f);   // what the file really takes on disk
bool packImage(const std::filesystem::path& from, const std::filesystem::path& to, CopyProgress* p, std::string& err);     // zlib stream
bool unpackImage(const std::filesystem::path& from, const std::filesystem::path& to, CopyProgress* p, std::string& err);   // sparse file
// Content fingerprint (length and non-empty 64 KB blocks; times are ignored). Empty when the file cannot be read.
std::string contentHashOfFile(const std::filesystem::path& f);
std::string contentHashOfPacked(const std::filesystem::path& f);
// Copies a file in chunks (a multi-GB save image reports progress and can be cancelled). Never overwrites unless `replace`.
bool copyFileChunked(const std::filesystem::path& from, const std::filesystem::path& to, bool replace, CopyProgress* p, std::string& err);
// Copies a folder tree. `skipTop`: names at the top level that are not copied. Existing files stay (never overwritten).
bool copyTree(const std::filesystem::path& from, const std::filesystem::path& to, const std::set<std::string>& skipTop, CopyProgress* p,
              std::string& err, int* files = nullptr);
