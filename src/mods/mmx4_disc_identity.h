#pragma once
/* The original Mega Man X4 (USA) files the bundled packages depend on. Each
 * package targets the files it hooks, patches or reads instead of one disc
 * image, so any image with the same game data works. The program holds the
 * sector of every file, so an equal program also means an equal layout. */
#include "mmx4_resident_catalog.h"
#include "mod_packages.h"

#include <set>
#include <string>

namespace mmx4 {

constexpr const char* kProgram = "SLUS_005.61";
constexpr const char* kProgramSha256 =
    "dae43d44a9f3176208830ddbba0607bb627ebcd7faf9b36fc03dd0ffda34d2e8";

inline const PSXRecompV4::DiscFileIdentities& original_files() {
    static const auto files = [] {
        /* The resident catalog hashes these three to the end of their last
         * sector, not to their exact length. No package depends on them. */
        const std::set<std::string> padded = {
            "ARC/MOJIPAT.ARC", "ARC/PL00SEP.ARC", "ARC/PL01SEP.ARC"};
        PSXRecompV4::DiscFileIdentities out;
        out[kProgram] = kProgramSha256;
        for (const auto& file : MMX4Files)
            if (!padded.count(file.path)) out[file.path] = file.stock_sha256;
        return out;
    }();
    return files;
}

}  // namespace mmx4
