// Home (hero banner, what's new, quick cards), Feedback (on the crash-report code) and the centred frame (full-width hero and shelf,
// content centred up to kMaxContentDp on ultrawide windows; TV mode class). See docs/DESIGN_BRIEF_hub.md.
#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>

#include <nlohmann/json.hpp>

#include "core/crash_report.h"
#include "ui/App.h"

#ifndef LAUNCHER_VERSION
#define LAUNCHER_VERSION "dev"
#endif

namespace fs = std::filesystem;

namespace {
constexpr float kMaxContentDp = 1840.f;   // the content column never gets wider than this, however wide the window

nlohmann::json loadHome(const fs::path& exeDir) {
    std::ifstream f(exeDir / "config" / "home.json", std::ios::binary);
    if (!f) return nlohmann::json::object();
    nlohmann::json j = nlohmann::json::parse(f, nullptr, false);
    return j.is_object() ? j : nlohmann::json::object();
}
}  // namespace

// Side padding so the content column is centred; the hero and the header bar themselves stay full width.
void App::layoutFrame() {
    Rml::Context* ctx = doc_ ? doc_->GetContext() : nullptr;
    if (!ctx) return;
    const bool tv = tvMode();
    if (tv != lastTvClass_) { lastTvClass_ = tv; doc_->SetClass("tv", tv); lastFrameDp_ = -1.f; }
    const float dp = ctx->GetDensityIndependentPixelRatio() > 0.f ? ctx->GetDensityIndependentPixelRatio() : 1.f;
    const float w = float(ctx->GetDimensions().x) / dp;
    if (std::fabs(w - lastFrameDp_) < 0.5f) return;
    lastFrameDp_ = w;
    const float extra = std::max(0.f, (w - kMaxContentDp) * 0.5f);
    char pad[32];
    std::snprintf(pad, sizeof pad, "%.1fdp", 40.f + extra);   // 40 dp = --page-x
    for (const char* id : {"header", "screen", "hero", "hints"}) {
        if (auto* e = doc_->GetElementById(id)) {
            e->SetProperty("padding-left", pad);
            e->SetProperty("padding-right", pad);
        }
    }
}

std::string App::renderHeroHtml() {
    const nlohmann::json home = loadHome(paths_.exeDir);
    const std::string tag = home.value("tagline", std::string());
    std::string h = "<div class=\"herobody\"><div class=\"herotext\"><div class=\"label herolabel\">YOUR GAME · XBOX RECOMP · EARLY ALPHA";
    if (!model_.gameVersion.empty()) h += " · " + esc(model_.gameVersion);
    h += "</div><div class=\"title hero-title\">" + esc(profile_.gameTitle) + "</div>";
    if (!tag.empty()) h += "<div class=\"hero-sub\">" + esc(tag) + "</div>";
    h += "</div><div class=\"row heroact\">"
         "<button class=\"nav\" data-action=\"tab\" data-arg=\"overview\" data-key=\"hero-game\"><span class=\"marker\"/>GAME OPTIONS</button>"
         "<button class=\"nav play default\" data-action=\"play\" data-key=\"play\"><span class=\"marker\"/>PLAY</button></div></div>";
    return h;
}

