// Full Light Armor for X. Native weapons and campaign progress remain owned by X4.
#include "mmx4_light_frames.h"
#include "mod_plugins.h"
#include "mod_runtime.h"
#include "mod_snapshot.h"
#include "texture_image_decode.h"
#include <array>
#include <algorithm>
#include <stdexcept>
extern "C" {
#include "cpu_state.h"
#include "gpu_render.h"
#include "mmx4_coop_assets.h"
}

namespace light {
constexpr char Plugin[] = "mmx4.light_armor";
constexpr uint32_t Player=0x801418C8, Shots=0x801406F8, Scratch=0x1F800000;
constexpr unsigned Base=0x2000, Variants=11, Arena=0x8000;
static_assert(Base+Count*Variants < 0x6000);
DecodedTextureImage image;
std::array<bool,Count*Variants> resident{};
uint32_t data=0, packets=0;

// A session-owned Expansion 1 block travels with RAM on rewind, load and
// rollback. X4 has one X, projected into the same addresses for either seat.
// No simulation time advances from a camera pass.
enum Offset : unsigned {
    Roll, Forward, Window, Armed, Casting, Pending, Release, Reserved,
    LastType, ArrivalAge, ImpactTime, ImpactType, ImpactX, ImpactY=14,
    MuzzleX=16, MuzzleY=18, Direction=20, WasMoving, Scene, Segment,
    LightBox=24, FireBox=28, Cursors=32, ShotStates=48
};
constexpr unsigned ShotStride=12;
constexpr unsigned Bytes=ShotStates+16*ShotStride;
auto byte=psx_mod_read_byte;
auto half=psx_mod_read_half;
auto word=psx_mod_read_word;
auto put=psx_mod_write_byte;
auto put16=psx_mod_write_half;
auto put32=psx_mod_write_word;
unsigned state(unsigned i) { return byte(data+i); }
void set(unsigned i,unsigned v) { put(data+i,uint8_t(v)); }
void countDown(unsigned i) { if(state(i)) set(i,state(i)-1); }
bool slot(uint32_t a) {return a>=Shots && a<Shots+16*0x9C && (a-Shots)%0x9C==0;}
uint32_t record(uint32_t shot) {return data+ShotStates+((shot-Shots)/0x9C)*ShotStride;}
bool xActive() {return data && byte(Player+2)==0;}
bool liveShot(uint32_t a) {
    return slot(a) && byte(a+1)==18 && byte(a) && byte(a+4)==1 &&
           (word(a+0x50)==data+LightBox || word(a+0x50)==data+FireBox);
}
bool special(uint32_t a) {return word(a+0x50)==data+FireBox;}
void resetMotion() {
    for(unsigned i=0;i<LightBox;++i)set(i,0);
    for(unsigned i=ShotStates;i<Bytes;i+=4)put32(data+i,0);
    set(Scene,byte(0x801721CC));set(Segment,byte(0x801721CD));
}
void equip(CPUState* cpu,uint32_t) {
    if(!xActive() || psx_mod_local_view_scope() || cpu->gpr[4]!=Player)return;
    // Enable boss-weapon charge only. No stock/plasma override, free ammo,
    // Nova Strike or hover. PLAY+47/48 still hold the real capsule inventory.
    put(Player+0xA7,4);
    put(Player+0xB8,0);
    if(byte(Player+5)==0 || state(Scene)!=byte(0x801721CC) ||
       state(Segment)!=byte(0x801721CD)) {
        unsigned age=state(ArrivalAge);
        if(state(WasMoving) || state(Scene)!=byte(0x801721CC) ||
           state(Segment)!=byte(0x801721CD)) {resetMotion();age=0;}
        set(ArrivalAge,std::min(age+1,255u));
    } else {set(WasMoving,1);set(ArrivalAge,0);}
}
void protection(CPUState* cpu,uint32_t) {
    // Reuse the retail body reduction at the hit, without enabling the
    // unrelated body weapon that also tests A7 bit 1 in the input loop.
    if(xActive() && cpu->gpr[16]==Player && !psx_mod_local_view_scope())
        cpu->gpr[2]|=2;
}
bool eligible() {
    unsigned action=byte(Player+5);
    return byte(Player+4)==1 && action>=2 && action<=5 &&
        ((byte(Player+0x70)|byte(Player+0x71)|byte(Player+0x89))&8) &&
        !byte(Player+0xC3) && !byte(Player+0xC5) && !byte(Player+0xD9) &&
        !byte(Player+0x93) && byte(Player+0x5C)>0 &&
        byte(Player+0x5C)==byte(0x801721C0+0x46);
}
void control(CPUState* cpu,uint32_t) {
    if(!xActive() || cpu->gpr[16]!=Player || psx_mod_local_view_scope())return;
    countDown(Casting);countDown(Release);countDown(Pending);countDown(ImpactTime);
    if(!state(Casting) && !state(Release) &&
       (!byte(Player+0x91) || byte(Player+0x96)==0))set(LastType,0);
    countDown(Window);set(Armed,0);
    if(!eligible() || state(Casting)) {
        set(Roll,0);set(Window,0);
        if(byte(Player+4)!=1 || byte(Player+5)==17 || byte(Player+0xC5)) {
            set(Casting,0);set(Pending,0);set(Release,0);
        }
        return;
    }
    if(!state(Window))set(Roll,0);
    // X4's remapped logical buttons, after the active seat's input projection.
    unsigned dir=half(Player+0x7C)&15, forward=(byte(Player+0x15)&64)?1:2;
    // Time each transition separately. Brief neutral gaps are common on
    // a D-pad, and Fire may land just after the player releases Forward.
    // A held diagonal or Forward must never renew the completed command.
    if(dir==8) {
        set(Roll,1);set(Forward,forward);set(Window,15);
    } else if(state(Roll)==1 && dir==(8|state(Forward))) {
        set(Roll,2);set(Window,15);
    } else if(state(Roll)==2 && dir==state(Forward)) {
        set(Roll,3);set(Window,9);
    } else if(dir && !(state(Roll)==2 && dir==(8|state(Forward))) &&
                     !(state(Roll)==3 && dir==state(Forward))) {
        set(Roll,0);
    }
    if(state(Roll)==3 && forward==state(Forward) && (half(Player+0x80)&16) && !byte(Player+0x92)) {
        set(Armed,1);set(Roll,0);
    }
}
void selectAttack(CPUState* cpu,uint32_t) {
    if(!xActive() || cpu->gpr[16]!=Player || psx_mod_local_view_scope())return;
    // After the native fire check but before its ammunition, concurrency
    // and action gates. The native shot still has to be admitted and born.
    if(state(Armed) && eligible() && byte(Player+0x96)==0 && !byte(Player+0x98)) {
        put(Player+0x96,18);set(Pending,8);set(Armed,0);
    }
}
void launch(CPUState* cpu,uint32_t) {
    uint32_t a=cpu->gpr[16];
    if(!xActive() || !slot(a) || byte(a+1)!=18 || psx_mod_local_view_scope())return;
    bool hadou=state(Pending)!=0;
    set(Pending,0);set(Casting,hadou?10:0);set(Release,12);
    set(LastType,hadou);set(Direction,byte(a+0x15)&64);
    put32(a+0x50,data+(hadou?FireBox:LightBox));
    uint32_t s=record(a);
    put32(s,0);put32(s+4,0);put32(s+8,0);
    if(hadou) {
        put16(a+10,half(Player+10)+(state(Direction)?33:-33));
        put16(a+14,half(Player+14)-4);
    }
    put16(data+MuzzleX,half(a+10));put16(data+MuzzleY,half(a+14));
    psx_mod_counter_add(hadou?"mmx4.light.hadouken":"mmx4.light.wave",1);
}
void travel(CPUState* cpu,uint32_t) {
    uint32_t a=cpu->gpr[16];
    if(xActive() && liveShot(a) && !psx_mod_local_view_scope())
        put(record(a),std::min(255,byte(record(a))+1));
}
// Each shot has a 64-bit set of enemy slots it has already damaged. Keep
// the native contact routine in charge of shields, terrain and immunity.
bool enemy(uint32_t target,unsigned& id) {
    if(target<0x8013BED0 || (target-0x8013BED0)%0x9C)return false;
    id=(target-0x8013BED0)/0x9C;
    return id<48;
}
void overlap(CPUState* cpu,uint32_t) {
    uint32_t a=cpu->gpr[16];unsigned id;
    if(!xActive() || !cpu->gpr[2] || !liveShot(a) || psx_mod_local_view_scope())return;
    if(byte(record(a)+1) || (enemy(cpu->gpr[17],id) &&
       (byte(record(a)+4+id/8)&(1u<<(id%8)))))cpu->gpr[2]=0;
}
void newEnemy(CPUState* cpu,uint32_t) {
    unsigned id;
    if(!data || psx_mod_local_view_scope() || !enemy(cpu->gpr[4],id))return;
    for(unsigned i=0;i<16;++i) {
        uint32_t p=data+ShotStates+i*ShotStride+4+id/8;
        put(p,byte(p)&~(1u<<(id%8)));
    }
}
void hit(CPUState* cpu,uint32_t) {
    uint32_t a=cpu->gpr[5];unsigned id;
    // Count admitted damage before co-op turns it into a fractional carry.
    if(!xActive() || !liveShot(a) || psx_mod_local_view_scope() || !cpu->gpr[2])return;
    if(enemy(cpu->gpr[4],id)) {
        uint32_t p=record(a)+4+id/8;
        put(p,byte(p)|(1u<<(id%8)));
    }
    bool hadou=special(a);
    if(hadou) {
        if(cpu->gpr[2]<128)cpu->gpr[2]=std::min(127u,cpu->gpr[2]*2);
        put(record(a)+1,1);put(a+0x98,1);
    }
    set(ImpactTime,10);set(ImpactType,hadou);
    put16(data+ImpactX,half(a+0x80));put16(data+ImpactY,half(a+0x82));
    psx_mod_counter_add(hadou?"mmx4.light.hadouken-hit":"mmx4.light.wave-hit",1);
}

// X4's graphic number is authoritative. The subanimation phase resets on
// every jump transition, while the arrival beam advances with phase zero.
int pose(unsigned a) {
    int g=byte(a+0x47), action=byte(a+5), phase=byte(a+0x45)&63;
    bool fire=byte(a+0x91)||byte(a+0x92);
    if(byte(a+4)==2)return Hurt+7;
    if(action==17)return Hurt+(g>=106 && g<=109?g-106:std::min(phase,6));
    if(byte(a+0xC5)==255)return Rider+std::min(phase,4);
    if(action==1)return Exit+4+(byte(a+6)?5:std::min(phase,4));
    if(action==24 || action==25)return byte(a+6)?Exit+std::min(phase,3):Idle;
    if(action==0) {
        if(g==126)return Arrival;
        if(g>=127 && g<=142) {
            // X4 pulses 130/131/130, then plays 132/134/133.
            constexpr int step[]={1,2,3,4,5,6,8,7,9,10,11,12,13,14,15,16};
            return Arrival+step[g-127];
        }
        return Idle;
    }
    if(action<=5) {
        if(state(Pending))return Hadouken+(state(Pending)>5?0:1);
        if(state(Casting))return Hadouken+(state(Casting)>3?2:3);
        if(state(LastType) && fire && !byte(a+0x92) && action==2)return Idle;
    }
    if(action==12 || action==13) {
        if(g>=1 && g<=4 && !byte(a+6))return (fire?RunFire:Run)+(g-1)/2;
        int i=byte(a+6)==2 ? 5+std::min(phase,3) :
              g>=67 && g<=76 ? (g-67)/2 : std::min(phase,1);
        return (fire?DashFire:Dash)+i;
    }
    if(action>=6 && action<=8) {
        int i=action==6?std::min(phase,3):action==7?4+std::min(phase,3):8+std::min(phase,2);
        return (fire?JumpFire:Jump)+i;
    }
    if(action==9 || action==10 || action==11) {
        int i=g>=55 && g<=66?(g-55)/2:std::min(phase,5);
        bool kick=action==10;
        return Wall+(fire?7:0)+(kick?4+std::min(phase,2):std::min(i,3));
    }
    if(action==14 || action==15 || action==16 || action==32) {
        if(action==32 || fire)return Ladder+12+(g==155);
        return Ladder+(action==14?9+std::min(phase,2):phase%9);
    }
    if(action>=3 && action<=5) {
        int i=(g>=1 && g<=32)?(g-1)/2:(action==4?2+phase%14:0);
        return (fire?RunFire:Run)+i;
    }
    if(action==18 || action==19 || action==21)return g>=1 && g<=32?Run+(g-1)/2:Idle;
    if(action==20)return Idle;
    if(action==22)return Crouch+(fire?2:0)+std::min(phase,1);
    if(action==23)return Jump+4+std::min(phase,3);
    // These casts keep the phase at zero. Follow X4's graphic changes
    // so the weapon leaves the raised cannon or the two extended hands.
    if(action==39 && byte(a+0x93)==4) // Rising Fire
        return g==231?Fire+6:Fire+5;
    if(action==38 && byte(a+0x93)==7) { // Double Cyclone
        if(g==97)return Special+3;
        if(g==81)return Special+4;
        return Special+5;
    }
    if(action>=33 && action<=39)return Special+std::min(phase,12);
    if(fire) {
        if(byte(a+0x96)==18 && !state(Release))return Fire+3+std::min(2,(15-std::min(15,int(byte(a+0x92))))/2);
        if(state(Release)>6 && !state(LastType))return Fire+6;
        return Fire+(byte(a+0x91)>1?std::min(2,phase):7);
    }
    if(byte(a+0x5C)<=6)return Idle+5+std::min(phase,5);
    return Idle+(g==115?3:std::min(phase,2));
}

// Palette rows are the same PL00 member and offsets consumed at 80036240.
// Keep the armor whites and gold trim. Only its blue suit changes weapon.
uint16_t suit[8][4]{};
// The pause portrait occupies four columns of 16px tiles, with an unrelated
// tile row between the top of the helmet and the rest. Preserve the outline
// and the lower-right cutout for the lives counter from X4's own tile mask.
uint16_t portrait[80][16]{};
constexpr uint16_t portraitColors[]={
    0,0x8C7E,0x831F,0x825F,0x8976,0xCEFF,0xD7BF,0xFBDE,
    0x88AC,0xE5C7,0xC4E2,0xA460,0xA508,0xD673,0x8C42,0xA082
};
// The sheet stops at the collar. Continue the shoulder and white chest
// plate down to the sloped edge of the 52 x 71 pause frame (4 bpp).
constexpr char chest[][53]={
    "AABBBBBBECD7777777DC88444448BCEEBBBBBBECDDDDDDDDBBAA",
    "AAABBBBBBECD7777777DDC884444488CEBBBBBBECDDDDDDBBAAA",
    "AAAABBBBBBECD77777777DDC88884448CEBBBBBECDDDDBBAAAAA",
    "AAAAABBBBBBECD777777777DDCC888848CEBBBBBECDDDBBAAAAA",
    "9AAAAABBBBBBECD77777777777DDDCC88CEBBBBBECDDBBAAAAAA",
    "99AAAAABBBBBBECD7777777777777DDDCCCEBBBBECDDBBAAAAAA",
    "999AAAAABBBBBBECD77777777777777DDDDCEBBBECDBBAAAAAAA",
    "9999AAAAABBBBBBECDD77777777777777DDDDCEBECCBBAAAAAAA",
    "99999AAAAABBBBBBECCDD77777777777777DDDCEEEBBAAAAAAAA",
    "999999AAAAABBBBBBEECCDDD777777777777DDDCBBAAAAAAAAAA",
    "9999999AAAAABBBBBBBEECCCDDD7777777777DDDCBAAAAAAAAAA",
    "99999999AAAAAABBBBBBBEEECCCDDD7777777DDDDCBAAAAAAAAA",
    "999999999AAAAAABBBBBBBBBEEECCCDD777777DDDDCBAAAAAAAA",
    "9999999999AAAAAAABBBBBBBBBBEECCDD77777DDDDCBAAAAAAAA",
    "99999999999AAAAAAAABBBBBBBBBBEECCD7777DDDDCBAAAAAAAA",
    "999999999999AAAAAAAAABBBBBBBBBBECCD777DDDDCBAAAAAAAA",
    "9999999999999AAAAAAAAAABBBBBBBBBECD777DDDDCBAAAAAAAA",
    "99999999999999AAAAAAAAAAABBBBBBBBECD77DDDDCBAAAAAAAA",
    "999999999999999AAAAAAAAAAAABBBBBBBECD7DDDDCBAAAAAAAA",
    "9999999999999999AAAAAAAAAAAAABBBBBBEC7DDDDCBAAAAAAAA",
};
void makePortrait(const Mmx4Asset& gfx) {
    // Mugshot 2 includes the full crest. Frame the head in a 65px crop,
    // mirror toward the weapons and sample both axes at the same 4:5 scale.
    const auto f=frames[Portrait+1];
    for(int y=0;y<80;++y)for(int x=0;x<64;++x) {
        unsigned off=(96+y+(y>=16?16:0))*128+x/2;
        int old=(gfx.data[off]>>((x&1)*4))&15;
        int color=old;
        if(old && x>=6 && x<58 && y>=6 && y<57) {
            int sx=f.w-1-11-((x-6)*5+2)/4;
            int sy=((y-6)*5+2)/4;
            auto p=image.rgba.data()+4*((f.y+sy)*image.width+f.x+sx);
            int best=100000;
            color=15;
            if(p[0]!=191 || p[1]!=191 || p[2]!=191)for(int i=1;i<15;++i) {
                int d=0;
                for(int k=0;k<3;++k) {
                    int delta=(p[k]>>3)-((portraitColors[i]>>(5*k))&31);
                    d+=delta*delta;
                }
                if(d<best) {best=d;color=i;}
            }
        } else if(old && y>=57 && y<77 && x>=6 && x<58 && (y<65 || x<44)) {
            // The isolated pixels to the right are unrelated menu glyphs.
            char c=chest[y-57][x-6];
            color=c>='A'?c-'A'+10:c-'0';
        }
        auto& tile=portrait[y][x/4];
        if(!(x&3))tile=0;
        tile|=color<<((x&3)*4);
    }
}
void menu(CPUState*,uint32_t) {
    if(!xActive() || byte(0x801721C1)!=2 || byte(0x801754A4)!=1 ||
       !psx_mod_texture_banks_supported())return;
    gr_vram_transfer_in(832,352,16,16,portrait[0]);
    gr_vram_transfer_in(832,384,16,64,portrait[16]);
    gr_vram_transfer_in(160,484,16,1,portraitColors);
}
void palettes() {
    uint32_t size=0;
    if(!psx_mod_read_disc_file("ARC/PL00_U.ARC",nullptr,0,&size) || size>0x400000)
        throw std::runtime_error("Unable to locate X's palette");
    std::vector<uint8_t> buf(size);
    Mmx4Asset color{},gfx{};
    if(!psx_mod_read_disc_file("ARC/PL00_U.ARC",buf.data(),size,&size) ||
       !mmx4_coop_arc_asset(buf.data(),size,0,&color) || color.type!=9 || color.size<0x400 ||
       !mmx4_coop_arc_asset(buf.data(),size,5,&gfx) || gfx.size!=0x8000)
        throw std::runtime_error("Invalid X palette");
    makePortrait(gfx);
    for(int w=0;w<8;++w)for(int i=0;i<4;++i) {
        auto p=color.data+0x60+w*128+2*(12+i);
        suit[w][i]=(p[0]|(p[1]<<8))&32767;
    }
}
int resolve(uint16_t id) {
    if(id<Base || id>=Base+resident.size() || !data || image.rgba.empty())return 0;
    unsigned n=id-Base,variant=n/Count;
    auto f=frames[n%Count];
    std::array<uint16_t,128*128> tile{};
    for(int y=0;y<f.h;++y)for(int x=0;x<f.w;++x) {
        auto p=image.rgba.data()+((f.y+y)*image.width+f.x+x)*4;
        unsigned rgb=(p[0]<<16)|(p[1]<<8)|p[2];
        if(!p[3] || rgb==0x00599D || rgb==0x00702A || rgb==0x00A74F || rgb==0x00A742)continue;
        uint16_t v=(p[0]>>3)|((p[1]>>3)<<5)|((p[2]>>3)<<10);
        if(variant>=1 && variant<=8) {
            // The folded-arm and tower windups use a second blue ramp.
            // Restrict it to those poses. 3880D8 is also a buster trail.
            bool windup=n%Count==Special || n%Count==Special+1 || n%Count==Special+3;
            int color=rgb==0x182888?3:rgb==0x2048C0?2:rgb==0x3878D8?1:rgb==0x4898E8?0:-1;
            if(windup) {
                if(rgb==0x2040A8 || rgb==0x3A42A7)color=3;
                if(rgb==0x3068C8)color=2;
                if(rgb==0x3880D8)color=1;
            }
            if(color>=0)v=suit[variant-1][color];
        }
        if(variant==10)v=0x7FFF;
        tile[y*128+x]=(v?v:1)|(variant==9?0x8000:0);
    }
    return resident[n]=psx_mod_define_texture_bank(id,128,128,tile.data())!=0;
}

struct Cursor {uint32_t tick, used;};
Cursor view[2];
struct Layer {
    unsigned buffer,layer;
    uint32_t tail;
    int dx=0,dy=0;
    bool mirror,flip;
    explicit Layer(unsigned a) {
        buffer=word(Scratch)&1;
        layer=byte(a+0x14);
        unsigned priority=byte(a+0x16);
        tail=0x8013BC40+128*buffer+32*(priority>>4)+4*(priority&15);
        mirror=!(byte(a+0x15)&64);flip=(byte(a+0x15)&32)!=0;
        if(layer<3) {
            unsigned camera=0x801419B0+layer*0x54;
            dx=int16_t(half(camera+10));dy=int16_t(half(camera+14));
        }
    }
    void draw(unsigned index,int px,int py,unsigned variant=0,uint32_t tint=0x808080,int tailLength=128) {
        if(index>=Count || variant>=Variants)return;
        auto f=frames[index];
        int x=px-dx-(mirror?f.w-f.originX:f.originX);
        int y=py-dy-(flip?f.h-f.originY:f.originY);
        // Grow the trailing pixels out of the muzzle without moving the core.
        const int trim=std::max(0,f.originX-tailLength);
        if(!mirror)x+=trim;
        int m=psx_mod_widescreen_x_margin();
        if(x+f.w < -m-128 || x>448+m || y+f.h < -128 || y>368)return;
        uint32_t previous=word(tail);
        if(!previous || (previous&0xFFFFFF)==0xFFFFFF)return;
        unsigned n=index+variant*Count,id=Base+n;
        if(!resident[n] && !resolve(id))throw std::runtime_error("Light Armor sprite unavailable");
        uint32_t cur=data+Cursors+8*buffer;
        bool local=psx_mod_local_view_scope();
        Cursor c=local?view[buffer]:Cursor{word(cur),word(cur+4)};
        uint32_t now=word(0x80141BD8);
        if(c.tick!=now)c={now,0};
        if(c.used>Arena-80)return;
        uint32_t ptr=packets+Arena*(buffer+(local?2:0))+c.used;
        c.used+=80;
        if(local)view[buffer]=c;
        else {put32(cur,c.tick);put32(cur+4,c.used);}
        // Two textured triangles appended to the native ordering bucket.
        // Bank identifiers occupy the unused high bytes of colors 1 and 2.
        uint32_t link=word(previous);
        for(int j=0;j<2;++j) {
            uint32_t at=ptr+j*40;
            put32(at,0x09000000|((j?link:ptr+40)&0xFFFFFF));
            for(int k=0;k<3;++k) {
                constexpr unsigned corners[]={0,1,2,2,1,3};
                unsigned v=corners[3*j+k],u=(v&1)*(f.w-trim),t=(v>>1)*f.h;
                uint32_t code=k==0?(variant==9?0x36:0x34):k==1?(id&255):id>>8;
                put32(at+4+12*k,tint|(code<<24));
                put32(at+8+12*k,uint16_t(x+u)|(uint32_t(uint16_t(y+t))<<16));
                put32(at+12+12*k,(mirror?f.w-u:u+trim)|((flip?f.h-t:t)<<8)|(k==1?0x01000000:0));
            }
            psx_mod_tag_world_primitive(at,layer<3);
        }
        put32(previous,(link&0xFF000000)|(ptr&0xFFFFFF));put32(tail,ptr+40);
    }
};

bool render(uint32_t a) {
    // The shared effect pool is rendered after projection has ended, even
    // for P2 X. Keep its timing and audio, suppress only the buster artwork.
    if(data && a>=0x8013E510 && a<0x8013F310 && (a-0x8013E510)%0x70==0 &&
       psx_mod_texture_banks_supported()) {
        if(byte(a+1)==2 && byte(a+2)==18 && (state(Pending) || state(Release) ||
           (xActive() && byte(Player+0x96)==18)))return true;
        if(byte(a+1)==3 && byte(a+2)==4 && state(ImpactTime) &&
           std::abs(int16_t(half(a+10)-half(data+ImpactX)))<8 &&
           std::abs(int16_t(half(a+14)-half(data+ImpactY)))<8)return true;
    }
    if(!xActive())return false;
    bool trail=a>=0x80141AB0 && a<0x80141BD0 && (a-0x80141AB0)%0x60==0;
    bool body=a==Player || a==0x80175D58;
    if(!body && !trail && !liveShot(a))return false;
    if(!psx_mod_texture_banks_supported())return false;
    Layer layer(a);
    int x=int16_t(half(a+10)),y=int16_t(half(a+14));
    if(trail) {
        layer.draw(Dash+2+(byte(a+0x45)%3),x,y,9,0x505050);return true;
    }
    if(!body) {
        unsigned age=byte(record(a));
        if(!byte(record(a)+1))
            layer.draw(special(a)?Fireball+age%7:Wave+age%8,x,y,0,0x808080,10+10*age);
        return true;
    }
    unsigned variant=byte(Player+0x93);
    if(variant>8)variant=0;
    if(half(a+0x42)&0x8000)variant=10;
    unsigned charge=variant==0?byte(Player+0x94):0,tick=word(0x80141BD8);
    uint32_t tint=charge && (tick&4)?(charge>=18?0xDD99FF:0xFFE8A0):0x808080;
    layer.draw(a==Player?pose(a):Idle,x,y,variant,tint);
    if(a==Player) {
        if(charge==9 || charge==18)
            layer.draw(Charge+(tick/2)%10,x,y,0,charge==18?0xFF80FF:0x808080);
        if(state(Release) && !state(LastType)) {
            layer.mirror=!state(Direction);
            layer.draw(Muzzle+(12-state(Release))/2,int16_t(half(data+MuzzleX)),int16_t(half(data+MuzzleY)));
        }
        if(state(ImpactTime)) {
            layer.draw((state(ImpactType)?Burst:Impact)+(10-state(ImpactTime))*4/10,
                       int16_t(half(data+ImpactX)),int16_t(half(data+ImpactY)));
        }
    }
    return true;
}
int draw(CPUState* cpu,uint32_t) {
    if(!render(cpu->gpr[4]))return 0;
    cpu->gpr[2]=0;return 1;
}
int suppress(CPUState* cpu,uint32_t) {
    if(!xActive() || cpu->gpr[4]!=Player || !psx_mod_texture_banks_supported())return 0;
    cpu->gpr[2]=0;return 1;
}
void reset() {
    image={};data=packets=0;resident.fill(false);view[0]=view[1]={};
}
void restore() {
    resident.fill(false);view[0]=view[1]={};
    if(!mod_runtime_snapshot_package_active("mmx4.coop"))psx_mod_set_texture_bank_resolver(resolve);
}
void activate() {
    const uint8_t* png=nullptr;uint64_t length=0;
    std::string error;
    if(!psx_mod_current_resource_bytes("sprites",&png,&length) ||
       !texture_image_decode(png,length,TEXTURE_IMAGE_DEFAULT_DECODED_BUDGET,image,error) ||
       image.width!=3207 || image.height!=2821)
        throw std::runtime_error("Cannot load Starblue3's Light Armor sprites. "+error);
    palettes();
    data=psx_mod_alloc_guest_memory(Bytes,16);
    packets=psx_mod_alloc_texture_packet_memory(4*Arena,16);
    if(!data || !packets)throw std::runtime_error("Light Armor memory unavailable");
    for(unsigned i=0;i<Bytes;i+=4)put32(data+i,0);
    // X4 contact boxes use signed leading/top offsets and unsigned extents.
    // Each contains the bright core and its previous position (10px step).
    put32(data+LightBox,0x2428EEED);  // +19..-21, height 36
    put32(data+FireBox,0x1622F5F4);   // +12..-22, height 22
    restore();
    psx_mod_counter_add("mmx4.light.activated",1);
}
} // namespace light

