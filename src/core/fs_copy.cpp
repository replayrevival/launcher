#include "core/fs_copy.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

#include <miniz.h>

#include "core/sha256.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winioctl.h>
#include <io.h>
#endif

namespace fs = std::filesystem;

uint64_t dirBytes(const fs::path& d) {
    uint64_t n = 0;
    std::error_code ec;
    if (!fs::is_directory(d, ec)) return 0;
    for (fs::recursive_directory_iterator it(d, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (it->is_regular_file(e2)) n += it->file_size(e2);
    }
    return n;
}

uint64_t fileBytes(const fs::path& f) {
    std::error_code ec;
    return fs::is_regular_file(f, ec) ? fs::file_size(f, ec) : 0;
}

namespace {

constexpr size_t kBlock = 64 * 1024;   // NTFS sparse ranges have this granularity

FILE* openFile(const fs::path& p, bool write) {
#ifdef _WIN32
    return _wfopen(p.c_str(), write ? L"wb" : L"rb");
#else
    return std::fopen(p.c_str(), write ? "wb" : "rb");
#endif
}

bool allZero(const char* d, size_t n) {
    static const char zero[kBlock] = {};
    return std::memcmp(d, zero, n) == 0;
}

// Regroups a byte stream into 64 KB blocks, each with its offset.
struct Blocks {
    std::function<bool(uint64_t, const char*, size_t)> emit;
    std::vector<char> buf = std::vector<char>(kBlock);
    size_t len = 0;
    uint64_t at = 0;
    bool add(const char* d, size_t n) {
        while (n) {
            const size_t k = (n < kBlock - len) ? n : kBlock - len;
            std::memcpy(buf.data() + len, d, k);
            len += k; d += k; n -= k;
            if (len == kBlock && !flush()) return false;
        }
        return true;
    }
    bool flush() {
        if (!len) return true;
        const bool ok = emit(at, buf.data(), len);
        at += len; len = 0;
        return ok;
    }
};

struct ContentHash {
    Sha256 sha;
    Blocks blocks;
    ContentHash() {
        blocks.emit = [this](uint64_t at, const char* d, size_t n) {
            if (!allZero(d, n)) { sha.update(&at, sizeof at); sha.update(d, n); }
            return true;
        };
    }
    std::string finish() {
        blocks.flush();
        const uint64_t total = blocks.at;
        sha.update(&total, sizeof total);
        return sha.finishHex();
    }
};

// Feeds a whole file to `sink` in 1 MB pieces.
bool readAll(const fs::path& from, const std::function<bool(const char*, size_t)>& sink) {
    FILE* in = openFile(from, false);
    if (!in) return false;
    std::vector<char> buf(1 << 20);
    bool ok = true;
    for (size_t n; ok && (n = std::fread(buf.data(), 1, buf.size(), in)) > 0;) ok = sink(buf.data(), n);
    if (std::ferror(in)) ok = false;
    std::fclose(in);
    return ok;
}

// Inflates a zlib stream file into `sink`. False when it is damaged or cut short.
bool inflateAll(const fs::path& from, const std::function<bool(const char*, size_t)>& sink) {
    mz_stream z{};
    if (mz_inflateInit(&z) != MZ_OK) return false;
    std::vector<unsigned char> out(1 << 20);
    int rc = MZ_OK;
    const bool read = readAll(from, [&](const char* d, size_t n) {
        z.next_in = reinterpret_cast<const unsigned char*>(d);
        z.avail_in = static_cast<unsigned>(n);
        do {
            z.next_out = out.data();
            z.avail_out = static_cast<unsigned>(out.size());
            rc = mz_inflate(&z, MZ_NO_FLUSH);
            if (rc != MZ_OK && rc != MZ_STREAM_END && rc != MZ_BUF_ERROR) return false;
            const size_t got = out.size() - z.avail_out;
            if (got && !sink(reinterpret_cast<const char*>(out.data()), got)) return false;
        } while (rc != MZ_STREAM_END && (z.avail_in > 0 || z.avail_out == 0));
        return true;
    });
    mz_inflateEnd(&z);
    return read && rc == MZ_STREAM_END;
}

// Writes `produce`'s bytes to `to` as a sparse file (empty blocks are skipped), through a temporary name.
bool writeSparse(const fs::path& to, const std::function<bool(const std::function<bool(const char*, size_t)>&)>& produce,
                 CopyProgress* p, std::string& err) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    const fs::path tmp = fs::path(to.string() + ".importing");
    FILE* out = openFile(tmp, true);
    if (!out) { err = "Could not write " + to.filename().string() + "."; return false; }
#ifdef _WIN32
    DWORD ret = 0;   // where the drive cannot do sparse files this fails and the file is simply written in full
    DeviceIoControl(reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(out))), FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &ret, nullptr);
