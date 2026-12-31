// Included by mmx4_light_armor.cpp in namespace light. X4 projects exactly
// one X in either campaign. Only that seat writes the extra weapon state.
constexpr uint32_t Menu=0x801754A0, Pad=0x80166C08, Enemies=0x8013BED0;
constexpr int Full=28*16; // Fire Wave spends 1/16 of a unit at a time.
constexpr int BankCount=3; // X4 is bank 0. The three optional banks use the game number.
bool banks=false;
uint32_t carrier=0;
struct WeaponDef {const char* name; int cost,chargedCost,cooldown; unsigned rgb;};
struct Bolt {
    int active,weapon,charged,kind,age,life;
    int x,y,vx,vy; // 8.8, positive down
    int dir,frame,flipX,flipY;
    int rx,ry,damage,pierce,repeat;
    int a,b,c,d,e,f;
    int X() const{return x>>8;}
    int Y() const{return y>>8;}
};
struct Arsenal {
    Bolt shots[32];
    int px,py,dir,up,down,left,right,held,press,ground,weapon,age;
    int water,stage,jump,vy;
    int bank,selected[BankCount+1],energy[BankCount][8],cooldown,charge,pose,timer,firing;
    int motion,mx,my,protect,magnet,ax,ay,radius,contact,standing,waitRelease;
    int ice[48],contacts[32][48];
    Bolt *spawn(int w,bool charged,int kind,int x,int y,int vx,int vy,int life,int frame,int rx,int ry,int damage) {
        for(int i=0;i<32;i++)if(!shots[i].active) {
            std::fill_n(contacts[i],48,0);
            Bolt& v=shots[i];
            v={1,w,charged,kind,0,life,x*256,y*256,vx,vy,dir,frame,dir<0,0,rx,ry,damage,0,0,0,0,0,0,0,0};
            return &v;
        }
        return nullptr;
    }
    bool target(int i,int& x,int& y) const {
        if(i<0 || i>=48)return false;
        uint32_t a=Enemies+0x9C*i,r=word(a+0x54);
        if(!byte(a) || !r || !word(a+0x58) || !byte(a+0x5C) || byte(a+0x61))return false;
        int off=int8_t(byte(r))+byte(r+2)/2;
        x=sx(a)+((byte(a+0x15)&64)?-off:off);
        y=sy(a)+int8_t(byte(r+1))+byte(r+3)/2;
        return true;
    }
    int nearest(int x,int y,int range) const {
        int found=-1;
        int64_t best=int64_t(range)*range;
        for(int i=0;i<48;++i) {
            int u,v;
            if(!target(i,u,v))continue;
            int64_t dx=u-x,dy=v-y,d=dx*dx+dy*dy;
            if(d<=best) {best=d;found=i;}
        }
        return found;
    }
    // Retail 8002D724 screen layout -> 16px tile -> terrain attributes.
    bool solid(int x,int y) const {
        int width=byte(0x80172224),stride=half(0x8013BD48);
        if(x<0 || y<0 || (x>>8)>=width)return true;
        int index=(y>>8)*width+(x>>8);
        if(index>=stride)return true;
        int screen=byte(word(Scratch+4)+byte(Player+0x14)*stride+index);
        if(!screen)return false;
        int tile=half(word(Scratch+8)+512*screen+2*((y&240)+((x>>4)&15)))&0x3fff;
        int attr=byte(word(Scratch+12)+4*tile);
        return attr>=0x21 && attr<=0x3f && attr!=0x3b && attr!=0x3d;
    }
    void move(int vx,int vy) {motion=1;mx=vx;my=vy;}
    void shield(int ticks) {protect=std::max(protect,ticks);}
    void freeze(int i,int ticks) {
        if(i>=0 && i<48 && !mmx4_armor_target_is_boss(Enemies+i*0x9C))
            ice[i]=std::max(ice[i],ticks);
    }
    void cast(int p,int ticks) {pose=p;timer=ticks;}
    void attract(int x,int y,int r) {magnet=1;ax=x;ay=y;radius=r;}
    void nudge(int i,int dx,int dy) {
        if(i<0 || i>=48)return;
        uint32_t a=Enemies+0x9C*i;
        if(!byte(a) || mmx4_armor_target_is_boss(a))return;
        if(!solid(sx(a)+dx,sy(a)))put16(a+10,sx(a)+dx);
        if(!solid(sx(a),sy(a)+dy))put16(a+14,sy(a)+dy);
    }
    void leavePlatform() {
        if(!standing)return;
        standing=0;
        int action=byte(Player+5);
        if(!playable() || !((action>=2 && action<=5) || action==8 || action==12))return;
        // Standing clears gravity. X4 cannot detect a ledge departure for
        // a floor outside its tile map, so resume its ordinary falling state.
        put(Player+0x70,byte(Player+0x70)&~8);
        put(Player+0x89,byte(Player+0x89)&~8);
        put(Player+5,7);put(Player+6,0);put(Player+0x84,0);
        put32(Player+0x24,0);put32(Player+0x2C,0x4200);
    }
    void change(CPUState* cpu,int w) {
        if(charge || byte(Player+0x9D)) {
            mmx4_coop_call(cpu,0x800384DC,Player,0);
            waitRelease=1;
        }
        leavePlatform();
        selected[bank]=weapon=w;
        charge=cooldown=timer=firing=motion=magnet=0;
        std::fill_n(ice,48,0);
        clearCombo();
        set(Pending,0);set(Release,0);set(Casting,0);set(Roll,0);
        for(auto& b:shots)b.active=0;
        put(Player+0x93,0);put(Player+0x94,0);put(Player+0x95,0);
    }
};
Arsenal kit{};
int pose(unsigned a);
struct Point {int x,y;};
// Barrel lips relative to X's pivot. The three sheets share motion
// slots, but the cannons have different lengths.
Point muzzle(int dir) {
    static constexpr Point run[]={{30,-11},{30,-12},{30,-14},{30,-13},{31,-12},{30,-11},{30,-12},{31,-13},
                                  {30,-14},{33,-14},{33,-13},{33,-12},{32,-11},{32,-12},{31,-13},{30,-14}};
    static constexpr Point jump[]={{26,-13},{26,-14},{24,-13},{24,-12},{24,-15},{23,-15},{22,-15},{23,-16},
                                   {26,-17},{26,-14},{28,-9}};
    static constexpr Point dash[]={{31,-8},{37,-1},{42,3},{41,3},{42,3},{33,-9},{30,-10},{23,-8},{32,-8}};
    static constexpr Point wall[]={{31,-17},{25,-15},{25,-13},{26,-13},{26,-14},{27,-15},{26,-15}};
    int i=pose(Player);
    Point p={22,isMax()||isGiga()?-11:-10};
    if(i>=RunFire && i<Jump)p=run[i-RunFire];
    else if(i>=JumpFire && i<Dash)p=jump[i-JumpFire];
    else if(i>=DashFire && i<Wall)p=dash[i-DashFire];
    else if(i>=Wall+7 && i<Crouch)p=wall[i-Wall-7];
    else if(i==Crouch+2 || i==Crouch+3)p=i==Crouch+2?Point{30,-6}:Point{32,0};
    else if(i==Ladder+12 || i==Ladder+13)p=i==Ladder+12?Point{24,-12}:Point{23,isMax()?-19:isGiga()?-16:-12};
    if(isMax())p.x+=2;
    else if(isGiga() && i>=RunFire && i!=Wall+7 && i!=Ladder+12)--p.x;
    return {sx(Player)+dir*p.x,sy(Player)+p.y};
}
#include "mmx4_x1_weapons.h"
#include "mmx4_x2_weapons.h"
#include "mmx4_x3_weapons.h"
const WeaponDef& definition(int bank,int w) {
    return bank==1?x1::weapons[w-1]:bank==2?x2::weapons[w-1]:x3::weapons[w-1];
}

