// Presets and keys added later (config/settings.json "added_to_presets"). Usage: preset_test <settings.json> <work dir>. Exit 0 = pass.
#include "core/settings.h"

#include <cstdio>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++fails; } } while (0)

static std::string read(const fs::path& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const fs::path dir = argv[2], ini = dir / "ste_video.ini";
    fs::create_directories(dir);
    std::string err;
    Settings s;
    if (!s.loadSchema(argv[1], err)) { std::printf("%s\n", err.c_str()); return 2; }
    for (const std::string id : {"original", "enhanced", "remastered", "ultra", "low"}) {
        const bool trims = id == "enhanced" || id == "remastered" || id == "ultra";
        s.applyPreset(id);
        CHECK(s.activePreset() == id);
        CHECK(s.value("video.hud_bar_fit").value_or("") == (trims ? "1" : "0"));
        CHECK(s.save(dir, err));
        CHECK((read(ini).find("hud_bar_fit") != std::string::npos) == trims);
        // the same preset as an older launcher saved it: without the key
        s.set("video.hud_bar_fit", std::nullopt);
        CHECK(s.save(dir, err));
        s.load(dir);
        s.completePresets();
        CHECK(s.activePreset() == id);
        CHECK(s.hasValue("video.hud_bar_fit") == trims);
    }
    // camera shake is a comfort choice: presets keep it
    s.set("video.camera_shake", "0");
    s.applyPreset("original");
    CHECK(s.value("video.camera_shake").value_or("") == "0" && s.activePreset() == "original");
    s.set("video.camera_shake", std::nullopt);
    // so is the lens flare
    s.set("video.lens_flare", "0");
    s.applyPreset("original");
    CHECK(s.value("video.lens_flare").value_or("") == "0" && s.activePreset() == "original");
    s.set("video.lens_flare", std::nullopt);
    // Custom settings stay as they are
    s.applyPreset("enhanced");
    s.set("video.hud_bar_fit", std::nullopt);
    s.set("video.draw_distance", "3");
    s.completePresets();
    CHECK(!s.hasValue("video.hud_bar_fit"));
    // a preset default (variable refresh Off) does not get in the way
    s.setPresetDefault("video.vrr", "off");
    s.applyPreset("ultra");
    s.set("video.hud_bar_fit", std::nullopt);
    s.completePresets();
    CHECK(s.activePreset() == "ultra");
    std::printf(fails ? "%d failed\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
