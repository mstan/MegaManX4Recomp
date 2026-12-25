#include "mod_plugins.h"
#include "mod_media.h"
#include "iso_reader.h"
#include "psx_sha256.h"
#include "mmx4_language_assets.h"
#include "mmx4_fmv_pack.h"
#include "mmx4_community_assets.h"
#include "mmx4_resident_catalog.h"
#include "native_text.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <cstring>
using namespace PSXRecompV4;
using namespace Mmx4Language;
namespace fs=std::filesystem;
using Call=void(*)(void);
static auto& activation() {static std::map<std::string,Call> c;return c;}
static auto& resetters() {static std::map<std::string,Call> c;return c;}
static auto& ticks() {static std::map<std::string,Call> c;return c;}
static auto& restores() {static std::map<std::string,Call> c;return c;}
static auto& entries() {static std::map<std::string,PSXModFunctionEntryCallback> c;return c;}
static std::shared_ptr<const std::vector<uint8_t>> donor_bytes;
static std::vector<uint8_t> community_payload;
static unsigned community_mask;
static bool coop;
static std::map<std::string,uint32_t> replacement_lbas;
static std::vector<uint8_t> catalog,ram(2*1024*1024),exe;
static std::map<uint32_t,uint8_t> aperture;
static std::map<std::string,std::vector<uint8_t>> replacements;
static std::string catalog_path,language="es",movie_subtitles="none";
static PS1::ISOReader original;
static unsigned options,appended;static uint32_t next_lba,next_guest;
static void check(bool ok,const std::string& text) {if(!ok)throw std::runtime_error(text);}
extern "C" {
int psx_mod_register_activation_plugin(const char* id,Call cb) {activation()[id]=cb;return 1;}
int psx_mod_register_session_reset_plugin(const char* id,Call cb) {resetters()[id]=cb;return 1;}
int psx_mod_register_vblank_plugin(const char* id,Call cb) {ticks()[id]=cb;return 1;}
int psx_mod_register_savestate_plugin(const char* id,Call cb) {restores()[id]=cb;return 1;}
int psx_mod_feature_active(const char* package,const char* feature) {
    if(!std::strcmp(package,"mmx4.coop"))return coop && !std::strcmp(feature,"coop");
    if(std::strcmp(package,"mmx4.community-patches"))return 0;
    const char* names[]={"zero-buster","transparent-hud","hybrid-buster","plasma-boss-filter"};
    for(unsigned i=0;i<4;++i)if(!std::strcmp(feature,names[i]))return (community_mask&(1u<<i))!=0;
    return 0;
}
int psx_mod_register_function_entry_plugin(const char* id,uint32_t,PSXModFunctionEntryCallback cb) {entries()[id]=cb;return 1;}
int psx_mod_game_started() {return 1;}
void psx_mod_counter_add(const char*,uint32_t) {}
void psx_fatal_halt(const char* why) {throw std::runtime_error(why);}
int psx_mod_option_value(const char*,const char*,const char* id,char* out,uint32_t n) {
    if(!std::strcmp(id,"subtitles")) {std::snprintf(out,n,"%s",movie_subtitles.c_str());return 1;}
    if(!std::strcmp(id,"language")) {std::snprintf(out,n,"%s",language.c_str());return 1;}
    unsigned bit=!std::strcmp(id,"fmvs")?1:!std::strcmp(id,"voices")?2:4;
    std::snprintf(out,n,"%s",options&bit?"true":"false");return 1;
}
int psx_mod_current_resource_path(const char*,char* out,uint32_t n) {std::snprintf(out,n,"%s",catalog_path.c_str());return 1;}
int psx_mod_current_resource_bytes(const char* id,const uint8_t** out,uint64_t* size) {
    if(!std::strncmp(id,"assets-",7)) {*out=community_payload.data();*size=community_payload.size();return 1;}
    if(!std::strcmp(id,language=="pt-br"?"catalog-pt-br":"catalog")) {*out=catalog.data();*size=catalog.size();return 1;}
    *out=donor_bytes->data();*size=donor_bytes->size();return 1;
}
int psx_mod_read_disc_file(const char* path,void* out,uint32_t capacity,uint32_t* size) {
    auto found=replacements.find(path);
    if(found!=replacements.end()) {
        *size=uint32_t(found->second.size());
        if(!out)return capacity==0;
        if(capacity<*size)return 0;
        std::memcpy(out,found->second.data(),*size);return 1;
    }
    PS1::ISOFileEntry file;
    if(!original.FindFile(path,file))return 0;
    *size=file.size;
    if(!out)return capacity==0;
    return capacity>=*size && original.ReadFile(path,static_cast<uint8_t*>(out),capacity)==*size;
}
int psx_mod_append_disc_extent(const char*,uint64_t offset,uint32_t count,uint32_t* lba) {
    check(offset<=donor_bytes->size() && uint64_t(count)*2336<=donor_bytes->size()-offset,"donor stream bounds");
    check(uint64_t(next_lba)+count+150<=450000,"native CD timeline capacity");
    *lba=next_lba;next_lba+=count;++appended;return 1;
}
int psx_mod_replace_disc_file(const char* path,const void* data,uint32_t size,uint32_t* lba) {
    const auto* p=static_cast<const uint8_t*>(data);replacements[path]={p,p+size};
    *lba=next_lba;replacement_lbas[path]=*lba;next_lba+=(size+2047)/2048;return 1;
}
uint32_t psx_mod_alloc_guest_memory(uint32_t size,uint32_t alignment) {
    next_guest=(next_guest+alignment-1)&~(alignment-1);const auto p=next_guest;next_guest+=size;return p;
}
static uint8_t read(uint32_t address) {return address<0x80200000?ram[address&0x1fffff]:aperture[address];}
uint32_t psx_mod_read_word(uint32_t address) {
    uint32_t w=0;for(unsigned i=0;i<4;++i)w|=uint32_t(read(address+i))<<(i*8);return w;
}
void psx_mod_write_byte(uint32_t address,uint8_t v) {
    if(address<0x80200000)ram[address&0x1fffff]=v;else aperture[address]=v;
}
void psx_mod_write_word(uint32_t address,uint32_t w) {for(unsigned i=0;i<4;++i)psx_mod_write_byte(address+i,uint8_t(w>>(i*8)));}
}
static std::vector<uint8_t> read_file(const std::string& path) {
    uint32_t size=0;check(psx_mod_read_disc_file(path.c_str(),nullptr,0,&size),"file query "+path);
    std::vector<uint8_t> data(size);check(psx_mod_read_disc_file(path.c_str(),data.data(),size,&size),"file read "+path);return data;
}