// Plain 32-bit fields only. Publish an explicit little-endian word stream
// to the engine's shared save, rewind and rollback provider.
static_assert(sizeof(int)==4 && std::has_unique_object_representations_v<Arsenal>);
uint32_t kitSize(){return banks?sizeof kit:0;}
int writeKit(uint8_t* out,uint32_t n) {
    if(n!=kitSize())return 0;
    for(unsigned i=0;i<n;i+=4) {
        uint32_t v;
        std::memcpy(&v,reinterpret_cast<const uint8_t*>(&kit)+i,4);
        for(int j=0;j<4;j++)out[i+j]=uint8_t(v>>(8*j));
    }
    return 1;
}
Arsenal decodeKit(const uint8_t* p) {
    Arsenal s{};
    for(unsigned i=0;i<sizeof s;i+=4) {
        uint32_t v=0;
        for(int j=0;j<4;++j)v|=uint32_t(p[i+j])<<(8*j);
        std::memcpy(reinterpret_cast<uint8_t*>(&s)+i,&v,4);
    }
    return s;
}
int validKit(const uint8_t* p,uint32_t n) {
    if(!n || n!=kitSize())return n==kitSize();
    auto s=decodeKit(p);
    if(unsigned(s.bank)>BankCount || unsigned(s.weapon)>8 || unsigned(s.contact)>32)return 0;
    for(int i:s.selected)if(unsigned(i)>8)return 0;
    for(auto& row:s.energy)for(int i:row)if(unsigned(i)>Full)return 0;
    for(auto& b:s.shots)if(b.active && (b.weapon<1 || b.weapon>8 || !s.bank))return 0;
    return 1;
}
void readKit(const uint8_t* p,uint32_t n) {kit=n?decodeKit(p):Arsenal{};}
void refill() {
    for(auto& row:kit.energy)std::fill_n(row,8,Full);
}
void resetBankScene() {
    if(!banks)return;
    if(state(Scene)!=byte(0x801721CC) || !byte(Player+0x5C)) {
        kit={};refill();
    }
    kit.waitRelease=kit.standing=kit.charge=kit.timer=kit.firing=kit.cooldown=kit.protect=kit.motion=kit.magnet=0;
    for(auto& b:kit.shots)b.active=0;
    std::fill_n(kit.ice,48,0);
}