#endif
    Blocks b;
    b.emit = [&](uint64_t at, const char* d, size_t n) {
        if (p) { p->done += n; if (p->cancel) return false; }
        if (allZero(d, n)) return true;
#ifdef _WIN32
        if (_fseeki64(out, static_cast<long long>(at), SEEK_SET) != 0) return false;
#else
        if (fseeko(out, static_cast<off_t>(at), SEEK_SET) != 0) return false;
#endif
        return std::fwrite(d, 1, n, out) == n;
    };
    bool ok = produce([&](const char* d, size_t n) { return b.add(d, n); }) && b.flush();
    if (std::fclose(out) != 0) ok = false;
    if (ok) { fs::resize_file(tmp, b.at, ec); ok = !ec; }
    if (ok) { fs::rename(tmp, to, ec); ok = !ec; }
    if (!ok) {
        fs::rename(tmp, fs::path(tmp.string() + ".failed"), ec);
        err = "Could not copy " + to.filename().string() + " (the disk may be full).";
    }
    return ok;
}

}  // namespace

bool isDiskImage(const std::string& n) {
    return n.size() == 14 && n.rfind("Partition", 0) == 0 && n[9] >= '0' && n[9] <= '9' && n.compare(10, 4, ".img") == 0;
}

uint64_t estimatedBytes(const fs::path& f) {
    const uint64_t n = fileBytes(f);
    return isDiskImage(f.filename().string()) && n > (16ull << 20) ? (16ull << 20) : n;
}

uint64_t allocatedBytes(const fs::path& f) {
#ifdef _WIN32
    DWORD high = 0;
    SetLastError(NO_ERROR);
    const DWORD low = GetCompressedFileSizeW(f.c_str(), &high);
    if (low != INVALID_FILE_SIZE || GetLastError() == NO_ERROR) return (static_cast<uint64_t>(high) << 32) | low;
#endif
    return fileBytes(f);
}

std::string contentHashOfFile(const fs::path& f) {
    ContentHash h;
    if (!readAll(f, [&](const char* d, size_t n) { return h.blocks.add(d, n); })) return "";
    return h.finish();
}

std::string contentHashOfPacked(const fs::path& f) {
    ContentHash h;
    if (!inflateAll(f, [&](const char* d, size_t n) { return h.blocks.add(d, n); })) return "";
    return h.finish();
}

bool packImage(const fs::path& from, const fs::path& to, CopyProgress* p, std::string& err) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    const fs::path tmp = fs::path(to.string() + ".importing");
    FILE* out = openFile(tmp, true);
    mz_stream z{};
    if (!out || mz_deflateInit(&z, MZ_BEST_SPEED) != MZ_OK) {
        if (out) std::fclose(out);
        err = "Could not write " + to.filename().string() + ".";
        return false;
    }
    std::vector<unsigned char> buf(1 << 20);
    auto pump = [&](int flush) {
        int rc;
        do {
            z.next_out = buf.data();
            z.avail_out = static_cast<unsigned>(buf.size());
            rc = mz_deflate(&z, flush);
            if (rc != MZ_OK && rc != MZ_STREAM_END && rc != MZ_BUF_ERROR) return false;
            const size_t got = buf.size() - z.avail_out;
            if (std::fwrite(buf.data(), 1, got, out) != got) return false;
        } while (z.avail_out == 0 || (flush == MZ_FINISH && rc != MZ_STREAM_END));
        return true;
    };
    bool ok = readAll(from, [&](const char* d, size_t n) {
        z.next_in = reinterpret_cast<const unsigned char*>(d);
        z.avail_in = static_cast<unsigned>(n);
        if (!pump(MZ_NO_FLUSH)) return false;
        if (p) { p->done += n; if (p->cancel) return false; }
        return true;
    });
    ok = ok && pump(MZ_FINISH);
    mz_deflateEnd(&z);
    if (std::fclose(out) != 0) ok = false;
    if (ok) { fs::rename(tmp, to, ec); ok = !ec; }
    if (!ok) {
        fs::rename(tmp, fs::path(tmp.string() + ".failed"), ec);
        err = "Could not compress " + from.filename().string() + " (the disk may be full).";
    }
    return ok;
}

