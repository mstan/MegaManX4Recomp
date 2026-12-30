// Included by mmx4_light_armor.cpp in namespace light. X4 projects exactly
// one X in either campaign. Only that seat writes the extra weapon state.
constexpr uint32_t Menu=0x801754A0, Pad=0x80166C08, Enemies=0x8013BED0;
constexpr int Full=28*8; // eighth units preserve both games' fractional costs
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
    int bank,selected[3],energy[2][8],cooldown,charge,pose,timer,firing;
    int motion,mx,my,protect,magnet,ax,ay,radius,contact,show;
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
    void change(int w) {
        selected[bank]=weapon=w;show=76;
        charge=cooldown=timer=firing=motion=magnet=0;
        std::fill_n(ice,48,0);
        clearCombo();
        set(Pending,0);set(Release,0);set(Casting,0);set(Roll,0);
        for(auto& b:shots)b.active=0;
        put(Player+0x93,0);put(Player+0x94,0);put(Player+0x95,0);
    }
};
Arsenal kit{};
#include "mmx4_x2_weapons.h"
#include "mmx4_x3_weapons.h"
const WeaponDef& definition(int bank,int w) {
    return bank==1?x2::weapons[w-1]:x3::weapons[w-1];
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
    if(unsigned(s.bank)>2 || unsigned(s.weapon)>8 || unsigned(s.contact)>32)return 0;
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
    kit.charge=kit.timer=kit.firing=kit.cooldown=kit.protect=kit.motion=kit.magnet=0;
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
    unsigned held=half(Pad),edge=half(Pad+4);
    bool toggle=((held&12)==12 && (edge&12)) || ((held&3)==3 && (edge&3));
    if(toggle) {
        if(!s.bank)s.selected[0]=std::min(8,int(byte(Player+0x93)));
        s.bank=(s.bank+1)%3;
        s.change(s.selected[s.bank]);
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
    if(cursor<10 && !byte(Menu+5) && edge==0x40) {
        s.change(std::max(0,cursor-1));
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
        s.change((keys&0x600)==0x600?0:(s.weapon+((edges&0x200)?1:8))%9);
        sound(cpu,0,12);
    }
    if(!s.weapon)return;
    if(s.show)--s.show;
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
    bool charged=can && !s.held && s.charge>=80;
    bool spray=s.bank==1 && s.weapon==2 && s.held && s.charge<80;
    s.charge=s.held?std::min(90,s.charge+1):0;
    int cost=charged?def.chargedCost:def.cost;
    if((charged || ((spray || s.press) && !s.cooldown)) && ammo>=cost) {
        int available=0;
        for(auto& b:s.shots)available+=!b.active;
        if(available) {
            if(s.bank==1)x2::fire(s,s.weapon,charged);
            else x3::fire(s,s.weapon,charged);
            int remaining=0;
            for(auto& b:s.shots)remaining+=!b.active;
            if(remaining<available || s.timer) {
                ammo-=cost;s.cooldown=def.cooldown;s.firing=13;
                sound(cpu,1,charged?10:9);
                psx_mod_counter_add(charged?"mmx4.bank.charged":"mmx4.bank.normal",1);
            }
        }
    }
    for(auto& b:s.shots)if(b.active) {
        if(s.bank==1)x2::tick(s,b);else x3::tick(s,b);
        if(++b.age>=b.life)b.active=0;
    }
    if(s.protect && can && byte(Player+0xA4)<2)put(Player+0xA4,2);
}
void bankMotion() {
    auto& s=kit;
    if(!banks || !playable())return;
    if(s.motion) {
        // Action dispatch already integrated native movement. Replace that
        // displacement before X4's terrain sweep, preserving its wall gates.
        put32(Player+8,word(Player+0x18)+s.mx*256);
        put32(Player+12,word(Player+0x1C)+s.my*256);
        put32(Player+0x20,s.mx*256);put32(Player+0x24,-s.my*256);
    }
    if(s.bank!=1 || s.weapon!=1 || int32_t(word(Player+0x24))>0)return;
    for(int i=0;i<48;++i)if(s.ice[i]>5) {
        uint32_t a=Enemies+i*0x9C,r=word(a+0x54);
        if(!byte(a) || !r)continue;
        int top=sy(a)+int8_t(byte(r+1));
        if(std::abs(sx(a)-sx(Player))>byte(r+2)/2+7 ||
           sy(Player)+21<top || int16_t(half(Player+0x1E))+21>top+2)continue;
        put32(Player+12,(top-21)*65536u);put32(Player+0x24,0);
        put(Player+0x89,byte(Player+0x89)|8);
        put(Player+0x70,byte(Player+0x70)|8);
    }
}
void frozenActor(CPUState* cpu,uint32_t) {
    unsigned i;
    if(!banks || !enemy(cpu->gpr[4],i) || kit.ice[i]<=0 ||
       psx_mod_local_view_scope() || !byte(cpu->gpr[4]+0x5C))return;
    // X4 uses this visibility-only dispatch for a paused actor.
    cpu->gpr[2]=0x8002B3C0;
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
        ammo[i]=std::min(Full,ammo[i]+(type==2?16:type==3?64:Full));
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
        if(s.bank==2 && b.weapon==x3::Gravity && mmx4_armor_target_is_boss(a))continue;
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
    if(s.bank==1)x2::hit(s,b,n,boss);else x3::hit(s,b,n,boss);
    if(!b.pierce)b.active=0;
    psx_mod_counter_add("mmx4.bank.hit",1);
}

constexpr unsigned Fx=0x3000, FxStride=512, Labels=Fx+2*FxStride;
constexpr unsigned LabelsEnd=Labels+2*10*3+2;
DecodedTextureImage extra[2];
const DecodedTextureImage& artFor(int bank) {
    return ((bank==1 && isGiga()) || (bank==2 && isMax()))?image:extra[bank-1];
}
Frame fxFrame(unsigned index) {
    if(index>=Labels)return index<Labels+60?Frame{0,0,124,22,0,0}:Frame{0,0,96,4,0,0};
    if(index>=Fx+FxStride)return x3::frames[index-Fx-FxStride];
    return x2::frames[index-Fx];
}
bool fxValid(unsigned index) {
    return (index>=Fx && index<Fx+std::size(x2::frames)) ||
           (index>=Fx+FxStride && index<Fx+FxStride+std::size(x3::frames)) ||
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
    for(int i=0;i<2;++i) {
        auto& art=artFor(i+1);
        if(&art!=&image) {
            const uint8_t* png=nullptr;uint64_t size=0;std::string error;
            if(!psx_mod_current_resource_bytes(i?"x3":"x2",&png,&size) ||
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
void labelTile(unsigned index,uint16_t* t) {
    // Immutable labels and meter strips. Cursor and equipped highlights
    // are separate IDs so each view can restore an in-flight menu packet.
    unsigned k=index-Labels;
    if(k>=60) {
        for(int y=0;y<4;++y)std::fill_n(t+y*128,96,y?bgr(0x39DB8B):bgr(0xBDFFBD));
        return;
    }
    int bank=1+k/30,slot=(k/3)%10,style=k%3;
    const auto* weapon=slot>1?&definition(bank,slot-1):nullptr;
    unsigned color=weapon?weapon->rgb:bank==1?0x51D8FF:0xFFC150;
    const char* name=weapon?weapon->name:slot==1?(bank==1?"X2 WEAPONS":"X3 WEAPONS"):"X BUSTER";
    auto box=[t](int x,int y,int w,int h,unsigned rgb) {
        for(int i=y;i<y+h;++i)std::fill_n(t+i*128+x,w,bgr(rgb));
    };
    box(0,0,124,22,style==2?0xA4FFF3:style?0x44C678:0x40548D);
    box(1,1,122,20,style==2?0x244A78:0x172653);
    box(2,2,19,18,0x0B173A);
    box(25,3,96,4,0x080F27);
    if(slot==1)box(25,3,96,4,color);
    // 5x7 column font at the native 320x240 resolution.
    static constexpr uint8_t glyph[][5]={
        {126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
        {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
        {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
        {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
        {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
        {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
        {7,8,112,8,7},{97,81,73,69,67},{62,81,73,69,62},{0,66,127,64,0},
        {66,97,81,73,70},{33,65,69,75,49},{24,20,18,127,16},{39,69,69,69,57},
        {60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54}
    };
    auto print=[&](int x,int y,char c,int scale,unsigned rgb) {
        if(c>='a' && c<='z')c-=32;
        int g=c>='A' && c<='Z'?c-'A':c>='0' && c<='8'?26+c-'0':-1;
        if(g<0)return;
        for(int i=0;i<5;++i)for(int j=0;j<7;++j)if(glyph[g][i]&(1<<j))
            box(x+i*scale,y+j*scale,scale,scale,rgb);
    };
    print(7,4,weapon?char('0'+slot-1):slot==1?char('1'+bank):'X',2,color);
    for(int i=0;name[i] && i<16;++i)print(25+6*i,10,name[i],1,style==2?0xFFFFFF:0xDBE6FF);
}
void weaponTile(unsigned index,uint16_t* t) {
    if(index>=Labels) {labelTile(index,t);return;}
    const auto& art=artFor(index<Fx+FxStride?1:2);
    auto f=fxFrame(index);
    for(int y=0;y<f.h;++y)for(int x=0;x<f.w;++x) {
        auto p=art.rgba.data()+((f.y+y)*art.width+f.x+x)*4;
        unsigned rgb=(p[0]<<16)|(p[1]<<8)|p[2];
        if(!p[3] || rgb==0x1B5999 || rgb==0x00599D || rgb==0x00702A || rgb==0x00A74F || rgb==0x00A742)continue;
        t[y*128+x]=std::max<uint16_t>(1,bgr(rgb));
    }
}
