#include "mmx4_asset_tables.h"
#include "mmx4_language_assets.h"
#include "mmx4_resident_catalog.h"
#include "mod_plugins.h"
#include "crash_trace.h"
#include "psx_sha256.h"
#include <algorithm>
#include <array>
#include <map>
#include <cstdio>
#include <stdexcept>
#include <utility>

namespace Mmx4AssetTables {
namespace {
struct Patch { uint32_t address, original, value; };
std::vector<Patch> patches;
std::vector<std::pair<uint32_t, std::vector<uint8_t>>> blobs;
bool applied = false, entered = false;
struct SourceIdentity { size_t size; std::array<uint8_t,32> sha; };
std::map<std::pair<unsigned,unsigned>,SourceIdentity> sources;
bool zero_bank_reserved = false;
std::array<unsigned,3> players; // X, Zero, Ultimate Armor X
std::map<unsigned,std::vector<uint8_t>> player_files;
SourceIdentity identity(const std::vector<uint8_t>& bytes) {
    SourceIdentity result{bytes.size(),{}};
    psx_sha256_compute(bytes.data(),bytes.size(),result.sha.data());return result;
}
}

void reset() {
    patches.clear(); blobs.clear(); sources.clear(); applied = false; entered = false;
    zero_bank_reserved = false; player_files.clear();
}

void remember_source_member(unsigned file,unsigned member,const std::vector<uint8_t>& bytes) {
    const auto value=identity(bytes);const auto key=std::make_pair(file,member);
    const auto found=sources.find(key);
    if(found!=sources.end() && (found->second.size!=value.size || found->second.sha!=value.sha))
        throw std::runtime_error("Conflicting X4 source member identities");
    sources[key]=value;
}
bool source_member_matches(unsigned file,unsigned member,const std::vector<uint8_t>& bytes) {
    const auto found=sources.find(std::make_pair(file,member));
    return found!=sources.end() && found->second.size==bytes.size() && found->second.sha==identity(bytes).sha;
}

void patch(uint32_t address, uint32_t original, uint32_t value) {
    for (auto& existing : patches) if (existing.address == address) {
        if (existing.original != original)
            throw std::runtime_error("Conflicting X4 asset baseline guards");
        existing.value = value;
        applied = false;
        return;
    }
    patches.push_back({address, original, value});
    applied = false;
}

void guest_blob(uint32_t address, std::vector<uint8_t> bytes) {
    blobs.push_back({address, std::move(bytes)});
    applied = false;
}

static void mount_exact(unsigned index, const std::vector<uint8_t>& bytes) {
    if (index >= std::size(MMX4Files) || bytes.size() < 4 || bytes.size() > UINT32_MAX)
        throw std::runtime_error("Invalid X4 derived file contract");
    uint32_t lba = 0;
    if (!psx_mod_replace_disc_file(MMX4Files[index].path, bytes.data(), uint32_t(bytes.size()), &lba))
        throw std::runtime_error("Cannot mount derived X4 asset");
    const auto& original = MMX4FileContracts[index];
    const uint32_t table = 0x800f0e18 + index * 12;
    const uint32_t first = uint32_t(bytes[0]) | uint32_t(bytes[1]) << 8 |
        uint32_t(bytes[2]) << 16 | uint32_t(bytes[3]) << 24;
    patch(table, original.lba, lba);
    patch(table + 4, original.size, uint32_t(bytes.size()));
    patch(table + 8, original.first, first);
}

void reserve_zero_bank(unsigned x, unsigned zero, unsigned ultimate_x) {
    players = {x, zero, ultimate_x};
    zero_bank_reserved = true;
}

void mount_file(unsigned index, const std::vector<uint8_t>& bytes) {
    if (!zero_bank_reserved || std::find(players.begin(), players.end(), index) == players.end()) {
        mount_exact(index, bytes);
        return;
    }
    player_files[index] = bytes;
    if (index == players[1]) mount_exact(index, bytes);
    const auto zero = player_files.find(players[1]);
    // Zero's length decides X's, so a new Zero archive lays out both X's again.
    for (unsigned x : {players[0], players[2]}) {
        const auto file = player_files.find(x);
        if (file == player_files.end() || (index != x && index != players[1])) continue;
        if (zero == player_files.end()) { mount_exact(x, file->second); continue; }
        auto members = Mmx4Language::unpack(file->second);
        const std::vector<uint8_t> header(file->second.begin(), file->second.begin() + 2048);
        mount_exact(x, Mmx4Language::reserve_zero_bank(members, Mmx4Language::unpack(zero->second)) ?
            Mmx4Language::pack(members, header) : file->second);
    }
}

void publish() {
    if (!entered || applied || patches.empty()) return;
    if (psx_mod_read_word(0x800f0e18) != MMX4FileContracts[0].lba) return;
    // Retain the original/final expected-byte guards and validate the whole
    // transaction before any table or auxiliary cue data is written.
    for (const auto& patch : patches) {
        const auto word = psx_mod_read_word(patch.address);
        if (word != patch.original && word != patch.value) {
            char detail[160];
            std::snprintf(detail, sizeof detail,
                "X4 asset overlay: Executable table at %08x: expected %08x, found %08x",
                patch.address, patch.original, word);
            psx_fatal_halt(detail);
        }
    }
    for (const auto& patch : patches) psx_mod_write_word(patch.address, patch.value);
    for (const auto& blob : blobs)
        for (size_t i = 0; i < blob.second.size(); ++i)
            psx_mod_write_byte(blob.first + uint32_t(i), blob.second[i]);
    applied = true;
    // Preserve the existing language/media qualification counter.
    psx_mod_counter_add("mmx4.language.tables_published", 1);
}

void entry(CPUState*, uint32_t) { entered = true; publish(); }
void restored() { applied = false; entered = psx_mod_game_started() != 0; publish(); }
}