extern "C" int mmx4_light_bank(uint16_t id) {return light::resolve(id);}
extern "C" int mmx4_light_draw(uint32_t a) {return light::render(a);}
extern "C" uint32_t mmx4_light_digest(uint32_t hash) {
    // Include the command, charge and projectile histories in the co-op
    // digest. The packet allocator depends on the local camera arrangement.
    if(!light::data)return hash;
    for(unsigned i=0;i<light::Bytes;++i) {
        if(i>=light::Cursors && i<light::ShotStates)continue;
        hash=(hash^light::state(i))*16777619u;
    }
    return hash;
}

PSX_MOD_CONSTRUCTOR(mmx4_light_armor) {
    using namespace light;
    psx_mod_register_session_reset_plugin(Plugin,reset);
    psx_mod_register_activation_plugin(Plugin,activate);
    psx_mod_register_savestate_plugin(Plugin,restore);
    psx_mod_register_function_entry_plugin(Plugin,0x800312B4,equip);
    psx_mod_register_function_entry_plugin(Plugin,0x80023D90,menu);
    psx_mod_register_function_filter_plugin(Plugin,0x80024334,draw);
    psx_mod_register_function_filter_plugin(Plugin,0x800257BC,suppress);
    psx_mod_register_instruction_plugin(Plugin,0x80031390,0x0C00CE33,control);
    psx_mod_register_instruction_plugin(Plugin,0x8002DBC8,0x30420002,protection);
    psx_mod_register_instruction_plugin(Plugin,0x80037740,0x82040096,selectAttack);
    psx_mod_register_instruction_plugin(Plugin,0x800926F0,0x82050002,launch);
    psx_mod_register_instruction_plugin(Plugin,0x80092770,0x0C005772,travel);
    psx_mod_register_instruction_plugin(Plugin,0x8002DDD0,0x10400009,overlap);
    psx_mod_register_instruction_plugin(Plugin,0x8002ABA4,0xAC60FFDB,newEnemy);
    psx_mod_register_instruction_plugin(Plugin,0x8002DF04,0x00621823,hit);
}