static void community_with_japanese(const char* us_path,const char* jp_path,const char* payload_path) {
    check(original.Open(us_path),"open original US disc");
    std::string error;
    check(load_mod_media(jp_path,"psx-mode2",589683488,
        "829185314c9040d74f66c5babdb08a6fa58239d299afae11fd396f4c243874d7",donor_bytes,&error),error);
    std::ifstream payload(payload_path,std::ios::binary);
    community_payload={std::istreambuf_iterator<char>(payload),{}};
    const auto recipes=Mmx4Community::recipes(community_payload.data(),community_payload.size());
    const char* names[]={"ARC/PL00_U.ARC","ARC/PL01_U.ARC","ARC/PL02_U.ARC"};
    Mmx4Community::Archives original_players;
    for(unsigned i=0;i<3;++i)original_players[i]=unpack(read_file(names[i]));
    exe=read_file("SLUS_005.61");std::copy(exe.begin()+2048,exe.end(),ram.begin()+0x10000);
    const auto stock=ram;
    const char* plugins[]={"mmx4.community.zero-buster","mmx4.community.transparent-hud",
        "mmx4.community.hybrid-buster","mmx4.community.plasma-boss-filter"};
    auto prepare=[&](unsigned mask,unsigned media) {
        for(const auto& cb:resetters())cb.second();
        community_mask=mask;options=media;ram=stock;aperture.clear();replacements.clear();replacement_lbas.clear();
        next_lba=original.GetSectorCount();next_guest=0x8f100000;appended=0;
        for(unsigned bit=0;bit<4;++bit)if(mask&(1u<<bit))activation().at(plugins[bit])();
        if(media&1)activation().at("mmx4.japanese-fmvs")();
        if(media&6)activation().at("mmx4.japanese-media")();
        const auto before=ram;
        for(const auto& cb:ticks())cb.second();
        check(ram==before && before==stock,"no early publication before executable entry");
        for(const auto& cb:entries())cb.second(nullptr,0x800dae8c);
        for(const auto& cb:ticks())cb.second();
        for(const auto& mounted:replacement_lbas) {
            unsigned i=0;while(i<std::size(MMX4Files) && mounted.first!=MMX4Files[i].path)++i;
            check(i<std::size(MMX4Files),"mounted path has a verified game file contract");
            const uint32_t at=0x800f0e18+i*12;const auto& data=replacements.at(mounted.first);
            check(psx_mod_read_word(at)==mounted.second && psx_mod_read_word(at+4)==data.size() &&
                psx_mod_read_word(at+8)==u32(data.data()),"guest table names the final effective archive: "+mounted.first);
        }
    };
    prepare(0,2);
    Mmx4Community::Archives japanese_players;
    for(unsigned i=0;i<3;++i)japanese_players[i]=unpack(read_file(names[i]));
    for(unsigned mask:{2u,1u,8u,4u,3u,5u,6u,7u,9u,10u,11u,12u,13u,14u,15u}) {
        prepare(mask,2);
        const auto expected=Mmx4Community::compose(original_players,recipes,mask);
        for(unsigned i=0;i<3;++i) {
            const auto actual=unpack(read_file(names[i]));
            check(actual.size()==expected[i].size(),"community sprite/text member inventory retained");
            for(size_t n=0;n<actual.size();++n) {
                const auto type=actual[n].type;
                const bool audio=type>>16==2 || type==4 || type==6 || type==7 || type==8;
                const bool donor_unchanged=audio && japanese_players[i].at(n).data==original_players[i].at(n).data;
                const auto& wanted=audio && !donor_unchanged?japanese_players[i].at(n):expected[i].at(n);
                check(type==wanted.type && actual[n].data==wanted.data,
                    audio?"Japanese voices and community sound extensions preserved":"community graphics/text preserved");
            }
        }
        if(mask&1u) {
            const auto zero=unpack(read_file(names[1]));
            check(zero[10].data.size()==3684 && zero[11].data.size()==103328,
                "Zero Buster keeps its added program, samples and native RAM footprint");
        }
        const auto before=ram;const auto before_aperture=aperture;
        for(const auto& cb:ticks())cb.second();check(ram==before,"publication remains idempotent");
        ram=stock;aperture.clear();for(const auto& cb:restores())cb.second();
        check(ram==before && aperture==before_aperture,"current-plan restore republishes final tables and cue data");
        psx_mod_write_word(0x800f119c,0xdecafbad);const auto damaged=ram;const auto damaged_aperture=aperture;
        bool rejected=false;try{restores().at(plugins[0])();}catch(const std::exception&){rejected=true;}
        check(rejected && ram==damaged && aperture==damaged_aperture,"unexpected table values reject before any transaction write");
        std::cout<<"PASS: Japanese Voices + community mask "<<mask<<" (assets/tables/restore/guard)\n";
    }
    prepare(15,6);std::cout<<"PASS: all community patches + Japanese Voices/title\n";
    prepare(15,7);std::cout<<"PASS: all community patches + Japanese Voices/title/FMV\n";
}