bool unpackImage(const fs::path& from, const fs::path& to, CopyProgress* p, std::string& err) {
    return writeSparse(to, [&](const std::function<bool(const char*, size_t)>& sink) { return inflateAll(from, sink); }, p, err);
}

// Copies a file in chunks so a multi-GB save image reports progress and can be cancelled. Never overwrites unless `replace`.
bool copyFileChunked(const fs::path& from, const fs::path& to, bool replace, CopyProgress* p, std::string& err) {
    std::error_code ec;
    if (!replace && fs::exists(to, ec)) return true;
    if (isDiskImage(to.filename().string()))
        return writeSparse(to, [&](const std::function<bool(const char*, size_t)>& sink) { return readAll(from, sink); }, p, err);
    fs::create_directories(to.parent_path(), ec);
    const fs::path tmp = to.string() + ".importing";
    FILE* in = nullptr;
    FILE* out = nullptr;
#ifdef _WIN32
    in = _wfopen(from.c_str(), L"rb");
    out = _wfopen(tmp.c_str(), L"wb");
#else
    in = std::fopen(from.c_str(), "rb");
    out = std::fopen(tmp.c_str(), "wb");
#endif
    if (!in || !out) {
        if (in) std::fclose(in);
        if (out) std::fclose(out);
        err = "Could not copy " + from.filename().string() + " (the old file could not be read or the new one could not be written).";
        return false;
    }
    std::vector<char> buf(1 << 20);
    bool ok = true;
    for (;;) {
        const size_t n = std::fread(buf.data(), 1, buf.size(), in);
        if (n == 0) break;
        if (std::fwrite(buf.data(), 1, n, out) != n) { ok = false; err = "The disk is full or not writable while copying " + from.filename().string() + "."; break; }
        if (p) {
            p->done += n;
            if (p->cancel) { ok = false; break; }
        }
    }
    std::fclose(in);
    if (std::fclose(out) != 0 && ok) { ok = false; err = "The disk is full or not writable while copying " + from.filename().string() + "."; }
    if (!ok) {
        std::error_code e2;
        fs::rename(tmp, fs::path(tmp.string() + ".failed"), e2);   // an unfinished copy is set aside, never left under the real name
        return false;
    }
    fs::rename(tmp, to, ec);
    if (ec) { err = "Could not finish copying " + from.filename().string() + "."; return false; }
    return true;
}

// Copies a folder tree. `skipTop`: names at the top level that are not copied. Existing files stay (never overwritten).
bool copyTree(const fs::path& from, const fs::path& to, const std::set<std::string>& skipTop, CopyProgress* p, std::string& err, int* files) {
    std::error_code ec;
    if (!fs::is_directory(from, ec)) return true;
    fs::create_directories(to, ec);
    for (fs::directory_iterator it(from, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = it->path().filename().string();
        if (skipTop.count(name)) continue;
        std::error_code e2;
        if (it->is_directory(e2)) {
            if (!copyTree(it->path(), to / name, {}, p, err, files)) return false;
        } else if (it->is_regular_file(e2)) {
            if (!copyFileChunked(it->path(), to / name, false, p, err)) return false;
            if (files) ++*files;
        }
        if (p && p->cancel) return false;
    }
    return true;
}
