// "Bring over my saves, settings and mods from my old version": first-start screen steps Import / Importing.
// The copy itself is core/import_old.*; the old folder is only read.
#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>

#include "ui/App.h"

namespace fs = std::filesystem;

namespace {
std::string sizeText(uint64_t bytes) {
    char b[48];
    const double gb = double(bytes) / 1073741824.0;
    if (gb >= 0.1) std::snprintf(b, sizeof b, "%.1f GB", gb);
    else std::snprintf(b, sizeof b, "%.0f MB", double(bytes) / 1048576.0);
    return b;
}
}  // namespace

void SDLCALL App::oldDirDone(void* ud, const char* const* list, int) {
    auto* self = static_cast<App*>(ud);
    if (!list || !list[0]) return;
    std::lock_guard<std::mutex> l(self->dlgMu_);
    self->dlgOld_ = list[0];
}

std::string App::renderImport() {
    std::string h;
    if (step_ == SetupStep::Importing) {
        h += "<div class=\"title big-title\">Bringing your things over...</div>";
        h += "<p class=\"secondary lead\">Copying from <b>" + esc(importFrom_.label) + "</b>. Your old folder is only read. Please keep the launcher open.</p>";
        h += "<div class=\"progress\" id=\"import-bar\"></div>";
        h += "<div class=\"muted small\" id=\"import-text\">Starting...</div>";
        h += "<div class=\"row center-row\"><button class=\"nav default\" data-action=\"import-cancel\" data-key=\"import-cancel\"><span class=\"marker\"/>CANCEL</button></div>";
        return h;
    }
    h += "<div class=\"title big-title\">Bring over from your old version</div>";
    h += "<p class=\"secondary lead\">The launcher can copy your saves, settings, mod choices and your own mods from an older version into this one. "
         "Nothing in your old folder is moved, changed or removed.</p>";
    h += "<div class=\"table\"><div class=\"trow\"><span class=\"muted\">Old version</span><span class=\"tval\">" + esc(importFrom_.label) + "</span></div>"
         "<div class=\"trow\"><span class=\"muted\">Saves</span><span class=\"tval\">" + (importFrom_.savesBytes ? esc(sizeText(importFrom_.savesBytes)) : std::string("none found")) + "</span></div>"
         "<div class=\"trow\"><span class=\"muted\">Settings</span><span class=\"tval\">" + std::string(importFrom_.hasSettings ? "found" : "none found") + "</span></div>"
         "<div class=\"trow\"><span class=\"muted\">Your mods</span><span class=\"tval\">" + std::to_string(importFrom_.modCount) + "</span></div></div>";
    if (!importNote_.empty()) h += "<div class=\"note\">" + esc(importNote_) + "</div>";
    h += "<div class=\"row center-row\"><button class=\"nav play default\" data-action=\"import-go\" data-key=\"import-go\"><span class=\"marker\"/>BRING THEM OVER</button>";
    for (size_t i = 0; i < oldInstalls_.size() && i < 3; ++i)
        if (oldInstalls_[i].root != importFrom_.root)
            h += "<button class=\"nav\" data-action=\"import-pick\" data-arg=\"" + std::to_string(i) + "\" data-key=\"import-pick-" + std::to_string(i) + "\"><span class=\"marker\"/>USE " + esc(oldInstalls_[i].label) + "</button>";
    h += "<button class=\"nav\" data-action=\"import-browse\" data-key=\"import-browse\"><span class=\"marker\"/>CHOOSE ANOTHER FOLDER</button>"
         "<button class=\"nav\" data-action=\"restart\" data-key=\"restart\"><span class=\"marker\"/>BACK</button></div>";
    h += "<p class=\"muted small lead\">Saves are copied only if this version has none yet. Your unpacked disc image, if you have one, stays where it is and is used from there. "
         "After this, press PLAY once so your script mods are rebuilt.</p>";
    return h;
}