// ---- Dialogue translation together with the community patches ----
static std::vector<uint8_t> load(const std::string& path) {
    std::ifstream input(path,std::ios::binary);check(bool(input),"open "+path);
    return {std::istreambuf_iterator<char>(input),{}};
}
static std::string hex_sha(const std::vector<uint8_t>& data) {
    uint8_t digest[32];psx_sha256_compute(data.data(),data.size(),digest);
    std::string text;for(auto b:digest) {text+="0123456789abcdef"[b>>4];text+="0123456789abcdef"[b&15];}return text;
}
static std::vector<uint8_t> bytes_of(const std::vector<uint16_t>& words) {
    std::vector<uint8_t> data;for(auto w:words) {data.push_back(uint8_t(w));data.push_back(uint8_t(w>>8));}return data;
}
static const NativeGlyphMap& test_glyphs() {
    static const NativeGlyphMap map=[] {
        NativeGlyphMap m;
        for(unsigned i=0;i<10;++i)m['0'+i]=uint16_t(0x40+i);
        for(unsigned i=0;i<26;++i) {m['A'+i]=uint16_t(0x4a+i);m['a'+i]=uint16_t(0x64+i);}
        const std::u32string marks=U"/\u2193\u2191\u2190\u2192+-,.!?\"\"'";
        for(size_t i=0;i<marks.size();++i)m[marks[i]]=uint16_t(0x7e + i);
        const std::u32string es=U"\u00e1\u00e9\u00ed\u00f3\u00fa\u00fc\u00f1\u00c1\u00c9\u00cd\u00d3\u00da\u00dc\u00d1\u00bf\u00a1";
        const std::u32string pt=U"\u00e0\u00e2\u00ea\u00f4\u00e3\u00f5\u00e7\u00c0\u00c2\u00ca\u00d4\u00c3\u00d5\u00c7";
        for(size_t i=0;i<es.size();++i)m[es[i]]=uint16_t(0xe0 + i);
        for(size_t i=0;i<pt.size();++i)m[pt[i]]=uint16_t(0xd0 + i);
        m[' ']=0x1ff;return m;
    }();
    return map;
}
// The catalogs keep every original message readable next to its digest. That is
// enough to rebuild the native records, so this check needs no disc: speaker
// lines appear at once (no 1000 flag) and weapon texts name only page one.
static std::vector<uint8_t> original_record(const NativeTextEntry& entry) {
    if(entry.original=="{glyph:38}")return bytes_of({0x8038});
    std::vector<uint32_t> text;std::string error;check(native_text_utf8(entry.original,text,error),error);
    for(unsigned variant=0;variant<8;++variant) {
        const uint16_t style=variant&1?0x800:0;
        const bool every_page=!(variant&2),typed=(variant&4)!=0;
        std::vector<uint16_t> words;bool speaker=true;
        for(auto c:text) {
            if(c=='\n') {words.back()|=0x5000;speaker=false;}
            else if(c=='\f') {words.back()=uint16_t((words.back()&~0x1000)|0x2000);speaker=every_page;}
            else words.push_back(uint16_t(test_glyphs().at(c)|style|(speaker && !typed?0:0x1000)));
        }
        words.back()=uint16_t((words.back()&~0x1000)|0xa000);
        if(hex_sha(bytes_of(words))==entry.source_sha256)return bytes_of(words);
    }
    throw std::runtime_error("original message does not match its digest: "+entry.id);
}
// What the game reads: 80022570/8002329C stock, 800EA104..800EA164 with a patch.
static std::vector<uint16_t> guest_message(const std::vector<uint8_t>& bank,unsigned id,bool compact) {
    std::vector<uint16_t> words;size_t at=u16(bank.data()+id*2);
    check(at%2==0,"even native message offset");
    do {
        check(at+1<bank.size()+(compact?1:0),"guest text read inside its bank");
        if(!compact) {words.push_back(u16(bank.data()+at));at+=2;continue;}
        size_t entry=bank[at];
        if(entry==255)entry=size_t(bank.at(at+1))+255;
        const size_t code=u16(bank.data())+entry*2-0x204;
        check(code+2<=bank.size(),"guest dictionary read inside its bank");
        words.push_back(u16(bank.data()+code));
        at+=bank[at]==255?2:1;
    } while(!(words.back()&0x8000));
    return words;
}
static std::string readable(const std::vector<uint16_t>& words,bool translated) {
    std::map<uint16_t,uint32_t> letters;for(const auto& g:test_glyphs())letters.emplace(g.second,g.first);
    std::string text;unsigned column=0,row=0;
    for(auto word:words) {
        const auto found=letters.find(word&0x1ff);check(found!=letters.end(),"message uses a known glyph");
        const uint32_t c=found->second;
        if(c<0x80)text+=char(c);
        else if(c<0x800) {text+=char(0xc0|(c>>6));text+=char(0x80|(c&63));}
        else {text+=char(0xe0|(c>>12));text+=char(0x80|((c>>6)&63));text+=char(0x80|(c&63));}
        if(translated)check(++column<=20 && row<3,"translated line fits the native box");
        if(word&0x6000) {text+=' ';column=0;row=word&0x2000?0:row+1;}
    }
    return text;
}
static std::string one_line(const std::string& text) {
    std::istringstream input(text);std::string word,result;
    while(input>>word)result+=(result.empty()?"":" ")+word;
    return result;
}
static std::string replaced(std::string text,const std::string& from,const std::string& to) {
    for(size_t at=0;(at=text.find(from,at))!=std::string::npos;at+=to.size())text.replace(at,from.size(),to);
    return text;
}
static bool fails_with(const std::string& reason,const std::function<void()>& run) {
    try {run();}catch(const std::exception& error) {
        if(std::string(error.what()).find(reason)!=std::string::npos)return true;
        throw;
    }
    return false;
}
static void compact_bank_limits() {
    CompactBank bank;bank.extension_at=640;bank.extension={1,2,3,4,5,6};
    for(unsigned i=0;i<40;++i)bank.records.push_back(bytes_of({uint16_t(0x1040+i),0x1064,0x1065,uint16_t(0xa040+i)}));
    bank.records.push_back(bank.records[3]);
    auto data=compact_message_bank(bank);
    check(std::equal(bank.extension.begin(),bank.extension.end(),data.begin()+640),"patch code keeps its offset");
    check(u16(data.data()+3*2)==u16(data.data()+40*2),"equal messages share one copy");
    bool behind=false;
    for(unsigned i=0;i<41;++i) {
        check(bytes_of(guest_message(data,i,true))==bank.records[i],"message around the patch code reads back");
        behind=behind || u16(data.data()+i*2)>=646;
    }
    check(behind,"messages that do not fit before the patch code follow it");
    CompactBank all;all.records.resize(1);
    for(unsigned i=0;i<257;++i) {const auto one=bytes_of({uint16_t(0x1000+i)});all.records[0].insert(all.records[0].end(),one.begin(),one.end());}
    all.records[0].push_back(0x38);all.records[0].push_back(0x80);
    data=compact_message_bank(all);
    check(bytes_of(guest_message(data,0,true))==all.records[0] && compact_messages(data).records==all.records,"all 258 dictionary entries usable");
    all.records.push_back(bytes_of({0x9234}));
    check(fails_with("Translation uses 259 different text codes",[&]{compact_message_bank(all);}),"a 259th text code is refused, not dropped");
    CompactBank blocked;blocked.extension_at=520;blocked.extension={9};blocked.records={bytes_of({0x1040,0x1041,0x1042,0x8043})};
    check(fails_with("First X4 message does not fit",[&]{compact_message_bank(blocked);}),"message 0 cannot move behind the patch code");
    CompactBank large;large.records={bytes_of(std::vector<uint16_t>(0xa000,0x1040))};large.records[0].back()|=0x80;
    check(fails_with("exceeds reserved capacity",[&]{compact_message_bank(large);}),"oversized bank refused");
    auto cut=data;cut.resize(cut.size()-4);
    check(fails_with("Unterminated compact",[&]{compact_messages(cut);}),"truncated compact bank refused");
}
static void translation_with_community(int argc,char** argv) {
    compact_bank_limits();
    const char* names[]={"ARC/PL00_U.ARC","ARC/PL01_U.ARC","ARC/PL02_U.ARC"};
    const char* plugins[]={"mmx4.community.zero-buster","mmx4.community.transparent-hud",
        "mmx4.community.hybrid-buster","mmx4.community.plasma-boss-filter"};
    const bool disc=argc==6;
    community_payload=load(argv[2]);
    auto recipes=Mmx4Community::recipes(community_payload.data(),community_payload.size());
    std::string error;
    if(disc)check(original.Open(argv[5]),"open original US disc");
    else recipes.erase(std::remove_if(recipes.begin(),recipes.end(),[](const auto& r){return r.type!=0x15;}),recipes.end());
    std::map<std::string,std::vector<uint8_t>> stock;
    for(unsigned l=0;l<2;++l) {
        language=l?"pt-br":"es";const auto bundled=load(argv[3+l]);
        NativeTextCatalog text;check(text.load({bundled.begin(),bundled.end()},language,error),error);
        std::array<std::vector<std::vector<uint8_t>>,2> records;
        for(unsigned c=0;c<2;++c)for(unsigned i=0;;++i) {
            char id[40];std::snprintf(id,sizeof id,"dialogue.%s.%03u",c?"zero":"x",i);
            const auto* entry=text.find(id);if(!entry)break;
            records[c].push_back(original_record(*entry));
        }
        check(records[0].size()==55 && records[1].size()==49,"complete message inventory");
        const auto* hybrid=text.find("dialogue.x.028.hybrid-buster");
        check(hybrid && original_record(*hybrid).size()==870 && hybrid->source_sha256==text.find("dialogue.x.029.hybrid-buster")->source_sha256,
            "both arm capsules have a Hybrid Buster translation");
        Mmx4Community::Archives players;
        replacements.clear();
        if(disc)for(unsigned i=0;i<3;++i) {
            players[i]=unpack(read_file(names[i]));
            check(messages(players[i].at(15).data)==records[i==1],"catalog originals equal the disc's messages");
        } else {
            // Only the message bank is real; the other members are placeholders.
            for(unsigned i=0;i<3;++i) {
                for(unsigned n=0;n<15;++n)players[i].push_back({0x100u+n,{uint8_t(i),uint8_t(n),1,2}});
                players[i].push_back({0x15,message_bank(records[i==1])});
                stock[names[i]]=pack(players[i]);
            }
            std::vector<uint8_t> font(32768);
            for(unsigned cell=0x40;cell<0x90;++cell)for(unsigned y=6;y<11;++y)for(unsigned x=5;x<10;++x)
                font[((cell/16*16+y)*256+cell%16*16+x)/2]=0x11;
            stock["ARC/LOAD_U.ARC"]=pack({{0x10001,font}});
        }
        auto prepare=[&](unsigned mask,const std::vector<uint8_t>& selected) {
            for(const auto& cb:resetters())cb.second();
            catalog=selected;community_mask=mask;options=0;replacements=stock;replacement_lbas.clear();
            next_lba=251793;next_guest=0x8f100000;appended=0;
            const auto patched=Mmx4Community::compose(players,recipes,mask);
            if(disc) {for(unsigned bit=0;bit<4;++bit)if(mask&(1u<<bit))activation().at(plugins[bit])();}
            else for(unsigned i=0;i<3;++i)replacements[names[i]]=pack(patched[i]);
            activation().at("mmx4.translation")();
            return patched;
        };
        for(unsigned mask=0;mask<16;++mask) {
            const auto patched=prepare(mask,bundled);
            std::array<size_t,3> sizes{};unsigned translated=0;
            std::array<std::vector<uint8_t>,3> banks;
            for(unsigned i=0;i<3;++i) {
                const auto actual=unpack(read_file(names[i]));
                check(actual.size()==patched[i].size(),"archive member count");
                for(size_t n=0;n<actual.size();++n)if(n!=15)
                    check(actual[n].type==patched[i][n].type && actual[n].data==patched[i][n].data,"patched graphics and code stay in place");
                const auto& before=patched[i][15].data;const auto& bank=banks[i]=actual[15].data;
                sizes[i]=bank.size();check(bank.size()%4==0 && bank.size()<=0xa000,"bank size and alignment");
                for(unsigned id=0;id<records[i==1].size();++id) {
                    char key[64];std::snprintf(key,sizeof key,"dialogue.%s.%03u",i==1?"zero":"x",id);
                    std::string name=key;
                    if(i!=1 && (mask&4) && (id==28 || id==29))name+=".hybrid-buster";
                    const auto* entry=text.find(name);
                    const auto words=guest_message(bank,id,mask!=0),source=guest_message(before,id,mask!=0);
                    check(hex_sha(bytes_of(source))==entry->source_sha256,"patched original is the catalog's source: "+name);
                    if(entry->translation.empty()) {check(words==source,"untranslated message unchanged");continue;}
                    check(one_line(readable(words,true))==one_line(entry->translation),"game reads the translated text: "+name);
                    check((words.front()&0x800)==(source.front()&0x800),"textbox position retained");++translated;
                }
                if(mask && !compact_messages(before).extension.empty()) {
                    const auto old=compact_messages(before);
                    check(std::equal(old.extension.begin(),old.extension.end(),bank.begin()+old.extension_at),"code behind the text keeps its address");
                    if(i==1)check(old.extension_at==8092 && old.extension.size()==3016,"Zero Buster code at its linked address");
                } else check(!(mask&1) || i!=1,"Zero Buster code present");
            }
            check(banks[0]==banks[2],"normal and Ultimate X share one bank");
            check(translated==54+48+54,"every readable message translated");
            std::cout<<"PASS: "<<language<<" + community mask "<<mask<<(disc?" (disc)":"")<<": 156 messages, banks";
            for(unsigned i=0;i<3;++i)std::cout<<' '<<patched[i][15].data.size()<<"->"<<sizes[i];
            std::cout<<'\n';
        }
        // Co-op swaps Zero Buster's bank in at a fixed address. With X first,
        // the data shared by both players has to load after its last byte.
        if(disc)for(unsigned mask:{0u,1u,3u,5u,14u,15u})for(bool translate:{false,true}) {
            std::array<Mmx4Community::Archives,2> mounted;
            for(unsigned on=0;on<2;++on) {
                coop=on!=0;
                if(translate)prepare(mask,bundled);
                else {
                    for(const auto& cb:resetters())cb.second();
                    community_mask=mask;replacements=stock;replacement_lbas.clear();next_lba=251793;
                    for(unsigned bit=0;bit<4;++bit)if(mask&(1u<<bit))activation().at(plugins[bit])();
                }
                for(unsigned i=0;i<3;++i)mounted[on][i]=unpack(read_file(names[i]));
            }
            coop=false;
            for(unsigned i=0;i<3;++i) {
                const auto& off=mounted[0][i];const auto& on=mounted[1][i];
                check(on.size()==off.size(),"co-op layout keeps every member");
                for(size_t n=0;n<on.size();++n)if(n!=15 || i==1 || !(mask&1))
                    check(on[n].type==off[n].type && on[n].data==off[n].data,"co-op layout changes only X's bank");
                if(i==1 || !(mask&1))continue;
                check(resident_size(off)<resident_size(mounted[0][1]),"X's own archive is too short");
                check(resident_size(on)==resident_size(mounted[1][1]),"X's archive ends where Zero's does");
                const auto& a=off[15].data;const auto& b=on[15].data;
                check(std::equal(a.begin(),a.end(),b.begin()) &&
                    std::all_of(b.begin()+a.size(),b.end(),[](uint8_t v){return !v;}),"X's messages only gain free room");
            }
            std::cout<<"PASS: "<<language<<(translate?"":" (off)")<<" co-op layout, community mask "<<mask<<'\n';
        }
        // An older edited catalog has no Hybrid Buster text: English stays.
        const std::string json(bundled.begin(),bundled.end());
        auto older=replaced(json,".hybrid-buster",".unused");
        auto patched=prepare(4,{older.begin(),older.end()});
        const auto bank=unpack(read_file(names[0])).at(15).data;
        check(guest_message(bank,28,true)==guest_message(patched[0][15].data,28,true),"missing Hybrid Buster entry keeps the patch text");
        auto stale=replaced(json,hybrid->source_sha256,std::string(64,'0'));
        check(fails_with("Stale source for dialogue.x.028.hybrid-buster",[&]{prepare(4,{stale.begin(),stale.end()});}),"stale Hybrid Buster entry refused");
    }
}

