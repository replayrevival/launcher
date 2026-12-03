#include "core/fs_copy.h"

#include <cstdio>
#include <vector>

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

// Copies a file in chunks so a multi-GB save image reports progress and can be cancelled. Never overwrites unless `replace`.
bool copyFileChunked(const fs::path& from, const fs::path& to, bool replace, CopyProgress* p, std::string& err) {
    std::error_code ec;
    if (!replace && fs::exists(to, ec)) return true;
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
