/* Every bundled package must target the original files it depends on, never one
 * disc image: an image with the same game data is accepted whatever its movies,
 * music or error-correction bytes hold, and a changed program or data file is
 * refused with its name. */
#include "mmx4_disc_identity.h"
#include "mod_packages.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <string>

namespace {

using namespace PSXRecompV4;
namespace fs = std::filesystem;
constexpr const char* kGameId = "SLUS-00561";
/* Another image with equal game data: its digest must not matter. */
const std::string kOtherImage(64, '7');

/* The files each plugin reads, beyond the program it hooks. A package that
 * starts reading another file must name it here and in its manifest. */
const std::map<std::string, std::set<std::string>> kReads = {
    {"mmx4.complete-story", {"ARC/PL00_U.ARC"}},
    {"mmx4.community-patches", {"ARC/PL00_U.ARC", "ARC/PL01_U.ARC", "ARC/PL02_U.ARC"}},
    {"mmx4.coop-stage-select",
     {"ARC/ST0D_0X.ARC", "ARC/ST0D_0Z.ARC", "ARC/COL0D_0X.ARC", "ARC/COL0D_0Z.ARC"}},
    {"mmx4.coop",
     {"ARC/PL00_U.ARC", "ARC/PL01_U.ARC", "ARC/PL02_U.ARC", "ARC/COL0F_U0.ARC",
      "ARC/ST0D_0X.ARC", "ARC/ST0D_0Z.ARC", "ARC/COL0D_0X.ARC", "ARC/COL0D_0Z.ARC"}},
    {"mmx4.localization",
     {"ARC/LOAD_U.ARC", "ARC/ST0E_U0.ARC", "ARC/COL0E_U0.ARC",
      "ARC/PL00_U.ARC", "ARC/PL01_U.ARC", "ARC/PL02_U.ARC"}},
};

int fail(const std::string& message) {
    std::cerr << "FAIL: " << message << "\n";
    return 1;
}
void no_op_plugin() {}

std::string errors_of(const ModResolution& plan) {
    std::string text;
    for (const auto& error : plan.errors) text += error + "; ";
    return text;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return fail("expected the preloaded mods root");
    const auto root = fs::weakly_canonical(fs::temp_directory_path()) /
        ("mmx4-disc-identity-test-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code ec;
    if (fs::exists(root)) return fail("unique test directory already exists");
    fs::copy(argv[1], root, fs::copy_options::recursive, ec);
    if (ec) return fail("could not stage catalog copy: " + ec.message());

    ModPackageManager manager(root);
    std::string error;
    if (!manager.scan(&error) || !manager.load_state(&error)) return fail(error);
    mod_clear_plugins_for_tests();
    std::set<std::string> plugins;
    for (const auto& [id, versions] : manager.packages()) {
        const auto* package = manager.selected_package(id);
        if (!package) return fail(id + " has no selected version");
        if (package->targets.size() != 1) return fail(id + " must have one target");
        const auto& target = package->targets.front();
        if (!target.disc_sha256.empty()) return fail(id + " is tied to one disc image");
        /* Release installs carry no loose executable to measure. */
        if (!target.exe_sha256.empty()) return fail(id + " is tied to a loose executable");
        if (!target.disc_files.count(mmx4::kProgram)) return fail(id + " does not name the program");
        for (const auto& [path, identity] : target.disc_files) {
            const auto known = mmx4::original_files().find(path);
            if (known == mmx4::original_files().end() || known->second.sha256 != identity.sha256)
                return fail(id + " has a wrong identity for " + path);
        }
        const auto reads = kReads.find(id);
        if (reads != kReads.end())
            for (const auto& path : reads->second)
                if (!target.disc_files.count(path)) return fail(id + " does not name " + path);
        if (reads == kReads.end() && target.disc_files.size() != 1)
            return fail(id + " names data files it is not known to read");
        for (const auto& overlay : package->overlays)
            if (overlay.expected_sha256.empty())
                return fail(id + " replaces disc data without checking the original");
        for (const auto& plugin : package->plugins) plugins.insert(plugin.id);
    }
    /* Co-op loads both characters' palettes of whichever stage is playing. */
    const auto& coop = manager.selected_package("mmx4.coop")->targets.front().disc_files;
    const auto& localization =
        manager.selected_package("mmx4.localization")->targets.front().disc_files;
    size_t palettes = 0;
    for (const auto& [path, identity] : mmx4::original_files()) {
        (void)identity;
        if (path.size() == 16 && path.rfind("ARC/COL", 0) == 0 && path[9] == '_' &&
            (path[11] == 'X' || path[11] == 'Z')) {
            ++palettes;
            if (!coop.count(path)) return fail("mmx4.coop does not name " + path);
        }
    }
    if (palettes != 50) return fail("unexpected stage palette count " + std::to_string(palettes));
    if (localization.size() != 58) return fail("localization must name its audio and text archives");

    for (const auto& id : plugins)
        if (!mod_register_activation_plugin(id, no_op_plugin))
            return fail("could not register plugin " + id);
    const auto resolve = [&](const DiscFileIdentities& files) {
        return manager.resolve(kGameId, "", kOtherImage, false, files);
    };
    /* Japanese media needs the player's second disc, which this test has not. */
    const auto only_media = [](const ModResolution& plan) {
        for (const auto& message : plan.errors)
            if (message.find("japanese-disc") == std::string::npos &&
                message.find("english-movies") == std::string::npos) return false;
        return !plan.errors.empty();
    };
    size_t features = 0;
    std::set<std::string> covered;
    for (const auto& [id, versions] : manager.packages()) {
        const auto* package = manager.selected_package(id);
        for (const auto& feature : package->features) {
            const bool was = manager.feature_enabled(id, feature.id);
            if (!manager.set_feature_enabled(id, feature.id, true, &error)) return fail(error);
            const auto plan = resolve(mmx4::original_files());
            if (!plan.ok && !only_media(plan))
                return fail(id + "/" + feature.id + " is refused on another image with equal data: " +
                            errors_of(plan));
            ++features;
            if (covered.insert(id).second) {
                for (const auto& [path, identity] : package->targets.front().disc_files) {
                    (void)identity;
                    auto changed = mmx4::original_files();
                    changed[path].sha256 = std::string(64, 'a');
                    const auto refused = resolve(changed);
                    if (refused.ok || errors_of(refused).find(path + " differs") == std::string::npos)
                        return fail(id + " must refuse a changed " + path + " by name");
                }
            }
            if (!manager.set_feature_enabled(id, feature.id, was, &error)) return fail(error);
        }
    }
    if (covered.size() != manager.packages().size()) return fail("a package was not checked");
    fs::remove_all(root, ec);
    std::cout << "PASS: " << covered.size() << " packages and " << features
              << " features accept another image with equal data\n";
    return 0;
}
