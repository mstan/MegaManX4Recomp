#pragma once
#include <cstdint>
#include <vector>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <algorithm>

namespace Mmx4Language {
inline uint32_t u32(const uint8_t* p) {
    return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;
}
inline void put32(std::vector<uint8_t>& v,size_t p,uint32_t w) {
    if(p>v.size() || v.size()-p<4)throw std::runtime_error("ARC write outside buffer");
    for(unsigned i=0;i<4;++i)v[p+i]=uint8_t(w>>(8*i));
}
struct Member {uint32_t type;std::vector<uint8_t> data;};
inline uint16_t u16(const uint8_t* p) {return uint16_t(p[0]|uint16_t(p[1])<<8);}
inline std::vector<std::vector<uint8_t>> sprite_frames(const std::vector<uint8_t>& data) {
    if(data.size()<4)throw std::runtime_error("Missing native sprite table");
    const unsigned count=u16(data.data()+2);
    if(!count || count*4>data.size())throw std::runtime_error("Invalid native sprite count");
    std::vector<std::vector<uint8_t>> frames;
    for(unsigned i=0;i<count;++i) {
        const unsigned size=u16(data.data()+i*4)*4,at=u16(data.data()+i*4+2)*4;
        if(at<count*4 || at>data.size() || size>data.size()-at)throw std::runtime_error("Native sprite outside table");
        frames.emplace_back(data.begin()+at,data.begin()+at+size);
    }
    return frames;
}
inline std::vector<uint8_t> sprite_table(const std::vector<std::vector<uint8_t>>& frames) {
    std::vector<uint8_t> data(frames.size()*4);
    for(size_t i=0;i<frames.size();++i) {
        if(frames[i].size()%4 || data.size()/4>65535 || frames[i].size()/4>65535)
            throw std::runtime_error("Native sprite table overflow");
        const unsigned count=unsigned(frames[i].size()/4),at=unsigned(data.size()/4);
        data[i*4]=uint8_t(count);data[i*4+1]=uint8_t(count>>8);
        data[i*4+2]=uint8_t(at);data[i*4+3]=uint8_t(at>>8);
        data.insert(data.end(),frames[i].begin(),frames[i].end());
    }
    return data;
}
inline std::vector<Member> unpack(const std::vector<uint8_t>& data) {
    if(data.size()<2048 || data.size()%2048 || u32(data.data()+4)!=data.size())
        throw std::runtime_error("Unexpected X4 ARC layout");
    const uint32_t count=u32(data.data());
    if(!count || count>255)throw std::runtime_error("Invalid X4 ARC member count");
    size_t at=2048;std::vector<Member> result;
    for(unsigned i=0;i<count;++i) {
        const uint32_t type=u32(data.data()+8+i*8),size=u32(data.data()+12+i*8);
        if(!size || at>data.size() || size>data.size()-at)throw std::runtime_error("X4 ARC member outside file");
        result.push_back({type,{data.begin()+at,data.begin()+at+size}});
        at=(at+size+2047)&~size_t(2047);
    }
    if(at!=data.size())throw std::runtime_error("X4 ARC has unclaimed data");
    return result;
}
inline std::vector<uint8_t> pack(const std::vector<Member>& members,const std::vector<uint8_t>& header={}) {
    if(members.empty() || members.size()>255)throw std::runtime_error("Invalid derived ARC");
    if(!header.empty() && header.size()!=2048)throw std::runtime_error("Invalid original ARC header");
    std::vector<uint8_t> data=header.empty()?std::vector<uint8_t>(2048):header;
    put32(data,0,uint32_t(members.size()));
    for(size_t i=0;i<members.size();++i) {
        const auto& m=members[i];
        if(m.data.empty() || m.data.size()>1024*1024 || data.size()>4*1024*1024)
            throw std::runtime_error("Derived X4 ARC exceeds bounds");
        put32(data,8+i*8,m.type);put32(data,12+i*8,uint32_t(m.data.size()));
        data.insert(data.end(),m.data.begin(),m.data.end());data.resize((data.size()+2047)&~size_t(2047));
    }
    put32(data,4,uint32_t(data.size()));return data;
}
// The game loads a player archive's resident members (types below 0x10000)
// back to back, word aligned. What it loads next starts after the last one.
inline size_t resident_size(const std::vector<Member>& members) {
    size_t size=0;
    for(const auto& m:members)if(m.type<0x10000)size+=(m.data.size()+3)&~size_t(3);
    return size;
}
// Zero Buster's code sits at one fixed address in Zero's message bank. Co-op
// swaps that bank in while Zero is player two, so with X as player one nothing
// shared may load there: X's bank grows until his archive is as long as Zero's.
inline bool reserve_zero_bank(std::vector<Member>& x,const std::vector<Member>& zero) {
    const size_t have=resident_size(x),want=resident_size(zero);
    if(have>=want)return false;
    if(x.back().type!=0x15 && (x.size()<2 || x[x.size()-2].type!=0x15))
        throw std::runtime_error("X4 player archive does not end with its messages");
    auto& messages=x.back().type==0x15?x.back().data:x[x.size()-2].data;
    messages.resize(((messages.size()+3)&~size_t(3))+want-have);
    return true;
}
inline std::vector<uint8_t>& member(std::vector<Member>& members,uint32_t type) {
    for(auto& m:members)if(m.type==type)return m.data;
    throw std::runtime_error("Missing X4 language asset member");
}
inline std::vector<std::vector<uint8_t>> messages(const std::vector<uint8_t>& data) {
    if(data.size()<2)throw std::runtime_error("Missing X4 message table");
    const uint32_t first=data[0]|uint32_t(data[1])<<8;
    if(!first || first%2 || first>data.size())throw std::runtime_error("Invalid X4 message table");
    std::vector<std::vector<uint8_t>> result;
    for(unsigned i=0;i<first/2;++i) {
        const uint32_t at=data[i*2]|uint32_t(data[i*2+1])<<8;
        if(at<first || at%2 || at>=data.size())throw std::runtime_error("Invalid X4 message offset");
        uint32_t end=at;
        do {
            if(end+2>data.size())throw std::runtime_error("Unterminated X4 message");
            end+=2;
        } while(!(data[end-1]&0x80));
        result.emplace_back(data.begin()+at,data.begin()+end);
    }
    return result;
}
inline std::vector<uint8_t> message_bank(const std::vector<std::vector<uint8_t>>& records) {
    std::vector<uint8_t> data(records.size()*2);
    for(size_t i=0;i<records.size();++i) {
        if(data.size()>65535)throw std::runtime_error("X4 message offset overflow");
        data[i*2]=uint8_t(data.size());data[i*2+1]=uint8_t(data.size()>>8);
        data.insert(data.end(),records[i].begin(),records[i].end());
    }
    // The guest loader advances its next RAM destination by this member size.
    // Retain word alignment even when edited UTF-16 glyph counts are odd.
    data.resize((data.size()+3)&~size_t(3));
    if(data.size()>0xa000)throw std::runtime_error("Translated X4 message bank exceeds reserved capacity");
    return data;
}
// flpstrike's community patches replace the native message reader, so with any
// of them on the bank holds one or two bytes per code instead of a halfword:
//   u16 offset[count]; u16 dictionary[258]; messages; optional extension
// The reader (800EA104) finds the dictionary 516 bytes before message 0. Byte
// FF selects dictionary entry 255+next. Zero Buster's extension is native code
// at a fixed address, so its offset inside the bank must never change.
constexpr size_t CompactDictionary=258;
struct CompactBank {
    std::vector<std::vector<uint8_t>> records; // native halfword messages
    size_t extension_at=0;
    std::vector<uint8_t> extension;
};
inline CompactBank compact_messages(const std::vector<uint8_t>& data) {
    if(data.size()<2)throw std::runtime_error("Missing compact X4 message table");
    const size_t first=u16(data.data());
    if(first<2+CompactDictionary*2 || first%2 || first>=data.size())
        throw std::runtime_error("Invalid compact X4 message table");
    const size_t dictionary=first-CompactDictionary*2;
    CompactBank bank;size_t last=first;
    for(size_t i=0;i<dictionary/2;++i) {
        size_t at=u16(data.data()+i*2);
        if(at<first)throw std::runtime_error("Invalid compact X4 message offset");
        std::vector<uint8_t> record;
        do {
            if(at>=data.size())throw std::runtime_error("Unterminated compact X4 message");
            size_t entry=data[at++];
            if(entry==255) {
                if(at>=data.size())throw std::runtime_error("Unterminated compact X4 message");
                entry+=data[at++];
            }
            if(entry>=CompactDictionary)throw std::runtime_error("Compact X4 text code outside its dictionary");
            const auto* code=data.data()+dictionary+entry*2;
            record.insert(record.end(),code,code+2);
        } while(!(record.back()&0x80));
        last=std::max(last,at);bank.records.push_back(std::move(record));
    }
    bank.extension_at=std::min((last+1)&~size_t(1),data.size());
    bank.extension.assign(data.begin()+bank.extension_at,data.end());
    // Only zeros is room kept free by reserve_zero_bank, not patch code.
    if(std::all_of(bank.extension.begin(),bank.extension.end(),[](uint8_t b){return !b;}))bank.extension.clear();
    return bank;
}
inline std::vector<uint8_t> compact_message_bank(const CompactBank& bank) {
    const auto& records=bank.records;
    std::map<uint16_t,size_t> uses;
    for(const auto& record:records) {
        if(record.size()<2 || record.size()%2)throw std::runtime_error("Invalid X4 message record");
        for(size_t p=0;p<record.size();p+=2)++uses[u16(record.data()+p)];
    }
    if(records.empty())throw std::runtime_error("Missing X4 message records");
    if(uses.size()>CompactDictionary)
        throw std::runtime_error("Translation uses "+std::to_string(uses.size())+
            " different text codes; the community patches' text reader holds "+std::to_string(CompactDictionary));
    std::vector<std::pair<uint16_t,size_t>> codes(uses.begin(),uses.end());
    // The first 255 entries take one byte, so the most used codes go first.
    std::stable_sort(codes.begin(),codes.end(),[](const auto& a,const auto& b){return a.second>b.second;});
    const size_t dictionary=records.size()*2;
    std::vector<uint8_t> data(dictionary+CompactDictionary*2);
    std::map<uint16_t,size_t> entries;
    for(size_t i=0;i<codes.size();++i) {
        data[dictionary+i*2]=uint8_t(codes[i].first);data[dictionary+i*2+1]=uint8_t(codes[i].first>>8);
        entries[codes[i].first]=i;
    }
    // Messages fill the space before the extension; the rest follow it.
    std::vector<uint8_t> tail;
    const size_t tail_at=(bank.extension_at+bank.extension.size()+1)&~size_t(1);
    std::map<std::vector<uint8_t>,size_t> placed; // equal messages share one copy
    for(size_t i=0;i<records.size();++i) {
        auto found=placed.find(records[i]);
        if(found==placed.end()) {
            std::vector<uint8_t> packed;
            for(size_t p=0;p<records[i].size();p+=2) {
                const size_t entry=entries.at(u16(records[i].data()+p));
                if(entry<255)packed.push_back(uint8_t(entry));
                else {packed.push_back(255);packed.push_back(uint8_t(entry-255));}
            }
            if(packed.size()%2)packed.push_back(0);
            const bool front=bank.extension.empty() || data.size()+packed.size()<=bank.extension_at;
            if(!i && !front)throw std::runtime_error("First X4 message does not fit before the community patch code");
            auto& target=front?data:tail;
            const size_t at=(front?0:tail_at)+target.size();
            if(at>65535)throw std::runtime_error("Compact X4 message offset overflow");
            target.insert(target.end(),packed.begin(),packed.end());
            found=placed.emplace(records[i],at).first;
        }
        data[i*2]=uint8_t(found->second);data[i*2+1]=uint8_t(found->second>>8);
    }
    if(!bank.extension.empty()) {
        data.resize(bank.extension_at);
        data.insert(data.end(),bank.extension.begin(),bank.extension.end());
        if(!tail.empty()) {data.resize(tail_at);data.insert(data.end(),tail.begin(),tail.end());}
    }
    data.resize((data.size()+3)&~size_t(3));
    if(data.size()>0xa000)throw std::runtime_error("Translated X4 message bank exceeds reserved capacity");
    return data;
}
} // namespace Mmx4Language