std::string App::renderHome() {
    const nlohmann::json home = loadHome(paths_.exeDir);
    std::string h = "<div class=\"homegrid\"><div class=\"homecol colwide\">";
    // what's new
    h += "<div class=\"card\"><div class=\"card-title\">" + esc(home.value("whats_new_title", std::string("What's new"))) + " · v" + esc(LAUNCHER_VERSION) + "</div>";
    if (home.contains("whats_new") && home["whats_new"].is_array())
        for (auto& it : home["whats_new"])
            if (it.is_array() && it.size() >= 2 && it[0].is_string() && it[1].is_string())
                h += "<div class=\"hl-row\"><span class=\"badge\">" + esc(it[0].get<std::string>()) + "</span><span>" + esc(it[1].get<std::string>()) + "</span></div>";
    h += "</div></div><div class=\"homecol colmid\">";
    // your game: a tile with the game's picture, its build and the verified line
    h += "<div class=\"card\"><div class=\"card-title\">GAMES</div><div class=\"row gamerow\"><div class=\"gametile\"><div class=\"gametile-name\">" + esc(profile_.gameTitle) + "</div></div>"
         "<div class=\"gametile soon\"><div class=\"gametile-soon\">NEXT REPLAY REVIVAL GAME</div></div></div>"
         "<div class=\"lbl\" style=\"margin-top: 12dp\">" + esc(model_.gameVersion.empty() ? std::string("Game program not found") : "Build " + model_.gameVersion) +
         "</div><div class=\"muted small\">" + esc(state_.gameRegion.empty() ? std::string("Not checked") : "Your copy is verified (" + state_.gameRegion + ")") + "</div>"
         "<div class=\"row\" style=\"margin-top: 12dp\"><button class=\"nav ghost\" data-action=\"change-game\" data-key=\"home-change\"><span class=\"marker\"/>CHANGE GAME</button></div></div>";
    h += "</div><div class=\"homecol colnarrow\">";
    // mods
    int on = 0, total = 0;
    for (const auto& m : mods_.mods()) { ++total; on += m.enabled ? 1 : 0; }
    h += "<div class=\"card\"><div class=\"card-title\">MODS · " + std::to_string(total) + " INSTALLED</div><div class=\"lbl\">" + std::to_string(on) + " of " + std::to_string(total) + " switched on</div>";
    for (const auto& m : mods_.mods()) {
        if (m.id.empty()) continue;
        h += "<div class=\"hl-row\"><span class=\"badge\" style=\"" + std::string(m.enabled ? "" : "color: #7C9CC4; border-color: #7C9CC4") + "\">" + (m.enabled ? "ON" : "OFF") + "</span><span>" + esc(m.title()) + "</span></div>";
    }
    h += "<div class=\"row\" style=\"margin-top: 12dp\"><button class=\"nav ghost\" data-action=\"tab\" data-arg=\"mods\" data-key=\"home-mods\"><span class=\"marker\"/>MANAGE MODS</button></div></div>";
    // saves
    std::string last = "No backup yet";
    if (backupsSupported()) {
        for (const auto& e : listBackups(paths_.exeDir))
            if (isOwnBackup(paths_.exeDir, e.dir)) { last = describeBackup(e.meta); break; }
    }
    h += "<div class=\"card\"><div class=\"card-title\">SAVES</div><div class=\"lbl\">" + std::string(state_.autoBackup ? "Backed up automatically" : "Automatic backups are off") +
         "</div><div class=\"muted small\">" + esc(last) + "</div>"
         "<div class=\"row\" style=\"margin-top: 12dp\"><button class=\"nav ghost\" data-action=\"tab\" data-arg=\"saves\" data-key=\"home-saves\"><span class=\"marker\"/>OPEN SAVES</button></div></div>";
    h += "</div></div>";
    return h;
}

std::string App::renderFeedback() {
    std::string h = "<p class=\"secondary\">Found a bug or have an idea? Write it here and save a small report. Nothing is sent by the launcher: it saves a zip on your desktop and "
                    "opens the page where you attach it.</p>";
    h += "<div class=\"card\"><div class=\"card-title\">YOUR MESSAGE</div>"
         "<input type=\"text\" id=\"feedback-note\" class=\"nav field\" data-key=\"feedback-note\" value=\"" + esc(feedbackNote_) + "\"/>"
         "<div class=\"flabel\">What happened, or what would you like? Your name and folder names are removed from what is saved.</div></div>";
    h += "<div class=\"setrow\"><div class=\"setlabel\"><div class=\"lbl\">Include my PC's details and the game's logs</div>"
         "<div class=\"muted small\">The launcher and game version, your graphics card, your game settings and the game's log from the last start. With a crash, the crash dump too. Off: only your message.</div></div>"
         "<button class=\"nav\" data-action=\"feedback-details\" data-key=\"feedback-details\"><span class=\"marker\"/>" + std::string(feedbackDetails_ ? "ON" : "OFF") + "</button></div>";
    h += "<div class=\"row\" style=\"margin-top: 16dp\"><button class=\"nav primary default\" data-action=\"feedback-save\" data-key=\"feedback-save\"><span class=\"marker\"/>SAVE FEEDBACK REPORT</button></div>";
    return h;
}