bool App::importAct(const std::string& action, const std::string& arg) {
    if (action.rfind("import-", 0) != 0) return false;
    if (action == "import-start") {
        importNote_.clear();
        if (!oldInstalls_.empty()) {
            importFrom_ = oldInstalls_.front();
            step_ = SetupStep::Import;
            render();
        } else {
            openBrowser(BrowseFor::OldInstall);
        }
    } else if (action == "import-pick") {
        const size_t i = size_t(std::max(0, std::atoi(arg.c_str())));
        if (i < oldInstalls_.size()) { importFrom_ = oldInstalls_[i]; importNote_.clear(); render(); }
    } else if (action == "import-browse") {
        openBrowser(BrowseFor::OldInstall);
    } else if (action == "import-go") {
        if (importThread_.joinable()) return true;
        importProg_.cancel = false;
        importProg_.done = 0;
        importProg_.total = 1;
        importDone_ = false;
        lastBarText_.clear();
        step_ = SetupStep::Importing;
        const fs::path from = importFrom_.root, to = paths_.exeDir;
        const BackupOptions bo = backupOptions();
        importThread_ = std::thread([this, from, to, bo] {
            importResult_ = importFromOld(from, to, &importProg_);
            if (importResult_.ok) {   // the old version's own backup copies (0.4.4 - 0.4.5 stored the disk images in full)
                const CompactResult c = compactBackups(from, bo, nullptr);
                if (c.freed) {
                    char b[120];
                    std::snprintf(b, sizeof b, " Its old save backups were compressed: %.1f GB freed.", double(c.freed) / 1073741824.0);
                    importResult_.summary += b;
                    appendLauncherLog(to, std::string("older version:") + b);
                }
            }
            importDone_ = true;
        });
        render();
    } else if (action == "import-cancel") {
        importProg_.cancel = true;
    } else {
        return false;
    }
    return true;
}

// A folder came back from the file browser or the Windows dialog.
void App::importPicked(const fs::path& oldRoot) {
    std::error_code ec;
    if (!fs::is_directory(oldRoot, ec) || !looksLikeOldInstall(oldRoot)) {
        importNote_ = "That folder does not look like an older Replay Revival install. Pick the folder that holds launcher.exe and your saves and data folders.";
        if (importFrom_.root.empty()) importFrom_ = OldInstall{oldRoot, oldRoot.filename().string(), 0, false, 0};
    } else {
        importFrom_ = describeOldInstall(oldRoot);
        importNote_.clear();
        if (std::none_of(oldInstalls_.begin(), oldInstalls_.end(), [&](const OldInstall& o) { return o.root == importFrom_.root; })) oldInstalls_.insert(oldInstalls_.begin(), importFrom_);
    }
    screen_ = Screen::Setup;
    step_ = SetupStep::Import;
    render();
}

void App::pollImport() {
    if (step_ != SetupStep::Importing || !importThread_.joinable()) return;
    if (!importDone_) {
        const uint64_t total = std::max<uint64_t>(importProg_.total, 1), done = importProg_.done;
        char txt[120];
        std::snprintf(txt, sizeof txt, "%.2f of %.2f GB", double(done) / 1073741824.0, double(importProg_.total.load()) / 1073741824.0);
        const std::string t = importProg_.cancel ? std::string("Cancelling...") : std::string(txt);
        if (t != lastBarText_) {
            lastBarText_ = t;
            if (auto* e = doc_->GetElementById("import-text")) e->SetInnerRML(esc(t));
            if (auto* b = doc_->GetElementById("import-bar")) {
                char g[160];
                const double pct = 100.0 * double(done) / double(total);
                std::snprintf(g, sizeof g, "linear-gradient(to right, #FFD43B %.1f%%, #00000000 %.1f%%)", pct, pct);
                b->SetProperty("decorator", g);
            }
        }
        return;
    }
    importThread_.join();
    if (!importResult_.ok) {
        step_ = SetupStep::Import;
        importNote_ = importResult_.error;
        render();
        return;
    }
    reloadAfterImport();
    showModal("Brought over", importResult_.summary, "");
}

// The files are in place: read them like a normal start (settings, mapping, mods, the remembered game).
void App::reloadAfterImport() {
    oldInstalls_.clear();
    step_ = SetupStep::Choose;
    screen_ = Screen::Setup;
    model_.reloadUserData();
    nav_.swapConfirmBack = input_.swapConfirmBack;
    if (!state_.gamePath.empty()) {
        const fs::path p = pathFromUtf8(state_.gamePath);
        std::error_code ec;
        if (fs::exists(p, ec)) {
            startupCheck_ = true;   // the same quiet check as at start: a verified game goes straight to the main screen
            beginCheck(p);
            return;
        }
        setupNote_ = "Your settings are back. The game file your old version used could not be found, so please choose it again.";
    }
    render();
}