// The pad here has already been projected and byte-swapped by X4. Use the
// native cursor and navigation. Never borrow the campaign's unlock bitmap,
// inventory or weapon ID for an imported weapon.
void sound(CPUState* cpu,int group,int id) {
    auto arg=cpu->gpr[6];cpu->gpr[6]=group?Player:0;
    mmx4_coop_call(cpu,0x8001540C,group,id);cpu->gpr[6]=arg;
}
void menuInput(CPUState* cpu,uint32_t) {
    if(!banks || !xActive() || psx_mod_local_view_scope() || byte(Menu+5)>2)return;
    auto& s=kit;
    unsigned edge=half(Pad+4);
    const bool next=edge&10, prev=edge&5;
    const bool toggle=next!=prev;
    if(toggle) {
        if(!s.bank)s.selected[0]=std::min(8,int(byte(Player+0x93)));
        s.bank=(s.bank+(next?1:BankCount))%(BankCount+1);
        s.change(cpu,s.selected[s.bank]);
        if(!s.bank)put(Player+0x93,s.selected[0]);
        put(Menu+0x14,s.weapon?s.weapon+1:0);put(Menu+5,0);
        put16(Pad+4,0);
        sound(cpu,0,12);
        psx_mod_counter_add("mmx4.bank.switch",1);
    }
    if(!toggle && !s.bank)return;
    put(Menu+0x17,!s.bank && (byte(Player+0xA7)&2));
    for(int i=0;i<8;++i)put(Menu+0x18+i,s.bank || (byte(Player+0xB9)&(1<<i)));
    if(!s.bank)return;
    int cursor=byte(Menu+0x14);
    if(cursor!=1 && cursor<10 && !byte(Menu+5) && edge==0x40) {
        s.change(cpu,std::max(0,cursor-1));
        put16(Pad+4,0);
        sound(cpu,0,0x22);
        psx_mod_counter_add("mmx4.bank.select",1);
    }
}
void cycleInput(CPUState*,uint32_t) {
    if(!banks || !kit.bank || !xActive() || psx_mod_local_view_scope())return;
    put16(Player+0x80,half(Player+0x80)&~0x600);
    put16(Player+0x7C,half(Player+0x7C)&~0x600);
}
void tickWeapons(CPUState* cpu) {
    auto& s=kit;
    if(!banks)return;
    for(int i=0;i<48;i++)if(s.ice[i]) {
        auto a=Enemies+i*0x9C;
        if(!byte(a) || !byte(a+0x5C))s.ice[i]=0;
        else --s.ice[i];
    }
    if(s.protect)--s.protect;
    if(!s.bank)return;
    int keys=half(Player+0x7C),edges=half(Player+0x80);
    bool can=playable();
    if(can && (edges&0x600)) {
        s.change(cpu,(keys&0x600)==0x600?0:(s.weapon+((edges&0x200)?1:8))%9);
        sound(cpu,0,12);
    }
    if(!(keys&16))s.waitRelease=0;
    if(s.waitRelease) {
        keys&=~16;edges&=~16;
        put16(Player+0x7C,keys);put16(Player+0x80,edges);
    }
    if(!s.weapon)return;
    if(s.standing && can) {
        // X4 clears floor contacts in its terrain pass. Restore support
        // before its next dispatch so normal idle, run and jump can start.
        put(Player+0x70,byte(Player+0x70)|8);
        put(Player+0x89,byte(Player+0x89)|8);
    }
    if(s.timer)--s.timer;
    if(s.firing)--s.firing;
    if(s.cooldown)--s.cooldown;
    ++s.age;
    s.px=sx(Player);s.py=sy(Player);s.dir=(byte(Player+0x15)&64)?1:-1;
    s.up=!!(keys&4);s.down=!!(keys&8);s.left=!!(keys&2);s.right=keys&1;
    s.jump=!!(keys&0x80);s.vy=-(int32_t(word(Player+0x24))>>8);
    s.stage=byte(0x801721CC);s.water=byte(Player+0x4A)!=0;
    s.ground=!!((byte(Player+0x70)|byte(Player+0x71)|byte(Player+0x89))&8);
    s.press=can && (edges&16);s.held=can && (keys&16);
    s.motion=s.magnet=0;
    put16(Player+0x7C,keys&~16);put16(Player+0x80,edges&~16);
    const auto& def=definition(s.bank,s.weapon);
    auto& ammo=s.energy[s.bank-1][s.weapon-1];
    bool charged=can && !s.held && s.charge>=90;
    bool spray=s.held && s.charge<90 && ((s.bank==2 && s.weapon==x2::BubbleSplash) ||
                                        (s.bank==1 && s.weapon==x1::Wave));
    s.charge=s.held?std::min(90,s.charge+1):0;
    if(!can && byte(Player+0x9D)) {
        mmx4_coop_call(cpu,0x800384DC,Player,0);
        s.waitRelease=1;
    }
    int cost=charged?def.chargedCost:def.cost;
    if((charged || ((spray || s.press) && !s.cooldown)) && ammo>=cost) {
        int available=0;
        for(auto& b:s.shots)available+=!b.active;
        if(available) {
            bool fired=false;
            if(s.bank==1)fired=x1::fire(s,s.weapon,charged,available);
            else {
                if(s.bank==2)x2::fire(s,s.weapon,charged);
                else x3::fire(s,s.weapon,charged);
                int remaining=0;
                for(auto& b:s.shots)remaining+=!b.active;
                fired=remaining<available || s.timer;
            }
            if(fired) {
                ammo-=cost;s.cooldown=def.cooldown;s.firing=13;
                if(!spray || s.press || s.charge%12==1)sound(cpu,1,charged?10:9);
                psx_mod_counter_add(charged?"mmx4.bank.charged":"mmx4.bank.normal",1);
            }
        }
    }
    for(auto& b:s.shots)if(b.active) {
        if(s.bank==1)x1::tick(s,b);
        else if(s.bank==2)x2::tick(s,b);
        else x3::tick(s,b);
        if(++b.age>=b.life)b.active=0;
    }
    if(s.protect && can && byte(Player+0xA4)<2)put(Player+0xA4,2);
}
void bankMotion() {
    auto& s=kit;
    if(!banks || !s.bank || !s.weapon)return;
    if(!playable()) {s.standing=0;return;}
    // Shot admission has finished. Restore only the held bit for X4's
    // 80037FF0 charge routine (timer, sound, particles and release stop).
    if(s.held)put16(Player+0x7C,half(Player+0x7C)|16);
    if(s.motion) {
        // Action dispatch already integrated native movement. Replace that
        // displacement before X4's terrain sweep, preserving its wall gates.
        put32(Player+8,word(Player+0x18)+s.mx*256);
        put32(Player+12,word(Player+0x1C)+s.my*256);
        put32(Player+0x20,s.mx*256);put32(Player+0x24,-s.my*256);
    }
    if(s.bank==3) {
        int dir=(byte(Player+0x15)&64)?1:-1;
        for(auto& b:s.shots)if(b.active && (b.kind==x3::ArmIce || b.kind==x3::ArmDrill)) {
            auto lip=muzzle(dir);
            int width=x3::frames[b.frame].w;
            b.flipX=dir<0;
            b.rx=width/2;
            b.ry=x3::frames[b.frame].h/2;
            x3::place(b,lip.x+dir*(b.rx-2),lip.y);
        }
        return;
    }
    if(s.bank==1)x1::follow(s);
    bool sled=s.bank==1 && s.weapon==x1::Ice;
    if((!sled && !(s.bank==2 && s.weapon==x2::Hunter)) || int32_t(word(Player+0x24))>0) {
        s.standing=0;return;
    }
    for(auto& b:s.shots)if(b.active) {
        if(sled) {
            if(b.kind!=x1::Platform || !b.a)continue;
        } else if(b.kind!=x2::Encased || unsigned(b.a)>=48 || !s.ice[b.a])continue;
        int top=b.Y()-(sled?8:x2::frames[x2::Prism].originY);
        if(std::abs(b.X()-sx(Player))>29 || sy(Player)+21<top ||
           int16_t(half(Player+0x1E))+21>top+2)continue;
        if(sled && s.standing && b.vx && !s.solid(sx(Player)+b.dir*14,sy(Player)))
            put32(Player+8,word(Player+8)+b.vx*256);
        put32(Player+12,(top-21)*65536u);put32(Player+0x24,0);
        put(Player+0x89,byte(Player+0x89)|8);
        put(Player+0x70,byte(Player+0x70)|8);
        int action=byte(Player+5);
        if((action>=6 && action<=8) || ((action==12 || action==13) && !s.left && !s.right)) {
            put(Player+5,2);put(Player+6,0);
            if(!s.left && !s.right)put32(Player+0x20,0);
        }
        s.standing=1;
        return;
    }
    s.leavePlatform();
}
void frozenActor(CPUState* cpu,uint32_t) {
    unsigned i;
    if(!banks || !enemy(cpu->gpr[4],i) || kit.ice[i]<=0 ||
       psx_mod_local_view_scope() || !byte(cpu->gpr[4]+0x5C))return;
    // X4 uses this visibility-only dispatch for a paused actor.
    mmx4_armor_freeze_actor(cpu);
}
void bankPickup(CPUState* cpu,uint32_t site) {
    if(!banks || !kit.bank || !xActive() || psx_mod_local_view_scope())return;
    auto& s=kit;
    unsigned a=cpu->gpr[site==0x800C00BC?4:16];
    int type=byte(a+0x7C);
    if(site==0x800C00BC) {
        if(!s.magnet || type>6 || type==4)return;
        int dx=s.ax-sx(a),dy=s.ay-sy(a);
        if(std::abs(dx)<=s.radius && std::abs(dy)<=s.radius) {
            put16(a+10,sx(a)+std::clamp(dx,-5,5));put16(a+14,sy(a)+std::clamp(dy,-5,5));
        }
    } else if(type==2 || type==3 || type==6) {
        auto& ammo=s.energy[s.bank-1];
        int i=s.weapon?s.weapon-1:int(std::min_element(ammo,ammo+8)-ammo);
        ammo[i]=std::min(Full,ammo[i]+(type==2?32:type==3?128:Full));
    }
}