bool App::textFieldFocused() const {
    Rml::Element* f = doc_ ? doc_->GetContext()->GetFocusElement() : nullptr;
    return f && f->GetTagName() == "input";
}

bool App::feedbackAct(const std::string& action, const std::string&) {
    if (action == "feedback-details") { feedbackDetails_ = !feedbackDetails_; render(); return true; }
    if (action == "feedback-save") { saveFeedbackReport(); return true; }
    return false;
}

void App::saveFeedbackReport() {
    CrashReportInput in;
    in.feedback = true;
    in.includeDetails = feedbackDetails_;
    in.note = feedbackNote_;
    in.evidence = findCrashEvidence(dumpDir(), game_.outLog(), game_.errLog(), lastRunSecs_ + 120.0);
    in.outLog = game_.outLog();
    in.errLog = game_.errLog();
    in.settingsDir = settingsDir();
    in.info = std::string("Feedback report\nLauncher ") + LAUNCHER_VERSION + "\n";
    if (feedbackDetails_) {
        in.info += std::string("Game ") + (gameVersion_.empty() ? "build unknown" : gameVersion_) + "\n";
        if (!disp_.displays.empty()) {
            const DisplayInfo& dp = disp_.displays[size_t(std::min<int>(selDisplay_, int(disp_.displays.size()) - 1))];
            in.info += "Display: native " + std::to_string(dp.desktop.w) + "x" + std::to_string(dp.desktop.h) + ", OS scale " + std::to_string(int(dp.scale * 100.f)) + "%\n";
        }
        in.info += "Graphics: " + (gpuInfo_.empty() ? std::string("unknown") : gpuInfo_) + "\n";
        if (lastRunSecs_ > 0) in.info += supportDetails(lastExitCode_, lastRunSecs_);
    }
    in.supportText = "Please send this zip to the people working on the game: " + profile_.supportUrl + " (open a new issue there and attach the zip).";
    auto add = [&](const std::string& from, const std::string& to) { if (!from.empty()) in.redactions.push_back({from, to}); };
    add(state_.gamePath, "<game folder>");
    add(pathToUtf8(paths_.dataDir), "<launcher data>");
    add(pathToUtf8(paths_.exeDir), "<launcher folder>");
    std::string desktop;
    if (const char* o = std::getenv("LAUNCHER_DESKTOP")) desktop = o;
    else if (const char* d = SDL_GetUserFolder(SDL_FOLDER_DESKTOP)) desktop = d;
    if (desktop.empty()) desktop = pathToUtf8(paths_.dataDir);
    char stamp[32];
    const std::time_t now = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &now);
#else
    localtime_r(&now, &tmv);
#endif
    std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tmv);
    in.outZip = pathFromUtf8(desktop) / (std::string("STE-feedback-") + stamp + ".zip");
    std::string err;
    if (!writeCrashReport(in, err)) { showModal("The report could not be saved", err, ""); return; }
    if (!profile_.supportUrl.empty()) SDL_OpenURL(profile_.supportUrl.c_str());
    showModal("Feedback report saved",
              "The report is on your desktop: " + pathToUtf8(in.outZip.filename()) + "\n\n" + in.supportText +
                  "\n\nIt holds your message" + (feedbackDetails_ ? " and the details you chose to include" : "") + ". Your user name and folders are removed from the text files. "
                  "The launcher sends nothing by itself.", "");
}
