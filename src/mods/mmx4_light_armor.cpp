// Classic armors for X. Native weapons and campaign progress remain owned by X4.
#include "mmx4_light_frames.h"
#include "mmx4_giga_frames.h"
#include "mmx4_max_frames.h"
#include <cstring>
#include <iterator>
#include "mod_plugins.h"
#include "mod_runtime.h"
#include "mod_snapshot.h"
#include "texture_image_decode.h"
#include <array>
#include <cstdlib>
#include <type_traits>
#include <algorithm>
#include <stdexcept>
extern "C" {
#include "cpu_state.h"
#include "mmx4_coop_assets.h"
#include "mmx4_coop_internal.h"
}

namespace light {
enum class Set { Light, Giga, Max };
Set armor=Set::Light;
bool hyper=false;
bool isGiga() {return armor==Set::Giga;}
bool isMax() {return armor==Set::Max;}
const Frame* sheet=frames;
unsigned sheetCount=Count;
enum Attack : unsigned { Normal, Hadou, First, Second, CrossShot, SaberShot, RisingPunch, GigaCrush };
constexpr unsigned CrushCapacity=28, RingCount=12;
constexpr int RingScale=3;
constexpr int ringRadius(int frame) {return 12+frame*10;}
constexpr unsigned ComboDuration=180;
constexpr uint32_t Player=0x801418C8, Shots=0x801406F8, Scratch=0x1F800000;
constexpr unsigned Base=0x2000, Variants=35, Arena=0x8000;
DecodedTextureImage image;
std::array<bool,0x6000-Base> resident{};
uint32_t data=0, packets=0;

// A session-owned Expansion 1 block travels with RAM on rewind, load and
// rollback. X4 has one X, projected into the same addresses for either seat.
// No simulation time advances from a camera pass.
enum Offset : unsigned {
    Roll, Forward, Window, Armed, Casting, Pending, Release, Reserved,
    LastType, ArrivalAge, ImpactTime, ImpactType, ImpactX, ImpactY=14,
    MuzzleX=16, MuzzleY=18, Direction=20, WasMoving, Scene, Segment,
    LightBox=24, FireBox=28, Cursors=32,
    Stored=48, StoreTime, NextAttack, DashAge, UpTime, AirSpent, BarrierTime, Reserved2,
    Energy, ShowEnergy, Queued, CastDir, Volley, Reserved3, Healing,
    Boxes=64, ShotStates=96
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
           (word(a+0x50)==data+LightBox || word(a+0x50)==data+FireBox ||
            (word(a+0x50)>=data+Boxes && word(a+0x50)<data+ShotStates));
}
bool special(uint32_t a) {return word(a+0x50)==data+FireBox;}
unsigned kind(unsigned a) {return byte(record(a)+2);}
int sx(unsigned a) {return int16_t(half(a+10));}
int sy(unsigned a) {return int16_t(half(a+14));}
void velocity(unsigned a,int speed) {
    put32(a+0x20,(byte(a+0x15)&64?speed:-speed)*65536);
}
void clearCombo() {
    set(Stored,0);set(StoreTime,0);set(Queued,0);
}
bool enemy(uint32_t,unsigned&);
bool playable();
#include "mmx4_classic_weapons.h"
void resetMotion() {
    resetBankScene();
    for(unsigned i=Stored;i<Boxes;++i)set(i,0);
    if(isGiga())set(Energy,CrushCapacity);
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
// X4 tests the same boots bit for hover and for a dash. Grant only the
// dash check, after the native input, obstruction and once-per-jump gates.
void allowDash(CPUState* cpu,uint32_t) {
    if(xActive() && armor!=Set::Light && cpu->gpr[16]==Player && !psx_mod_local_view_scope())
        cpu->gpr[2]=8;
}
void afterAction(CPUState* cpu,uint32_t) {
    if(!xActive() || cpu->gpr[16]!=Player || psx_mod_local_view_scope())return;
    bankMotion();
    if(armor==Set::Light)return;
    unsigned action=byte(Player+5);
    if((action>=2 && action<=5) || action==8 || action==9 || action==15)set(AirSpent,0);
    if(action==13 && !state(DashAge)) {
        set(AirSpent,state(AirSpent)+1);
        if(isMax() && (half(Player+0x7C)&4)) {
            // Use X4's airborne state and its normal ceiling/terrain response.
            set(UpTime,32);put(Player+5,7);put(Player+6,0);
            put(Player+0x84,0);put32(Player+0x20,0);put32(Player+0x28,0);
            put32(Player+0x24,0x8000);put32(Player+0x2C,0x4200);
            psx_mod_counter_add("mmx4.max.up-dash",1);
        } else psx_mod_counter_add(isMax()?"mmx4.max.dash":"mmx4.giga.dash",1);
    }
    set(DashAge,action==13?std::min(255u,state(DashAge)+1):0);
}
void received(CPUState* cpu,uint32_t) {
    // X4 has already resolved the damage and applied the body part here.
    if(!xActive() || cpu->gpr[16]!=Player || psx_mod_local_view_scope())return;
    int hp=byte(Player+0x5C)&127,damage=hp-int(cpu->gpr[2]);
    if(damage<=0 || damage>=128 || !hp)return;
    // Only an enemy projectile can be absorbed. Contact with an enemy
    // that survives the bubble still runs X4's normal damage path.
    if(kit.bank==1 && kit.weapon==x1::Shield && cpu->gpr[17]>=0x8013F328 &&
       cpu->gpr[17]<0x801406A8 && x1::active(kit,x1::Bubble)) {
        cpu->gpr[2]=hp;
        return;
    }
    if(isMax()) {
        if(state(BarrierTime))cpu->gpr[2]=hp-std::max(1,damage-(hyper?2:1));
        set(BarrierTime,hyper?240:150);put16(data+Healing,0);
        psx_mod_counter_add("mmx4.max.barrier",1);
    } else if(isGiga() && cpu->gpr[17]>=0x8013F328 && cpu->gpr[17]<0x801406A8) {
        set(Energy,std::min(CrushCapacity,state(Energy)+byte(cpu->gpr[17]+0x60)));
        set(ShowEnergy,80);
    }
}
void protection(CPUState* cpu,uint32_t) {
    // Reuse the retail body reduction at the hit, without enabling the
    // unrelated body weapon that also tests A7 bit 1 in the input loop.
    if(xActive() && cpu->gpr[16]==Player && !psx_mod_local_view_scope())
        cpu->gpr[2]|=2;
}
bool eligible() {
    unsigned action=byte(Player+5);
    // The final diagonal of the uppercut can trigger X4's double-tap dash.
    return byte(Player+4)==1 && ((action>=2 && action<=5) || (isGiga() && action==12)) &&
        ((byte(Player+0x70)|byte(Player+0x71)|byte(Player+0x89))&8) &&
        !byte(Player+0xC3) && !byte(Player+0xC5) && !byte(Player+0xD9) &&
        !byte(Player+0x93) && byte(Player+0x5C)>0 &&
        byte(Player+0x5C)==byte(0x801721C0+0x46);
}
bool playable() {
    unsigned action=byte(Player+5);
    return byte(Player+4)==1 && ((action>=2 && action<=16) || action==22 || action==32)
        && !byte(Player+0xC3) && !byte(Player+0xC5) && !byte(Player+0xD9)
        && (byte(Player+0x5C)&127);
}
void classicControl() {
    unsigned action=byte(Player+5),dir=half(Player+0x7C)&15;
    unsigned press=half(Player+0x80),forward=(byte(Player+0x15)&64)?1:2;
    countDown(BarrierTime);countDown(ShowEnergy);countDown(StoreTime);countDown(Queued);
    if(!playable()) {
        clearCombo();set(UpTime,0);set(Roll,0);set(Casting,0);put16(data+Healing,0);
        set(Pending,0);set(Release,0);
        return;
    }
    // X4 probes the floor again between the projectile spawn and the
    // next action dispatch. Ignore that one ground flag on takeoff.
    if(action==7 && state(LastType)==RisingPunch && state(Casting)==33)
        put(Player+0x89,byte(Player+0x89)&~8);
    if(state(UpTime)) {
        if(action!=7 || (byte(Player+0x89)&4))set(UpTime,0);
        else {
            countDown(UpTime);
            unsigned left=state(UpTime);
            int speed=left>27?0x8000:left<9?0x10000+left*0x8000:0x50000;
            // The intro and other fixed-height rooms cannot follow a boost
            // above the playfield. Leave space for the raised hand within
            // the authored vertical bounds, independent of local views.
            constexpr uint32_t camera=0x801419B0;
            int top=int16_t(half(camera+0x2A));
            if(top==int16_t(half(camera+0x28))) {
                int room=sy(Player)-top-36;
                if(room<=0) {speed=0;set(UpTime,0);}
                else if(room<6)speed=std::min(speed,room*65536);
            }
            put32(Player+0x24,speed);
            put32(Player+0x20,0);
        }
    }
    if(hyper) {
        if(action==7 && state(AirSpent)==1 && !state(UpTime) && byte(Player+0x86)==3)
            put(Player+0x86,0);
        unsigned hp=byte(Player+0x5C),cap=byte(0x80172206);
        if(action==2 && !half(Player+0x7C) && !byte(Player+0x91) && hp && hp<cap && cap<=64) {
            put16(data+Healing,half(data+Healing)+1);
            if(half(data+Healing)>=308) {
                put(Player+0x5C,hp+1);put16(data+Healing,128);
                psx_mod_counter_add("mmx4.max.heal",1);
            }
        } else put16(data+Healing,0);
    }
    if(byte(Player+0x93)) {
        clearCombo();set(Roll,0);set(Pending,0);return;
    }
    if(!state(StoreTime))clearCombo();
    if(state(Stored) && (press&16))set(Queued,16);
    if(!isGiga())return;
    if(!state(Window))set(Roll,0);
    if(!eligible() || state(Casting))set(Roll,0);
    else if(dir==forward) {
        set(Roll,1);set(Forward,forward);set(Window,15);
    } else if(state(Roll)==1 && dir==8) {
        set(Roll,2);set(Window,15);
    } else if(state(Roll)==2 && dir==(8|state(Forward))) {
        set(Roll,3);set(Window,9);
    } else if(dir && dir!=8 && dir!=(8|state(Forward)))set(Roll,0);
    if(state(Roll)==3 && forward==state(Forward) && (press&16)) {
        set(Armed,RisingPunch);set(Roll,0);
    } else if((press&16) && dir==4 && action<=8 && state(Energy)==CrushCapacity)
        set(Armed,GigaCrush);
}
void control(CPUState* cpu,uint32_t) {
    if(!xActive() || cpu->gpr[16]!=Player || psx_mod_local_view_scope())return;
    countDown(Casting);countDown(Release);countDown(Pending);countDown(ImpactTime);
    if(!state(Casting) && !state(Release) &&
       (!byte(Player+0x91) || byte(Player+0x96)==0))set(LastType,0);
    countDown(Window);set(Armed,0);
    tickWeapons(cpu);
    if(armor!=Set::Light) {classicControl();return;}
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
    if(banks && kit.bank && kit.weapon) {put(Player+0x96,255);return;}
    // After the native fire check but before its ammunition, concurrency
    // and action gates. The native shot still has to be admitted and born.
    if(armor!=Set::Light) {
        if(!playable() || byte(Player+0x93) || state(Pending))return;
        unsigned attack=byte(Player+0x96),next=0;
        if(state(Casting)) {
            if(attack==0 || attack==9 || attack==18)put(Player+0x96,255);
            return;
        }
        if(state(Armed))next=state(Armed);
        else if(state(Queued) && state(Stored))next=state(Stored);
        else if(attack==18)next=First;
        if(next && byte(Player+0x98)<3) {
            set(NextAttack,next);set(Pending,15);set(Armed,0);
            put(Player+0x96,18);
        }
        return;
    }
    if(state(Armed) && eligible() && byte(Player+0x96)==0 && !byte(Player+0x98)) {
        put(Player+0x96,18);set(Pending,8);set(Armed,0);
    }
}
void launch(CPUState* cpu,uint32_t) {
    uint32_t a=cpu->gpr[16];
    if(!xActive() || !slot(a) || byte(a+1)!=18 || psx_mod_local_view_scope())return;
    if(armor!=Set::Light) {
        unsigned type=state(Pending)?state(NextAttack):First;
        uint32_t s=record(a);
        put32(s,0);put32(s+4,0);put32(s+8,0);
        put(s+2,type);
        bool right=(byte(a+0x15)&64)!=0;
        set(Direction,right?64:0);set(CastDir,state(Direction));
        set(Pending,0);set(Release,12);set(LastType,type);
        clearCombo();
        if(type==First) {
            set(Volley,state(Volley)+1);
            set(Stored,Second);set(StoreTime,ComboDuration);
            velocity(a,isMax()?4:10);
            psx_mod_counter_add(isMax()?"mmx4.max.first":"mmx4.giga.first",1);
        } else if(type==Second) {
            velocity(a,isMax()?12:10);
            if(isMax()){set(Stored,SaberShot);set(StoreTime,ComboDuration);}
            psx_mod_counter_add(isMax()?"mmx4.max.second":"mmx4.giga.second",1);
        } else if(type==SaberShot) {
            set(Casting,22);velocity(a,0);
            psx_mod_counter_add("mmx4.max.saber",1);
        } else if(type==RisingPunch) {
            set(Casting,34);velocity(a,0);
            put(Player+5,7);put(Player+6,0);put(Player+0x86,3);
            put(Player+0x84,0);put32(Player+0x28,0);
            put(Player+0x67,1);put(Player+0x8C,0);
            put32(Player+0x20,0);put32(Player+0x24,0x78000);put32(Player+0x2C,0x4200);
            psx_mod_counter_add("mmx4.giga.shoryuken",1);
        } else if(type==GigaCrush) {
            set(Casting,45);set(Energy,0);set(ShowEnergy,65);velocity(a,0);
            psx_mod_counter_add("mmx4.giga.crush",1);
        }
        put(s+3,state(Volley));
        put32(a+0x50,data+Boxes+4*type);
        if(type==GigaCrush || type==RisingPunch || type==SaberShot) {
            put16(a+10,sx(Player)+(type==GigaCrush?0:(right?20:-20)));
            put16(a+14,sy(Player)-(type==RisingPunch?22:4));
        }
        put16(data+MuzzleX,half(a+10));put16(data+MuzzleY,half(a+14));
        return;
    }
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
    if(!xActive() || !liveShot(a) || psx_mod_local_view_scope())return;
    uint32_t s=record(a);
    unsigned age=std::min(255,byte(s)+1);
    put(s,age);
    if(armor==Set::Light)return;
    unsigned type=kind(a);
    if(type==Second && isMax()) {
        // A second shot fired on another line remains an independent bolt.
        for(unsigned p=Shots;p<Shots+16*0x9C;p+=0x9C) {
            if(!liveShot(p) || kind(p)!=First || byte(record(p)+1) ||
               byte(record(p)+3)!=byte(s+3) || ((byte(p+0x15)^byte(a+0x15))&64) ||
               std::abs(sy(p)-sy(a))>15 || std::abs(sx(p)-sx(a))>18)continue;
            put(record(p)+1,1);put(p+0x98,1);
            put(s+2,CrossShot);put(s,0);velocity(a,0);
            put32(a+0x50,data+Boxes+4*CrossShot);
            // A merged shot cannot damage a target either component hit.
            for(unsigned j=4;j<12;++j)put(s+j,byte(s+j)|byte(record(p)+j));
            psx_mod_counter_add("mmx4.max.cross",1);
            break;
        }
    } else if(type==CrossShot && age==11)velocity(a,11);
    else if(type==SaberShot && age==9)velocity(a,10);
    if(type==RisingPunch || type==GigaCrush || (type==SaberShot && age<9)) {
        if(!state(Casting) || state(LastType)!=type ||
           (type==RisingPunch && (age>21 || byte(Player+5)!=7))) {
            put(s+1,1);put(a+0x98,1);return;
        }
        int dx=type==GigaCrush?0:type==RisingPunch?16:25;
        put16(a+10,sx(Player)+(state(CastDir)?dx:-dx));
        put16(a+14,sy(Player)-(type==RisingPunch?23:4));
    }
}
// Each shot has a 64-bit set of enemy slots it has already damaged. Keep
// the native contact routine in charge of shields, terrain and immunity.
bool enemy(uint32_t target,unsigned& id) {
    if(target<0x8013BED0 || (target-0x8013BED0)%0x9C)return false;
    id=(target-0x8013BED0)/0x9C;
    return id<48;
}
// X4 stores widths in one byte. Use the nearest point on the native
// hurtbox for a radial wave that can expand beyond that limit.
bool crushContact(uint32_t shot,uint32_t target,unsigned age) {
    if(age>=2*RingCount || byte(target+0x61))return false;
    uint32_t rect=word(target+0x54);
    if(!rect || !byte(rect+2) || !byte(rect+3))return false;
    int off=int8_t(byte(rect)),width=byte(rect+2);
    int left=sx(target)+((byte(target+0x15)&64)?-off-width:off);
    int top=sy(target)+int8_t(byte(rect+1));
    int x=std::clamp(sx(shot),left,left+width);
    int y=std::clamp(sy(shot),top,top+byte(rect+3));
    int64_t dx=x-sx(shot),dy=y-sy(shot);
    int radius=ringRadius(age/2)*RingScale;
    if(dx*dx+dy*dy>radius*radius)return false;
    put16(shot+0x80,x);put16(shot+0x82,y);
    return true;
}
void overlap(CPUState* cpu,uint32_t) {
    uint32_t a=cpu->gpr[16];unsigned id;
    if(carrier && a==carrier) {cpu->gpr[2]=1;return;}
    if(!xActive() || !liveShot(a) || psx_mod_local_view_scope())return;
    if(armor!=Set::Light) {
        unsigned type=kind(a),age=byte(record(a));
        if(type==GigaCrush)cpu->gpr[2]=crushContact(a,cpu->gpr[17],age);
        if((type==SaberShot && age<5) ||
           (type==CrossShot && age<8))cpu->gpr[2]=0;
    }
    if(!cpu->gpr[2])return;
    if(byte(record(a)+1) || (enemy(cpu->gpr[17],id) &&
       (byte(record(a)+4+id/8)&(1u<<(id%8)))))cpu->gpr[2]=0;
}
void newEnemy(CPUState* cpu,uint32_t) {
    unsigned id;
    if(!data || psx_mod_local_view_scope() || !enemy(cpu->gpr[4],id))return;
    if(banks) {kit.ice[id]=0;for(auto& row:kit.contacts)row[id]=0;}
    for(unsigned i=0;i<16;++i) {
        uint32_t p=data+ShotStates+i*ShotStride+4+id/8;
        put(p,byte(p)&~(1u<<(id%8)));
    }
}
void hit(CPUState* cpu,uint32_t) {
    uint32_t a=cpu->gpr[5];unsigned id;
    if(carrier && a==carrier) {bankDamage(cpu);return;}
    // Count admitted damage before co-op turns it into a fractional carry.
    if(!xActive() || !liveShot(a) || psx_mod_local_view_scope() || !cpu->gpr[2])return;
    if(enemy(cpu->gpr[4],id)) {
        uint32_t p=record(a)+4+id/8;
        put(p,byte(p)|(1u<<(id%8)));
    }
    if(armor!=Set::Light) {
        unsigned type=kind(a);
        // Scale the native weakness-table result before co-op's fractional carry.
        // Preserve no-damage entries and special reaction codes.
        unsigned damage=cpu->gpr[2];
        if(damage<128) {
            bool boss=mmx4_armor_target_is_boss(cpu->gpr[4]);
            if(type==CrossShot)damage*=2;
            if(type==RisingPunch)damage=boss?std::min(16u,8*damage):6*damage;
            if(type==SaberShot)damage=boss?std::min(16u,8*damage):(5*damage+2)/4;
            if(!boss && ((isGiga() && type==Second) || (isMax() && type==First)))
                damage=(5*damage+2)/4;
            if(type==GigaCrush)damage=boss?std::min(2u,damage):damage*2;
            cpu->gpr[2]=std::min(127u,damage);
        }
        set(ImpactTime,10);set(ImpactType,type);
        put16(data+ImpactX,half(a+0x80));put16(data+ImpactY,half(a+0x82));
        psx_mod_counter_add(isMax()?"mmx4.max.hit":"mmx4.giga.hit",1);
        return;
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
    if(a==Player && banks && kit.bank && kit.weapon && playable()) {
        fire=kit.firing || kit.timer;
        if(kit.standing && !fire && !kit.left && !kit.right && action<=8)return Idle;
        if(kit.timer && (kit.pose<Fire || kit.pose>Fire+2 || action==2))return kit.pose;
        if(kit.firing && action==2)return Fire+std::min(2,(13-kit.firing)/4);
    }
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
    // Charged Rising Fire has its own action. The graphic, not the
    // subanimation phase, distinguishes launch, ascent and recovery.
    if(action==40 && byte(a+0x93)==4) {
        switch(g) {
        case 81: return isGiga()?int(giga::Uppercut):Special+6;
        case 67: return isGiga()?giga::Uppercut+1:Crouch+1;
        case 100:return isGiga()?giga::Uppercut+3:Jump+1;
        case 101:return isGiga()?giga::Uppercut+5:int(sheetCount);
        case 102:return isGiga()?giga::Uppercut+6:Jump+3;
        default: return isGiga()?giga::Uppercut+7:Jump+4;
        }
    }
    if(a==Player && armor!=Set::Light) {
        if(state(Casting) && state(LastType)==RisingPunch)
            return giga::Uppercut+std::min(7u,2+(34-state(Casting))/4);
        if(state(Casting) && state(LastType)==GigaCrush)
            return giga::Crush+std::min(4u,(45-state(Casting))/9);
        if(state(Casting) && state(LastType)==SaberShot)
            return (action==6 || action==7?maxarmor::AirSaber:maxarmor::Saber)+(22-state(Casting))/2+1;
        if(state(UpTime))return maxarmor::UpDash+std::min(6u,(32-state(UpTime))/4);
        if(action==13 && state(DashAge)<=3 && !fire)
            return (isMax()?int(maxarmor::AirDash):int(giga::AirDash))+int(state(DashAge)/2);
        const bool airborne=action==6 || action==7;
        if(state(Pending) && state(NextAttack)==RisingPunch)
            return giga::Uppercut+(state(Pending)<12);
        if((action==2 || airborne || action==22) && !byte(Player+0x93)) {
            unsigned next=state(Pending)?state(NextAttack):state(LastType);
            if(state(Pending) && next==GigaCrush)return giga::Crush;
            if(state(Pending) && next==SaberShot)return airborne?maxarmor::AirSaber:maxarmor::Saber;
            if((state(Pending) || state(Release)) && (next==First || next==Second)) {
                int i=state(Pending)?std::min(3u,(15-state(Pending))/2):4+std::min(2u,(12-state(Release))/4);
                if(next==Second)i+=5;
                if(isMax())return (airborne?maxarmor::AirDouble:action==22?maxarmor::CrouchDouble:maxarmor::Double)+i;
                if(airborne || action==22) {
                    int j=std::max(0,i-(airborne && next==Second?2:1));
                    return (airborne?giga::AirDouble:giga::CrouchDouble)+j;
                }
                return giga::Double+i;
            }
        }
        if(isGiga() && action==39 && byte(a+0x93)==4 && g!=231)return giga::UpFire;
    }
    if(a==Player && armor==Set::Light && action<=5) {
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
void palettes() {
    uint32_t size=0;
    if(!psx_mod_read_disc_file("ARC/PL00_U.ARC",nullptr,0,&size) || size>0x400000)
        throw std::runtime_error("Unable to locate X's palette");
    std::vector<uint8_t> buf(size);
    Mmx4Asset color{};
    if(!psx_mod_read_disc_file("ARC/PL00_U.ARC",buf.data(),size,&size) ||
       !mmx4_coop_arc_asset(buf.data(),size,0,&color) || color.type!=9 || color.size<0x400)
        throw std::runtime_error("Invalid X palette");
    if(banks)menuFont(buf.data(),size);
    for(int w=0;w<8;++w)for(int i=0;i<4;++i) {
        auto p=color.data+0x60+w*128+2*(12+i);
        suit[w][i]=(p[0]|(p[1]<<8))&32767;
    }
}
// A small charge gauge and a mirrored expanding shock front for Giga Crush.
// Each quarter uses the same pixel scale and ordering as the sprite sheet.
Frame frameAt(unsigned index) {
    if(index<sheetCount)return sheet[index];
    if(!isGiga())return {0,0,40,66,20,37}; // Rising Fire, assembled in resolve()
    if(index<sheetCount+RingCount)return {0,0,128,128,0,0};
    return {0,0,32,5,16,36};
}
unsigned bankStride() {return sheetCount+(isGiga()?RingCount+CrushCapacity+1:1);}
void effectTile(unsigned index,uint16_t* tile) {
    if(index<RingCount) {
        int r=ringRadius(index);
        for(int y=0;y<128;++y)for(int x=0;x<128;++x) {
            int d=r*r-x*x-y*y;
            if(d>=-2*r && d<3*r)tile[y*128+x]=0x7fff;
            else if(d>=3*r && d<9*r)tile[y*128+x]=0x7fa8;
            else if(d>=9*r && d<20*r && ((x+y)&3)==0)tile[y*128+x]=0x7e62;
        }
    } else {
        unsigned fill=index-RingCount;
        for(unsigned y=0;y<5;++y)for(unsigned x=0;x<32;++x)
            tile[y*128+x]=(x==0 || x==31 || y==0 || y==4)?0x18a3:
                (x>=2 && x<2+fill)?(y==1?0x7fff:fill==CrushCapacity?0x1fdf:0x7f60):0x2926;
    }
}
int resolve(uint16_t id) {
    if(banks && id>=Base+Fx && fxValid(id-Base)) {
        std::array<uint16_t,128*128> tile{};
        weaponTile(id-Base,tile.data());
        return resident[id-Base]=psx_mod_define_texture_bank(id,128,128,tile.data())!=0;
    }
    if(id<Base || id>=Base+bankStride()*Variants || !data || image.rgba.empty())return 0;
    unsigned n=id-Base,variant=n/bankStride(),index=n%bankStride();
    auto f=frameAt(index);
    std::array<uint16_t,128*128> tile{};
    const bool uppercut=!isGiga() && index==sheetCount;
    const unsigned poseIndex=uppercut?Exit+3:index;
    if(isGiga() && index>=sheetCount)effectTile(index-sheetCount,tile.data());
    else for(int y=0;y<f.h;++y)for(int x=0;x<f.w;++x) {
        int u=f.x+x,row=f.y+y;
        if(uppercut) {
            // Light and Max have the raised fist in their victory poses.
            // Join it at the belt to the tucked legs of the jump, keeping
            // the trailing glove in front. Both sheets use the same grid.
            if(y<32 || (x>=25 && y<36)) {
                u=sheet[Exit+3].x+x;row=sheet[Exit+3].y+y;
            } else {
                if(x<9 || x>=9+sheet[Jump+3].w)continue;
                u=sheet[Jump+3].x+x-9;row=sheet[Jump+3].y+y-6;
            }
        }
        auto p=image.rgba.data()+(row*image.width+u)*4;
        unsigned rgb=(p[0]<<16)|(p[1]<<8)|p[2];
        if(!p[3] || rgb==(isMax()?0x1B5999u:0x00599Du) || rgb==0x00702A || rgb==0x00A74F || rgb==0x00A742)continue;
        unsigned pixel=(hyper && poseIndex<maxarmor::Muzzle)?maxarmor::gold(rgb):rgb;
        uint16_t v=((pixel>>19)&31)|((pixel>>6)&992)|((pixel<<7)&31744);
        if(variant>=11 && banks) {
            int color=isMax()?maxarmor::suitIndex(rgb,poseIndex):isGiga()?giga::suitIndex(rgb,poseIndex):
                rgb==0x182888?3:rgb==0x2048C0?2:rgb==0x3878D8?1:rgb==0x4898E8?0:-1;
            if(color>=0 && color<4) {
                unsigned c=definition(1+(variant-11)/8,1+(variant-11)%8).rgb;
                unsigned scale=std::array<unsigned,4>{255,200,145,90}[color];
                v=bgr((((c>>16)*scale/255)<<16)|((((c>>8)&255)*scale/255)<<8)|((c&255)*scale/255));
            }
        } else if(variant>=1 && variant<=8 && armor!=Set::Light) {
            int color=isMax()?maxarmor::suitIndex(rgb,poseIndex):giga::suitIndex(rgb,poseIndex);
            if(color>=0 && color<4)v=suit[variant-1][color];
        } else if(variant>=1 && variant<=8) {
            // The folded-arm and tower windups use a second blue ramp.
            // Restrict it to those poses. 3880D8 is also a buster trail.
            bool windup=poseIndex==Special || poseIndex==Special+1 || poseIndex==Special+3;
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
    bool hudIcon=false;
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
        bool extra=banks && fxValid(index);
        if(!extra && (index>=bankStride() || variant>=Variants))return;
        auto f=extra?fxFrame(index):frameAt(index);
        if(hudIcon)f.w=f.h=16; // Only the icon at the start of a menu label.
        int scale=isGiga() && index>=sheetCount && index<sheetCount+RingCount?RingScale:1;
        int x=px-dx-(mirror?f.w-f.originX:f.originX)*scale;
        int y=py-dy-(flip?f.h-f.originY:f.originY)*scale;
        // Grow the trailing pixels out of the muzzle without moving the core.
        const int trim=std::max(0,f.originX-tailLength);
        if(!mirror)x+=trim;
        int m=psx_mod_widescreen_x_margin();
        if(x+f.w*scale < -m-128 || x>448+m || y+f.h*scale < -128 || y>368)return;
        // HUD packets prepend to the same list as X4's 80025188 sprites.
        uint32_t previous=hudIcon?word(0x80142F80)+0x7C:word(tail);
        if(!previous || (previous&0xFFFFFF)==0xFFFFFF)return;
        unsigned n=extra?index:index+variant*bankStride(),id=Base+n;
        if(!resident[n] && !resolve(id))throw std::runtime_error("Classic armor sprite unavailable");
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
                int dx=hudIcon?u*3/4:u*scale,dy=hudIcon?t*3/4:t*scale;
                put32(at+8+12*k,uint16_t(x+dx)|(uint32_t(uint16_t(y+dy))<<16));
                put32(at+12+12*k,(mirror?f.w-u:u+trim)|((flip?f.h-t:t)<<8)|(k==1?0x01000000:0));
            }
            if(hudIcon)psx_mod_anchor_hud_primitive(at,-1);
            else psx_mod_tag_world_primitive(at,layer<3);
        }
        put32(previous,(link&0xFF000000)|(ptr&0xFFFFFF));
        if(!hudIcon)put32(tail,ptr+40);
    }
};

// X4 invokes 80024F5C only when X's own health HUD is visible, including
// the second player's projected pass. Keep the actual X4 inventory intact.
int bankHud(CPUState* cpu,uint32_t) {
    if(!banks || !kit.bank || !kit.weapon || cpu->gpr[4]!=Player ||
       !xActive() || !psx_mod_texture_banks_supported())return 0;
    int ammo=kit.energy[kit.bank-1][kit.weapon-1];
    int height=(ammo*48+Full-1)/Full;
    int shots=ammo/definition(kit.bank,kit.weapon).cost;

    // Same native fill, digits and gauge frame as the stock X weapon.
    // The fifth argument to 80025588 selects the weapon energy color.
    auto sp=cpu->gpr[29],saved=word(sp+16);
    auto a2=cpu->gpr[6],a3=cpu->gpr[7];
    cpu->gpr[6]=79-height;cpu->gpr[7]=79;put32(sp+16,0);
    mmx4_coop_call(cpu,0x80025588,36,41);
    cpu->gpr[6]=a2;cpu->gpr[7]=a3;put32(sp+16,saved);
    // Use four-pixel spacing for Bubble Splash's three-digit reserves.
    auto digit=[&](int slot,int n,int shift) {
        uint32_t first=word(Scratch+0x108);
        mmx4_coop_call(cpu,0x80025188,slot,0x3B+n);
        if(shift)for(uint32_t p=first,end=word(Scratch+0x108);p<end;p+=16)
            put16(p+8,half(p+8)+shift);
    };
    if(shots>=100)digit(3,shots/100,-2);
    digit(3,shots/10%10,shots>=100?2:0);
    digit(4,shots%10,shots>=100?1:0);

    Layer l(Player);l.hudIcon=true;l.mirror=l.flip=false;l.dx=l.dy=0;
    int x=0,y=0;
    if(mmx4_coop_projected())mmx4_coop_hud_offset(&x,&y);
    l.draw(Labels+16*(kit.bank-1)+2*(kit.weapon-1)+1,x+32,y+15);
    return mmx4_coop_finish(cpu,mmx4_coop_call(cpu,0x80025188,2,0x4E));
}

void bankMenuDraw(CPUState*,uint32_t) {
    if(!banks || !kit.bank || !xActive() || byte(Menu+5)>=5 || !psx_mod_texture_banks_supported())return;
    Layer l(Player);l.layer=3;l.dx=l.dy=0;l.mirror=l.flip=false;
    l.tail=0x8013BC40+128*l.buffer+0x14;
    // X4's menu builder (80017340) has already drawn the native slots,
    // frames and empty tracks. Edit only this view's packet pool before DMA.
    uint32_t start=0x801499C8+0xA000*l.buffer,end=word(Scratch+0x100);
    if(end<=start || end>start+0xA000)return;
    for(uint32_t p=start;p<end;p+=40) {
        int x=half(p+8),y=half(p+10);
        if(byte(p+7)==0x7D) {
            int clut=half(p+14);
            bool text=clut==0x7904 || clut==0x7905;
            // CLUT rows are spaced 64 palettes apart. Weapon icons
            // straddle rows 0x1E4 and 0x1E5 in both activation states.
            bool icon=clut==0x790E || clut==0x790F || (clut>=0x7940 && clut<=0x7945) ||
                      (clut>=0x7948 && clut<=0x794F);
            if(y>=52 && y<=128 && (text || icon))
                put(p+3,0); // skip the old sprite, retain its ordering link
            if(kit.weapon && byte(Menu+0x14)!=0) {
                if(y==32 && text)put16(p+14,0x7904);
                if(y==28 && clut==0x7946)put16(p+14,0x790C);
            }
        } else if(byte(p+7)==0x28 && (x==60 || x==188) && y>=51 && y<=123 && (y-51)%24==0) {
            int i=(y-51)/12+(x==188);
            int width=(kit.energy[kit.bank-1][i]*96+Full-1)/Full;
            if(!width)put(p+3,0);
            else {
                put16(p+12,x+width-1);
                put16(p+20,half(p+16)+width-1);
            }
        }
    }
    for(int i=0;i<8;i++) {
        bool lit=byte(Menu+0x14)==i+2?(word(0x80141BD8)&16)!=0:kit.weapon==i+1;
        l.draw(Labels+16*(kit.bank-1)+2*i+lit,36+128*(i&1),52+24*(i/2));
    }
}
// Draw once per world pass, even during a player blink or P2 projection.
void bankWorldDraw(CPUState*,uint32_t) {
    if(!banks || !kit.bank || !kit.weapon || !psx_mod_texture_banks_supported())return;
    Layer l(Player);
    l.tail=0x8013BC40+128*l.buffer+0x14;
    l.layer=0;l.dx=sx(0x801419B0);l.dy=sy(0x801419B0);
    for(auto& b:kit.shots)if(b.active && b.frame>=0 && b.frame<int(FxStride)) {
        l.mirror=b.flipX;l.flip=b.flipY;
        if(kit.bank==1) {
            if(b.kind==x1::Rocket) {
                l.draw(Fx+x1::Exhaust+(b.age/2)%3,b.X()-(b.flipX?-15:15),b.Y());
            } else if(b.kind==x1::Wind) {
                for(int i=-b.rx+12;i<=b.rx-12;i+=16)
                    l.draw(Fx+x1::Gust+((b.age/3+(i+b.rx)/16)%3),b.X()+i,b.Y());
                continue;
            } else if(b.kind==x1::Column) {
                int count=std::max(1,(b.ry+26)/27);
                for(int j=0;j<count;++j) {
                    int frame=x1::Funnel+((b.age/4+j)%4);
                    l.draw(Fx+frame,b.X(),b.Y()+(2*j-count+1)*27);
                }
                continue;
            } else if(b.kind==x1::Curtain) {
                int halfHeight=x1::frames[b.frame].h/2;
                l.draw(Fx+b.frame,b.X(),b.Y()-halfHeight);
                l.flip=true;
                l.draw(Fx+b.frame,b.X(),b.Y()+halfHeight);
                continue;
            }
        } else if(kit.bank==2 && b.kind==x2::Chain) {
            x2::drawChain(b,[&](int frame,int x,int y){l.draw(Fx2+frame,x,y);});
        } else if(kit.bank==2 && b.kind==x2::Slicer && b.frame==x2::Blade) {
            // The three values of each crescent are trail intensities.
            // Rotate both halves together through broad and edge-on views.
            for(int age=2;age>=0;--age) {
                int pos=age==1?b.c:b.e;
                if(age && !pos)continue;
                int x=age?int16_t(pos):b.X(),y=age?int16_t(unsigned(pos)>>16):b.Y();
                int phase=((b.age-2*age)/2)&3;
                int base=(phase&1?x2::Edge:x2::Blade)+age;
                int gap=phase&1?1:6;
                l.mirror=bool(b.flipX)^bool(phase&2);l.flip=false;
                l.draw(Fx2+base,x,y-gap);
                l.draw(Fx2+base+3,x,y+gap);
            }
            continue;
        } else if(kit.bank==3 && b.kind==x3::Node && b.age>8) {
            l.draw(Fx3+x3::Zap+(b.age/3)%3,b.X(),b.Y());
        } else if(kit.bank==3 && b.kind==x3::Discharge) {
            if(b.age<=18) {
                int x=b.X()-b.a*b.rx,y=b.Y()-(b.a?1:-1)*b.b*b.ry;
                l.draw(Fx3+x3::Zap+(b.age/3)%3,x,y);
                l.draw(Fx3+x3::Ball+(b.age/2)%4,x,y);
            }
            if(b.a || b.ry<48) {
                l.draw(Fx3+b.frame,b.X(),b.Y());
                continue;
            }
            l.draw(Fx3+b.frame,b.X(),b.Y()+b.b*23);
            l.mirror=true;
            l.draw(Fx3+b.frame,b.X(),b.Y()-b.b*23);
            continue;
        }
        l.draw(Fx+FxStride*(kit.bank-1)+b.frame,b.X(),b.Y());
    }
}
void renderClassicShot(Layer& layer,unsigned a,int x,int y,unsigned age) {
    unsigned effect=0;
    switch(kind(a)) {
    case First: effect=(isMax()?int(maxarmor::Wave):int(giga::Wave))+age%4;break;
    case Second: effect=isMax()?maxarmor::Wave2+age%4:giga::Wave2+age%8;break;
    case CrossShot: effect=age<11?maxarmor::Fusion+age:maxarmor::Cross+age%4;break;
    case SaberShot:
        if(age<8)return;
        effect=maxarmor::SaberWave+std::min(5u,age-8);break;
    default:return;
    }
    layer.draw(effect,x,y,0,0x808080,kind(a)==CrossShot?128:14+10*age);
}
void renderClassicBody(Layer& layer,int p,int x,int y,unsigned tick,unsigned charge) {
    if(isGiga()) {
        // X4 already attaches its own flames to charged Rising Fire.
        if(state(Casting) && state(LastType)==RisingPunch &&
           p>=giga::Uppercut+2 && p<=giga::Uppercut+5)
            layer.draw(giga::Flame+p-giga::Uppercut-2+(p==giga::Uppercut+5?tick%5:0),x,y);
        if(state(ShowEnergy) || (half(Player+0x7C)&4))
            layer.draw(sheetCount+RingCount+state(Energy),x,y);
        if(state(Casting) && state(LastType)==GigaCrush) {
            Layer ring=layer;
            unsigned age=45-state(Casting);
            for(int i=0;i<4;++i) {
                ring.mirror=i&1;ring.flip=i&2;
                for(int t:{0,6,12})if(int(age)>=t && int(age)<t+2*int(RingCount))
                    ring.draw(sheetCount+(age-t)/2,x,y-4);
            }
        }
        if((charge==9 || charge==18 || state(Stored)) && (tick&3)<2)
            layer.draw(giga::Charge+(state(Stored)?2:charge==18?1:0),x,y,9);
    } else {
        int i=p-maxarmor::Saber,j=p-maxarmor::AirSaber;
        if(i>=1 && i<=9)layer.draw(maxarmor::Blade+i,x,y);
        if(j>=3 && j<=7)layer.draw(maxarmor::AirBlade+j,x,y);
        if(state(BarrierTime) && (state(BarrierTime)>24 || (tick&2)))
            layer.draw((hyper?maxarmor::HyperBarrier:maxarmor::Barrier)+(tick/4)%4,x,y,9,0x404040);
    }
    if(state(Release) && (state(LastType)==First || state(LastType)==Second)) {
        bool second=state(LastType)==Second;
        unsigned first=isMax()?int(second?maxarmor::Muzzle2:maxarmor::Muzzle):
                               int(second?giga::Muzzle2:giga::Muzzle);
        layer.mirror=!state(Direction);
        layer.draw(first+(12-state(Release))/(isMax()?2:3),
                   int16_t(half(data+MuzzleX)),int16_t(half(data+MuzzleY)));
    }
    if(state(ImpactTime)) {
        unsigned type=state(ImpactType);
        int effect=isMax()?int(type==CrossShot?maxarmor::CrossImpact:
                               type==SaberShot?maxarmor::SaberImpact:maxarmor::Impact):
                           int(type==Second?giga::Impact2:giga::Impact);
        layer.draw(effect+(10-state(ImpactTime))*4/10,
                   int16_t(half(data+ImpactX)),int16_t(half(data+ImpactY)));
    }
}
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
        if(byte(record(a)+1))return true;
        if(armor!=Set::Light)renderClassicShot(layer,a,x,y,age);
        else layer.draw(special(a)?Fireball+age%7:Wave+age%8,x,y,0,0x808080,10+10*age);
        return true;
    }
    unsigned variant=byte(Player+0x93);
    if(variant>8)variant=0;
    if(banks && kit.bank && kit.weapon)variant=11+(kit.bank-1)*8+kit.weapon-1;
    if(half(a+0x42)&0x8000)variant=10;
    unsigned charge=variant==0?byte(Player+0x94):0,tick=word(0x80141BD8);
    uint32_t tint=charge && (tick&4)?(charge>=18?0xDD99FF:0xFFE8A0):0x808080;
    if(a==Player && kit.bank && kit.weapon && kit.charge>=25 && (tick&4))
        tint=kit.charge>=90?0xFF99FF:0xFFE8A0;
    // The charged Soul Body double is a second X actor with its own
    // graphic, phase, firing timers and facing. Only X owns armor effects.
    if(a==Player && kit.bank==1 && kit.weapon==x1::Sting && x1::active(kit,x1::Cloak)) {
        constexpr unsigned colors[]={0xA0FFA0,0xFFFF80,0xFF90FF,0x9090FF,0x80C0FF};
        tint=colors[(tick/3)%std::size(colors)];
        if(tick&2)variant=10;
    }
    int index=pose(a);
    if(a==Player && state(Stored) && !variant && (tick&4))
        tint=state(Stored)==Second?0xFFB0FF:0xA0FF99;
    if(a==Player && state(Casting) && state(LastType)==RisingPunch)layer.mirror=!state(CastDir);
    layer.draw(index,x,y,variant,tint);
    if(a==Player && kit.bank && kit.weapon && kit.charge>=25) {
        Layer aura=layer;
        aura.mirror=(tick&4)!=0;aura.flip=(tick&8)!=0;
        aura.draw(Fx2+x2::Aura+(kit.charge>=90?2:0),x,y-3);
    }
    if(a==Player && armor!=Set::Light)renderClassicBody(layer,index,x,y,tick,charge);
    else if(a==Player) {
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
    banks=false;kit={};carrier=0;for(auto& art:extra)art={};
    image={};data=packets=0;resident.fill(false);view[0]=view[1]={};
}
void restore() {
    resident.fill(false);view[0]=view[1]={};
    if(!mod_runtime_snapshot_package_active("mmx4.coop"))psx_mod_set_texture_bank_resolver(resolve);
}
constexpr unsigned box(int left,int top,unsigned width,unsigned height) {
    return uint8_t(left) | (uint32_t(uint8_t(top))<<8) | (width<<16) | (height<<24);
}
template<Set selected> void activate() {
    if(data)throw std::runtime_error("Choose one classic armor for X.");
    armor=selected;
    char option[16]{};
    hyper=isMax() && psx_mod_current_option_value("hyper_chip",option,sizeof option) &&
          !std::strcmp(option,"true");
    sheet=isMax()?maxarmor::frames:isGiga()?giga::frames:frames;
    sheetCount=isMax()?int(maxarmor::Count):isGiga()?int(giga::Count):int(Count);
    if(bankStride()*Variants>Fx)throw std::runtime_error("Classic armor sprite bank overflow");
    const uint8_t* png=nullptr;uint64_t length=0;
    std::string error;
    if(!psx_mod_current_resource_bytes("sprites",&png,&length) ||
       !texture_image_decode(png,length,TEXTURE_IMAGE_DEFAULT_DECODED_BUDGET,image,error) ||
       image.width!=(isMax()?4277:3207) || image.height!=(isMax()?3914:isGiga()?3202:2821))
        throw std::runtime_error("Cannot load Starblue3's armor sprites. "+error);
    for(unsigned i=0;i<sheetCount;++i) {
        Frame f=sheet[i];
        if(f.x<0 || f.y<0 || f.w<1 || f.h<1 || f.w>128 || f.h>128 ||
           unsigned(f.x+f.w)>image.width || unsigned(f.y+f.h)>image.height)
            throw std::runtime_error("Invalid armor frame "+std::to_string(i));
    }
    initBanks();
    palettes();
    data=psx_mod_alloc_guest_memory(Bytes,16);
    packets=psx_mod_alloc_texture_packet_memory(4*Arena,16);
    if(!data || !packets)throw std::runtime_error("Classic armor memory unavailable");
    for(unsigned i=0;i<Bytes;i+=4)put32(data+i,0);
    // X4 contact boxes use signed leading/top offsets and unsigned extents.
    // Each contains the bright core and its previous position (10px step).
    put32(data+LightBox,0x2428EEED);  // +19..-21, height 36
    put32(data+FireBox,0x1622F5F4);   // +12..-22, height 22
    put32(data+Boxes+4*First,isMax()?box(-10,-8,24,16):box(-15,-19,40,38));
    put32(data+Boxes+4*Second,isMax()?box(-11,-11,34,22):box(-25,-22,60,44));
    put32(data+Boxes+4*CrossShot,box(-15,-17,41,34));
    put32(data+Boxes+4*SaberShot,box(-11,-19,32,38));
    put32(data+Boxes+4*RisingPunch,box(-17,-22,34,50));
    put32(data+Boxes+4*GigaCrush,box(-124,-116,248,232));
    if(isGiga())set(Energy,CrushCapacity);
    restore();
    psx_mod_counter_add(isGiga()?"mmx4.giga.activated":isMax()?"mmx4.max.activated":"mmx4.light.activated",1);
    if(hyper)psx_mod_counter_add("mmx4.max.hyper",1);
}
} // namespace light

extern "C" int mmx4_light_bank(uint16_t id) {return light::resolve(id);}
extern "C" int mmx4_light_draw(uint32_t a) {return light::render(a);}
extern "C" uint32_t mmx4_light_digest(uint32_t hash) {
    // Include the command, charge and projectile histories in the co-op
    // digest. The packet allocator depends on the local camera arrangement.
    if(!light::data)return hash;
    if(light::banks) {
        std::array<uint8_t,sizeof(light::kit)> bytes;
        light::writeKit(bytes.data(),bytes.size());
        for(auto b:bytes)hash=(hash^b)*16777619u;
    }
    for(unsigned i=0;i<light::Bytes;++i) {
        if(i>=light::Cursors && i<light::Stored)continue;
        hash=(hash^light::state(i))*16777619u;
    }
    return hash;
}

template<light::Set selected> static void registerArmor(const char* plugin) {
    using namespace light;
    psx_mod_register_session_reset_plugin(plugin,reset);
    psx_mod_register_activation_plugin(plugin,activate<selected>);
    psx_mod_register_savestate_plugin(plugin,restore);
    psx_mod_register_function_entry_plugin(plugin,0x800312B4,equip);
    psx_mod_register_function_filter_plugin(plugin,0x80024334,draw);
    psx_mod_register_function_filter_plugin(plugin,0x800257BC,suppress);
    static const PSXModSnapshotProvider provider={1,kitSize,writeKit,validKit,readKit,nullptr};
    psx_mod_register_snapshot_provider(selected==Set::Light?"mmx4.light-armor":
        selected==Set::Giga?"mmx4.giga-armor":"mmx4.max-armor",&provider);
    psx_mod_register_function_filter_plugin(plugin,0x80024F5C,bankHud);
    psx_mod_register_instruction_plugin(plugin,0x80030128,0x3C028016,menuInput);
    psx_mod_register_instruction_plugin(plugin,0x80023DA8,0x8FBF0010,bankMenuDraw);
    psx_mod_register_instruction_plugin(plugin,0x80023E70,0x3C028014,bankWorldDraw);
    psx_mod_register_instruction_plugin(plugin,0x80036FC4,0x96060080,cycleInput);
    psx_mod_register_instruction_plugin(plugin,0x8002DDAC,0x00609021,bankCandidate);
    psx_mod_register_instruction_plugin(plugin,0x8002DDF8,0x2610009C,bankCandidate);
    psx_mod_register_instruction_plugin(plugin,0x80021300,0x0040F809,frozenActor);
    psx_mod_register_instruction_plugin(plugin,0x800C00BC,0x27BDFFE8,bankPickup);
    psx_mod_register_instruction_plugin(plugin,0x800C010C,0x9203007C,bankPickup);
    psx_mod_register_instruction_plugin(plugin,0x800313DC,0xA2000071,afterAction);
    if constexpr(selected!=Set::Light) {
        psx_mod_register_instruction_plugin(plugin,0x80033A80,0x1040000A,allowDash);
    }
    psx_mod_register_instruction_plugin(plugin,0x8002DC1C,0xA202005C,received);
    psx_mod_register_instruction_plugin(plugin,0x80031390,0x0C00CE33,control);
    psx_mod_register_instruction_plugin(plugin,0x8002DBC8,0x30420002,protection);
    psx_mod_register_instruction_plugin(plugin,0x80037740,0x82040096,selectAttack);
    psx_mod_register_instruction_plugin(plugin,0x800926F0,0x82050002,launch);
    psx_mod_register_instruction_plugin(plugin,0x80092770,0x0C005772,travel);
    psx_mod_register_instruction_plugin(plugin,0x8002DDD0,0x10400009,overlap);
    psx_mod_register_instruction_plugin(plugin,0x8002ABA4,0xAC60FFDB,newEnemy);
    psx_mod_register_instruction_plugin(plugin,0x8002DF04,0x00621823,hit);
}

PSX_MOD_CONSTRUCTOR(mmx4_light_armor) {
    registerArmor<light::Set::Light>("mmx4.light_armor");
    registerArmor<light::Set::Giga>("mmx4.giga_armor");
    registerArmor<light::Set::Max>("mmx4.max_armor");
}