int main(int argc,char** argv) {
    try {
        if(argc==5 && !std::strcmp(argv[1],"--community")) {community_with_japanese(argv[2],argv[3],argv[4]);return 0;}
        if((argc==5 || argc==6) && !std::strcmp(argv[1],"--translation-community")) {translation_with_community(argc,argv);return 0;}
        std::vector<uint8_t> movie_fixture(11*2336);
        std::memcpy(movie_fixture.data(),"X4FMV001",8);put32(movie_fixture,8,10);put32(movie_fixture,12,2336);
        for(unsigned i=0;i<10;++i) {
            put32(movie_fixture,16+i*16,i+1);put32(movie_fixture,20+i*16,1);
            put32(movie_fixture,24+i*16,(i+1)*2336);
        }
        check(fmv_pack(movie_fixture.data(),movie_fixture.size())[9].offset==23360,"movie pack inventory");
        for(unsigned corruption:{8u,12u,16u,20u,24u,28u,2336u}) {
            auto bad_pack=movie_fixture;bad_pack[corruption]^=1;bool rejected=false;
            try{fmv_pack(bad_pack.data(),bad_pack.size());}catch(const std::exception&){rejected=true;}
            check(rejected,"malformed movie pack rejected before mounting");
        }
        bool trailing_rejected=false;
        movie_fixture.push_back(0);
        try{fmv_pack(movie_fixture.data(),movie_fixture.size());}catch(const std::exception&){trailing_rejected=true;}
        check(trailing_rejected,"trailing movie bytes rejected");
        if(argc==4 && !std::strcmp(argv[1],"--fan")) {
            check(original.Open(argv[2]),"open original US disc for movie-only qualification");
            exe=read_file("SLUS_005.61");
            std::copy(exe.begin()+2048,exe.end(),ram.begin()+0x10000);
            const auto stock_ram=ram;
            std::ifstream pack_file(argv[3],std::ios::binary);
            auto pack=std::make_shared<std::vector<uint8_t>>(std::istreambuf_iterator<char>(pack_file),std::istreambuf_iterator<char>());
            const auto extents=fmv_pack(pack->data(),pack->size());donor_bytes=pack;
            for(const char* selected:{"en","es"}) {
                const char* plugin="mmx4.japanese-fmvs";movie_subtitles=selected;
                for(const auto& pair:resetters())pair.second();
                ram=stock_ram;replacements.clear();next_lba=251793;appended=0;
                activation().at(plugin)();
                check(appended==10 && replacements.empty(),"only ten stream extents are mounted");
                check(ram==stock_ram,"no table publication before executable entry");
                entries().at(plugin)(nullptr,0x800dae8c);
                auto expected=stock_ram;uint32_t lba=251793;
                for(unsigned i=0;i<10;++i) {
                    const unsigned at=0xf149c+i*12;
                    put32(expected,at,lba);put32(expected,at+4,extents[i].sectors*2336);
                    put32(expected,at+8,u32(pack->data()+extents[i].offset));lba+=extents[i].sectors;
                }
                check(ram==expected,"movie-only changes preserve every other executable/script/font byte");
                // A simultaneous Japanese-media selection must not mount a
                // second movie campaign, preserving the native CD LBA limit.
                options=1;activation().at("mmx4.japanese-media")();
                check(appended==10,"one selected fan campaign mounts once; voices/title do not mount movies");
                bool duplicate_rejected=false;
                try{activation().at(plugin)();}catch(const std::exception&){duplicate_rejected=true;}
                check(duplicate_rejected,"second subtitle campaign refused");
            }
            std::cout<<"PASS: real fan movies, native LBA contract and script/font/gameplay isolation\n";return 0;
        }
        std::vector<Member> fixture{{9,{1,2,3}},{0x10001,std::vector<uint8_t>(32768,0)}};
        const auto built=pack(fixture);check(unpack(built)[0].data==fixture[0].data,"ARC round trip");
        std::vector<uint8_t> opaque_header(built.begin(),built.begin()+2048);opaque_header[2047]=0xa7;
        check(pack(fixture,opaque_header)[2047]==0xa7,"opaque original ARC header preserved");
        const std::vector<std::vector<uint8_t>> short_records{{0x4a,0,0x4c,0xa0},{0x4b,0xa0},{0x4c,0xa0}};
        const auto aligned_bank=message_bank(short_records);
        check(aligned_bank.size()%4==0 && messages(aligned_bank)==short_records,"edited native message banks retain word alignment");
        auto bad=built;bad[4]^=1;bool refused=false;
        try{unpack(bad);}catch(...){refused=true;}check(refused,"malformed ARC rejected");
        if(argc!=4 && argc!=5) {std::cout<<"PASS: language archive contracts\n";return 0;}
        if(argc==5)language=argv[4];
        check(original.Open(argv[1]),"open owner US disc");catalog_path=argv[3];
        std::ifstream input(catalog_path,std::ios::binary);catalog={std::istreambuf_iterator<char>(input),{}};
        std::string error;
        check(load_mod_media(argv[2],"psx-mode2",589683488,
            "829185314c9040d74f66c5babdb08a6fa58239d299afae11fd396f4c243874d7",donor_bytes,&error),error);
        ModMode2Disc donor(donor_bytes->data(),donor_bytes->size());
        std::vector<uint8_t> jp_load;check(donor.read("ARC/LOAD.ARC",jp_load),"verified donor font atlas");
        auto jp=unpack(jp_load);
        const auto us_load=unpack(read_file("ARC/LOAD_U.ARC"));
        auto original_us=us_load;
        const auto us_logo=member(original_us,0x10008),us_font=member(original_us,0x10001);
        auto us_title=unpack(read_file("ARC/ST0E_U0.ARC"));
        std::vector<uint8_t> jp_title_bytes;check(donor.read("ARC/ST0E_00.ARC",jp_title_bytes),"Japanese title scene");
        auto jp_title=unpack(jp_title_bytes);
        std::vector<uint8_t> jp_exe;check(donor.read("SLPS_009.02",jp_exe),"Japanese loading palette source");
        exe=read_file("SLUS_005.61");
        const std::array<std::string,3> names{"ARC/PL00_U.ARC","ARC/PL01_U.ARC","ARC/PL02_U.ARC"};
        std::array<std::vector<std::vector<uint8_t>>,3> source_records;
        for(unsigned i=0;i<3;++i) {auto arc=unpack(read_file(names[i]));source_records[i]=messages(member(arc,0x15));}
        for(options=0;options<16;++options) {
            for(const auto& r:resetters())r.second();
            replacements.clear();aperture.clear();appended=0;next_lba=original.GetSectorCount();next_guest=0x8f100000;
            std::fill(ram.begin(),ram.end(),0);std::copy(exe.begin()+0x800,exe.end(),ram.begin()+0x10000);
            if(options&1)activation().at("mmx4.japanese-fmvs")();
            if(options&6)activation().at("mmx4.japanese-media")();
            if(options&8)activation().at("mmx4.translation")();
            const auto not_entered=ram;
            for(const auto& cb:ticks())cb.second();
            check(ram==not_entered,"VBlank during a partially loaded EXE never publishes language tables");
            for(const auto& cb:entries())cb.second(nullptr,0x800dae8c);
            for(const auto& cb:ticks())cb.second();
            check(appended==((options&1)?11u:0u)+((options&2)?6u:0u),"independent FMV/voice selection");
            auto load=unpack(read_file("ARC/LOAD_U.ARC"));
            check(member(load,0x10008)==((options&4)?member(jp,0x10008):us_logo),"independent Rockman title artwork");
            auto title=unpack(read_file("ARC/ST0E_U0.ARC"));
            for(uint32_t type:{0x10002u,0xdu,0x10000u,0u,1u,0xbu})
                check(member(title,type)==member((options&4)?jp_title:us_title,type),"main title scene art and layout are independent");
            if(options&4) {
                for(unsigned i=0;i<16;++i)
                    check(psx_mod_read_word(0x800f16a0+i*4)==u32(jp_exe.data()+0xe2030+i*4),"Japanese loading texture has its matching wordmark and X4 palettes");
                check(psx_mod_read_word(0x800f21a0)==0x0c0b1312 && psx_mod_read_word(0x800f21a4)==0x09110700,
                    "native title spawns wordmark after X/4 so the full Rockman word stays visible");
                const auto frames=sprite_frames(member(title,0x12)),jp_frames=sprite_frames(member(jp_title,0x12));
                check(frames.size()==35,"US executable can access all 35 title frames");
                for(unsigned i=0;i<31;++i)if(i!=28)check(frames[i]==jp_frames[i],"Japanese title animation frame preserved");
                for(size_t q=0;q<frames[28].size();q+=4)
                    check(int(int8_t(frames[28][q+2]))==int(int8_t(jp_frames[28][q+2]))-42,"4 rotates around US native anchor");
                for(unsigned i=31;i<35;++i)check(frames[i].size()==4,"US-only frame is a bounded transparent quad");
                check(!replacements.count("ARC/MOJIPAT.ARC"),"common US menu/portrait sprite tables stay untouched");
            } else check(member(title,0x12)==member(us_title,0x12),"stock title sprite table untouched");
            check(member(title,0x20000)==member((options&2)?jp_title:us_title,0x20000),"title audio belongs to voices option");
            const auto& font=member(load,0x10001);
            check((font==us_font)==!(options&8),"only translation changes native font atlas");
            for(unsigned i=0;i<3;++i) {
                auto arc=unpack(read_file(names[i]));auto records=messages(member(arc,0x15));
                check(records.size()==source_records[i].size(),"stable native message IDs");
                check(records.back()==source_records[i].back(),"non-text sentinel preserved");
                check((records[0]==source_records[i][0])==!(options&8),"Spanish applies independently of Japanese media");
                if(options&8)for(size_t n=0;n+1<records.size();++n)
                    check((records[n].back()&0xa0)==0xa0,"translated native message terminator");
            }
            // Publication is idempotent and preserves unrelated executable data.
            const auto before=ram;for(const auto& cb:ticks())cb.second();check(ram==before,"idempotent language tables");
            std::cout<<"PASS: owner-disc combination "<<options<<" streams="<<appended<<" archives="<<replacements.size()<<'\n';
        }
        std::cout<<"PASS: all 16 "<<language<<" native asset combinations; actual guest playback remains a separate check\n";
        return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