// Insert one temporary candidate ahead of the stock 16-shot list for each
// enemy query. The native loop handles immunity, effects, defeat, co-op and
// the caller's reaction code. No native projectile slot is overwritten.
void bankCandidate(CPUState* cpu,uint32_t site) {
    if(!carrier)return;
    if(site==0x8002DDF8) {
        if(cpu->gpr[16]==carrier)cpu->gpr[16]=Shots-0x9C;
        return;
    }
    auto& s=kit;
    unsigned n;
    s.contact=0;
    uint32_t a=cpu->gpr[17];
    if(!s.bank || !s.weapon || !xActive() || psx_mod_local_view_scope() ||
       !enemy(a,n) || byte(a+0x61) || !word(a+0x58))return;
    uint32_t r=word(a+0x54);
    if(!r || !byte(r+2) || !byte(r+3))return;
    int off=int8_t(byte(r)),w=byte(r+2);
    int left=sx(a)+((byte(a+0x15)&64)?-off-w:off);
    int top=sy(a)+int8_t(byte(r+1));
    for(int i=0;i<32;i++) {
        Bolt& b=s.shots[i];
        if(!b.active || b.damage<=0 || s.contacts[i][n]>s.age)continue;
        int x=std::clamp(b.X(),left,left+w),y=std::clamp(b.Y(),top,top+byte(r+3));
        if(std::abs(b.X()-x)>b.rx || std::abs(b.Y()-y)>b.ry)continue;
        if(s.bank==1 && b.kind==x1::Bubble && mmx4_armor_target_is_boss(a))continue;
        if(s.bank==3 && b.weapon==x3::Triad && !x3::lightningContact(b,left,top,w,byte(r+3)))continue;
        if(s.bank==3 && b.weapon==x3::Gravity && mmx4_armor_target_is_boss(a))continue;
        s.contact=i+1;
        put32(carrier,0x1201);put(carrier+4,1);put(carrier+0x98,0);
        put(carrier+0x15,b.dir>0?64:0);
        put16(carrier+10,b.X());put16(carrier+14,b.Y());
        put16(carrier+0x80,x);put16(carrier+0x82,y);
        cpu->gpr[16]=carrier;
        break;
    }
}
void bankDamage(CPUState* cpu) {
    auto& s=kit;
    unsigned n;
    if(!s.contact || !enemy(cpu->gpr[4],n) || !cpu->gpr[2] || cpu->gpr[2]>=128)return;
    int i=s.contact-1;
    Bolt& b=s.shots[i];
    bool boss=mmx4_armor_target_is_boss(cpu->gpr[4]);
    cpu->gpr[2]=std::clamp((int(cpu->gpr[2])*b.damage+2)/4,1,127);
    s.contacts[i][n]=b.repeat>0?s.age+b.repeat:0x7fffffff;
    if(s.bank==3 && b.weapon==x3::Triad && !b.charged)
        for(int j=0;j<32;++j)if(s.shots[j].active && s.shots[j].weapon==x3::Triad && !s.shots[j].charged)
            s.contacts[j][n]=std::max(s.contacts[j][n],s.age+16);
    if(s.bank==1)x1::hit(s,b,n,int(cpu->gpr[2]));
    else if(s.bank==2)x2::hit(s,b,n,boss);
    else x3::hit(s,b,n,boss);
    if(!b.pierce)b.active=0;
    psx_mod_counter_add("mmx4.bank.hit",1);
}

