#include "mmx4_community_assets.h"
#include "mmx4_resident_catalog.h"
#include "mmx4_asset_tables.h"
#include "mod_plugins.h"
#include "crash_trace.h"
#include <cstdio>

namespace {
constexpr const char* Plugins[]={"mmx4.community.zero-buster","mmx4.community.transparent-hud",
    "mmx4.community.hybrid-buster","mmx4.community.plasma-boss-filter"};
constexpr const char* Paths[]={"ARC/PL00_U.ARC","ARC/PL01_U.ARC","ARC/PL02_U.ARC"};
bool prepared=false;
void reset() {prepared=false;Mmx4AssetTables::reset();}
void activate(const char* resource) {
    if (prepared) return;
    try {
        unsigned flags=0;
        for (unsigned i=0;i<4;++i) if (psx_mod_feature_active(Mmx4Community::Package,Mmx4Community::Features[i])) flags|=1u<<i;
        const uint8_t* bytes=nullptr;uint64_t size=0;
        if (!flags || !psx_mod_current_resource_bytes(resource,&bytes,&size) || size>1024*1024)
            throw std::runtime_error("Built-in community asset recipe is unavailable");
        const auto recipes=Mmx4Community::recipes(bytes,size);
        Mmx4Community::Archives original;
        for (unsigned i=0;i<3;++i) {
            uint32_t count=0;
            if (!psx_mod_read_disc_file(Paths[i],nullptr,0,&count) || count>4*1024*1024)
                throw std::runtime_error("Cannot read the selected original disc");
            Mmx4Community::Bytes file(count);
            if (!psx_mod_read_disc_file(Paths[i],file.data(),count,&count))
                throw std::runtime_error("Cannot read original player assets");
            original[i]=Mmx4Language::unpack(file);
        }
        const auto derived=Mmx4Community::compose(original,recipes,flags);
        // Finish and guard all three assets before publishing any extent.
        std::array<Mmx4Community::Bytes,3> files;
        for (unsigned i=0;i<3;++i) files[i]=Mmx4Language::pack(derived[i]);
        std::array<unsigned,3> indexes{};
        for (unsigned i=0;i<3;++i)
            while (indexes[i]<138 && std::strcmp(MMX4Files[indexes[i]].path,Paths[i])) ++indexes[i];
        if ((flags&Mmx4Community::ZeroBuster) && psx_mod_feature_active("mmx4.coop","coop"))
            Mmx4AssetTables::reserve_zero_bank(indexes[0],indexes[1],indexes[2]);
        for (unsigned i=0;i<3;++i) {
            const unsigned index=indexes[i];
            for(unsigned member=0;member<original[i].size();++member)
                Mmx4AssetTables::remember_source_member(index,member,original[i][member].data);
            Mmx4AssetTables::mount_file(index,files[i]);
        }
        prepared=true;
        std::fprintf(stderr,"mmx4.community: patches=%u; by: flpstrike (implementation) and hasungkee (sprites); original image unchanged\n",flags);
    } catch (const std::exception& error) {
        psx_fatal_halt((std::string("X4 community patches: ")+error.what()).c_str());
    }
}
void zero() {activate("assets-zero-buster");}
void hud() {activate("assets-transparent-hud");}
void hybrid() {activate("assets-hybrid-buster");}
void plasma() {activate("assets-plasma-boss-filter");}
}
PSX_MOD_CONSTRUCTOR(mmx4_register_community_patches) {
    void (*activators[])()={zero,hud,hybrid,plasma};
    for (unsigned i=0;i<4;++i) {
        psx_mod_register_session_reset_plugin(Plugins[i],reset);
        psx_mod_register_activation_plugin(Plugins[i],activators[i]);
        psx_mod_register_function_entry_plugin(Plugins[i],0x800dae8c,Mmx4AssetTables::entry);
        psx_mod_register_vblank_plugin(Plugins[i],Mmx4AssetTables::publish);
        psx_mod_register_savestate_plugin(Plugins[i],Mmx4AssetTables::restored);
    }
}