constexpr unsigned Fx=0x3000, FxStride=512, Fx2=Fx+FxStride, Fx3=Fx2+FxStride;
constexpr unsigned Labels=Fx+BankCount*FxStride, LabelsEnd=Labels+BankCount*8*2;
static_assert(Base+LabelsEnd<=0x6000);
DecodedTextureImage extra[BankCount];
const DecodedTextureImage& artFor(int bank) {
    return bank==(isMax()?3:isGiga()?2:1)?image:extra[bank-1];
}
Frame fxFrame(unsigned index) {
    if(index>=Labels)return {0,0,116,18,0,0};
    if(index>=Fx3)return x3::frames[index-Fx3];
    if(index>=Fx2)return x2::frames[index-Fx2];
    return x1::frames[index-Fx];
}
bool fxValid(unsigned index) {
    return (index>=Fx && index<Fx+std::size(x1::frames)) ||
           (index>=Fx2 && index<Fx2+std::size(x2::frames)) ||
           (index>=Fx3 && index<Fx3+std::size(x3::frames)) ||
           (index>=Labels && index<LabelsEnd);
}
void initBanks() {
    char value[16]{};
    banks=psx_mod_current_option_value("classic_weapons",value,sizeof value) && !std::strcmp(value,"true");
    if(!banks)return;
    refill();
    carrier=psx_mod_alloc_guest_memory(0x9c,4);
    if(!carrier)throw std::runtime_error("Classic weapon memory unavailable");
    for(int i=0;i<0x9c;i+=4)put32(carrier+i,0);
    constexpr const char* resources[]={"x1","x2","x3"};
    for(int i=0;i<BankCount;++i) {
        auto& art=artFor(i+1);
        if(&art!=&image) {
            const uint8_t* png=nullptr;uint64_t size=0;std::string error;
            if(!psx_mod_current_resource_bytes(resources[i],&png,&size) ||
               !texture_image_decode(png,size,TEXTURE_IMAGE_DEFAULT_DECODED_BUDGET,extra[i],error))
                throw std::runtime_error("Cannot load Starblue3's weapon sprites. "+error);
        }
        for(unsigned j=Fx+i*FxStride;fxValid(j) && j<Fx+(i+1)*FxStride;++j) {
            auto f=fxFrame(j);
            if(f.x<0 || f.y<0 || f.w<1 || f.h<1 || f.w>128 || f.h>128 ||
               unsigned(f.x+f.w)>art.width || unsigned(f.y+f.h)>art.height)
                throw std::runtime_error("Invalid weapon frame "+std::to_string(j));
        }
    }
    psx_mod_counter_add("mmx4.bank.enabled",1);
}
constexpr uint16_t bgr(unsigned rgb) {
    return ((rgb>>19)&31)|((rgb>>6)&992)|((rgb<<7)&31744);
}
// X4 stores rendered names in six adjoining 16px tiles per slot in
// PL00_U. Read individual italic letters and both native text palettes
// directly from the player's pause screen artwork.
uint16_t letters[2][26][8][10]{};
int advance[26]{};
void menuFont(const uint8_t* arc,uint32_t size) {
    Mmx4Asset pixels{},colors{};
    if(!mmx4_coop_arc_asset(arc,size,5,&pixels) || pixels.size<32768 ||
       !mmx4_coop_arc_asset(arc,size,7,&colors) || colors.size<192)
        throw std::runtime_error("X weapon menu artwork unavailable");
    struct Glyph {char code; int slot,x,width;};
    static constexpr Glyph source[]={
        {'A',7,2,8},{'B',0,12,7},{'C',8,46,7},{'D',8,1,8},
        {'E',0,41,7},{'F',3,1,7},{'G',2,54,8},{'H',2,19,8},
        {'I',2,8,4},{'K',1,63,8},{'L',2,1,6},{'M',7,14,9},
        {'N',1,1,7},{'O',3,14,8},{'P',0,48,7},{'R',0,48,7},
        {'S',0,27,7},{'T',0,34,7},{'U',0,20,7},{'W',3,54,9},
        {'V',1,16,8},{'X',0,1,7},{'Y',4,56,8}
    };
    for(auto g:source) {
        int k=g.code-'A';
        advance[k]=g.width;
        for(int y=0;y<8;++y)for(int x=0;x<g.width;++x) {
            // R supplies the loop and stem for P.
            if(g.code=='P' && y>=5 && x>=3)continue;
            int dx=x+(7-y)/4;
            int u=64+96*(g.slot&1)+g.x+dx,v=117+16*(g.slot/2)+y;
            int ink=(pixels.data[v*128+u/2]>>(4*(u&1)))&15;
            if(ink<8 || ink>=14)continue;
            for(int i=0;i<2;++i) {
                auto c=colors.data+32*(4+i)+ink*2;
                letters[i][k][y][dx]=(c[0]|(c[1]<<8))&32767;
            }
        }
    }
}
unsigned spriteColor(const DecodedTextureImage& art,int x,int y) {
    auto p=art.rgba.data()+(y*art.width+x)*4;
    unsigned rgb=(p[0]<<16)|(p[1]<<8)|p[2];
    if(!p[3] || rgb==0x1B5999 || rgb==0x00599D || rgb==0x00702A || rgb==0x00A74F || rgb==0x00A742)return 0;
    return rgb?rgb:1;
}
void labelTile(unsigned index,uint16_t* t) {
    int k=index-Labels,bank=1+k/16,w=(k/2)%8+1,lit=k&1;
    auto& art=artFor(bank);
    // Keep fine outlines on miniature projectiles by averaging only
    // occupied pixels. Compose the multi-part icons inside X4's 16px inset.
    auto icon=[&](int id,int left,int top,int width,int height) {
        Frame f=fxFrame(Fx+(bank-1)*FxStride+id);
        for(int y=0;y<height;y++)for(int x=0;x<width;x++) {
            int r=0,g=0,b=0,n=0;
            for(int v=y*f.h/height;v<(y+1)*f.h/height;++v)
                for(int u=x*f.w/width;u<(x+1)*f.w/width;++u) {
                    unsigned rgb=spriteColor(art,f.x+u,f.y+v);
                    if(!rgb)continue;
                    r+=rgb>>16;g+=(rgb>>8)&255;b+=rgb&255;++n;
                }
            if(n) {
                int scale=lit?256:150;
                t[(top+y)*128+left+x]=std::max(1,int(bgr(((r*scale/n/256)<<16)|
                        ((g*scale/n/256)<<8)|(b*scale/n/256))));
            }
        }
    };
    if(bank==1)switch(w) {
    case 1: icon(x1::Exhaust,0,6,4,5);icon(x1::Missile,3,4,13,8);break;
    case 2: icon(x1::Flash+2,0,0,16,16);break;
    case 3: icon(x1::Orb,0,0,16,16);break;
    case 4: icon(x1::Pillar+2,3,0,10,16);break;
    case 5: icon(x1::Funnel+1,0,0,16,10);icon(x1::Funnel+3,2,8,12,8);break;
    case 6: icon(x1::Ball,0,0,16,16);break;
    case 7: icon(x1::Large,0,0,16,16);break;
    case 8: icon(x1::Crystal,0,4,16,8);break;
    } else if(bank==2)switch(w) {
    case 1: icon(x2::Gem+6,1,1,14,14);break;
    case 2: icon(x2::Foam+3,1,5,10,10);icon(x2::Foam+7,8,1,7,7);icon(x2::Foam+10,11,10,5,5);break;
    case 3: icon(x2::Scrap,1,1,14,14);break;
    case 4: icon(x2::Saw,0,0,16,16);break;
    case 5: icon(x2::Blade,0,2,16,6);icon(x2::Blade+3,0,8,16,6);break;
    case 6: icon(x2::Link,0,7,6,3);icon(x2::Hook+1,5,1,11,14);break;
    case 7: icon(x2::Mine,1,1,14,14);break;
    case 8: icon(x2::Flame+6,0,1,16,14);break;
    } else switch(w) {
    case 1: icon(x3::Glob+2,0,1,12,11);icon(x3::Drop,11,10,5,5);break;
    case 2: icon(x3::Mine+2,0,1,16,14);break;
    case 3: icon(x3::Diagonal,2,3,6,10);icon(x3::Horizontal,2,11,12,3);
            icon(x3::Ball,5,0,6,6);icon(x3::Ball,0,10,6,6);icon(x3::Ball,10,10,6,6);break;
    case 4: icon(x3::Disc,0,1,16,14);break;
    case 5: icon(x3::Pulse,1,1,8,8);icon(x3::Pulse+1,8,8,8,8);break;
    case 6: icon(x3::Well+5,0,0,16,16);break;
    case 7: icon(x3::Guard+6,1,0,14,16);break;
    case 8: icon(x3::Drill+5,0,2,16,12);break;
    }
    // Use the tighter word spacing of X4's long labels.
    bool compact=bank==1 && w==x1::Cutter;
    int pen=compact?18:20;
    bool tight=(bank==2 && w==1) || (bank==1 && (w==x1::Torpedo || w==x1::Sting || compact));
    for(auto p=definition(bank,w).name;*p;++p) {
        if(*p==' ') {pen+=tight?2:4;continue;}
        int i=(*p>='a'?*p-'a':*p-'A');
        for(int y=0;y<8;++y)for(int x=0;x<10 && pen+x<116;++x)
            if(auto c=letters[lit][i][y][x])t[(9+y)*128+pen+x]=c;
        pen+=advance[i];
        if(compact)pen-=1+(i=='T'-'A' || i=='R'-'A');
        else if(tight && (i=='T'-'A' || i=='R'-'A' ||
                (bank==1 && (i=='E'-'A' || i=='A'-'A' || i=='O'-'A' || i=='N'-'A' || i=='L'-'A'))))--pen;
    }
}
void weaponTile(unsigned index,uint16_t* t) {
    if(index>=Labels) {labelTile(index,t);return;}
    const auto& art=artFor(1+(index-Fx)/FxStride);
    auto f=fxFrame(index);
    for(int y=0;y<f.h;++y)for(int x=0;x<f.w;++x) {
        unsigned rgb=spriteColor(art,f.x+x,f.y+y);
        if(!rgb)continue;
        t[y*128+x]=std::max<uint16_t>(1,bgr(rgb));
    }
}
