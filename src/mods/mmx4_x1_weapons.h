#pragma once
// Included by mmx4_classic_weapons.h inside namespace light.
namespace x1 {
enum Weapon { Torpedo=1, Sting, Shield, Wave, Tornado, Spark, Cutter, Ice };
// X1 $81:94AF spends $86:BA92 and adds $86:BAA4 on charge.
// Convert the 8.8 tables to sixteenths. Damage is relative to X4's
// ordinary shot carrier, with X4 handling armor and boss immunity.
constexpr WeaponDef weapons[] = {
    {"Homing Torpedo",   8,48,15,0xc19779},
    {"Chameleon Sting",  8,64,15,0x30e956},
    {"Rolling Shield",  16,32,20,0xff6292},
    {"Fire Wave",        1,48, 3,0xff6934},
    {"Storm Tornado",   16,32,30,0xed81eb},
    {"Electric Spark",  16,32,18,0xffcc40},
    {"Boomerang Cutter",16,32,16,0x93a5d0},
    {"Shotgun Ice",     16,24,15,0x42cbff}
};
// $86:EF7D, ordinary target. Two SNES damage points equal one
// pellet, represented by four units in the X4 damage hook.
constexpr int strength(int w,bool charged) {
    constexpr int normal[]={2,8,8,1,1,6,6,4};
    constexpr int special[]={8,0,6,1,1,3,10,8};
    return 2*(charged?special:normal)[w-1];
}
// Starblue3's Light Armor sheet, 3207 x 2821. All projectiles face right.
constexpr Frame center(int x,int y,int w,int h) {return {x,y,w,h,w/2,h/2};}
enum Art {
    Missile, Super=Missile+4, Exhaust=Super+4, Flash=Exhaust+3,
    Needle=Flash+4, Slant=Needle+4, Orb=Slant+4, Shell=Orb+7,
    Flame=Shell+4, Flare=Flame+6, Pillar=Flare+2,
    Gust=Pillar+9, Funnel=Gust+3, Ball=Funnel+4, Arc=Ball+4,
    Blade=Arc+4, Large=Blade+2, Crystal=Large+4, Shard=Crystal+2,
    Sled=Shard+5, Burst=Sled+9, End
};
constexpr Frame frames[] = {
    center(2904,2069,25,15),center(2904,2093,27,16),center(2904,2116,25,24),center(2904,2140,24,23),
    center(2904,2174,25,23),center(2904,2204,26,24),center(2903,2231,26,25),center(2904,2260,27,26),
    center(2935,2070,10,13),center(2949,2068,12,17),center(2965,2067,19,19),
    center(2663,2148,14,14),center(2681,2144,22,21),center(2707,2138,32,32),center(2743,2143,28,25),
    center(2660,2252,47,7),center(2715,2250,45,11),center(2768,2249,41,13),center(2817,2251,31,9),
    center(2660,2210,41,36),center(2709,2210,39,35),center(2755,2210,37,35),center(2800,2228,27,17),
    center(2148,1948,48,46),center(2204,1946,48,48),center(2260,1947,51,45),center(2319,1946,52,46),
    center(2152,2011,50,45),center(2208,2010,49,46),center(2265,2010,49,48),
    center(2145,2229,66,64),center(2220,2229,67,64),center(2295,2230,67,64),center(2371,2230,67,64),
    center(2898,1920,14,12),center(2918,1919,16,14),center(2940,1915,16,18),center(2962,1915,16,18),
    center(2984,1914,14,20),center(3004,1909,18,26),
    center(2898,1949,40,27),center(2949,1945,42,32),
    center(2899,1989,23,48),center(2931,1991,31,46),center(2968,1990,31,47),center(3004,1989,31,48),
    center(3041,1990,28,46),center(3080,1990,25,45),center(3114,2005,26,32),center(3148,2008,20,26),center(3176,2013,18,20),
    center(2149,1655,23,40),center(2151,1702,24,32),center(2155,1742,23,40),
    center(2427,1729,100,70),center(2563,1659,102,70),center(2701,1668,105,62),center(2837,1667,107,62),
    center(2725,1907,32,31),center(2765,1907,31,32),center(2804,1907,32,32),center(2843,1907,31,36),
    center(2729,1951,22,74),center(2759,1949,28,76),center(2795,1945,30,80),center(2836,1944,44,82),
    center(2499,2136,27,27),center(2534,2137,23,26),
    center(2499,2175,54,54),center(2565,2177,46,52),center(2499,2241,54,54),center(2565,2243,46,52),
    center(2515,1907,49,25),center(2571,1907,46,25),
    center(2629,1916,12,7),center(2645,1916,12,7),center(2661,1914,10,10),center(2679,1913,7,12),center(2695,1913,7,12),
    center(2494,2025,13,13),center(2514,2024,17,14),center(2540,2024,28,14),center(2575,2025,31,12),
    center(2613,2023,41,14),center(2662,2021,43,16),center(2510,2052,43,16),center(2564,2052,46,16),
    center(2634,2052,43,16),center(2500,1949,64,48)
};
static_assert(std::size(frames)==End);

enum Kind { Rocket, Dart, Cloak, Roller, Bubble, Jet, Fireball, Burn, Wind, Column,
            Volt, WallBolt, Curtain, Boomerang, Pinwheel, Pellet, Chip, Platform, Puff };
bool active(const Arsenal& s,Kind kind) {
    for(auto& b:s.shots)if(b.active && b.kind==kind)return true;
    return false;
}
void place(Bolt& b,int x,int y) {b.x=x*256;b.y=y*256;}
void drift(Bolt& b) {b.x+=b.vx;b.y+=b.vy;}
void steer(Bolt& b,int x,int y,int speed,int turn) {
    int dx=x-b.X(),dy=y-b.Y();
    int len=std::max(1,std::max(std::abs(dx),std::abs(dy))+std::min(std::abs(dx),std::abs(dy))/2);
    b.vx+=std::clamp(dx*speed/len-b.vx,-turn,turn);
    b.vy+=std::clamp(dy*speed/len-b.vy,-turn,turn);
}
// Don't spend ammo on a rejected cast or a partial volley.
bool fire(Arsenal& s,int w,bool charged,int available) {
    if((w==Wave && s.water) || active(s,Cloak) || active(s,Bubble) ||
       active(s,Platform) || active(s,Pinwheel) || active(s,Column) ||
       (w==Tornado && !charged && active(s,Wind)))return false;
    int count=charged?(w==Torpedo?5:w==Cutter?4:w==Spark?2:1):1;
    if(available<count)return false;
    s.cast(Fire+1,9);
    int d=s.dir,damage=strength(w,charged);
    auto lip=muzzle(d);
    auto shot=[&](Kind k,int vx,int vy,int life,int art,int rx,int ry,int power)->Bolt& {
        return *s.spawn(w,charged,k,lip.x,lip.y,d*vx,vy,life,art,rx,ry,power);
    };
    switch(w) {
    case Torpedo:
        // $83:9B56 sends out the center missile and four offset seekers.
        for(int i=0;i<count;++i) {
            auto& b=shot(Rocket,charged?640:1024,charged?(i-2)*360:0,116,charged?Super:Missile,11,7,damage);
            b.a=charged?16:5;
        }
        break;
    case Sting:
        if(charged) {
            s.cast(Special+2,12);
            shot(Cloak,0,0,480,Flash,0,0,0);
        } else shot(Dart,1536,0,72,Flash,12,6,damage);
        break;
    case Shield:
        if(charged) {
            s.cast(Special+2,12);
            auto& b=shot(Bubble,0,0,0x3fffffff,Shell,29,29,damage);
            b.pierce=1;
        } else shot(Roller,1024,0,150,Orb,20,20,damage);
        break;
    case Wave:
        if(charged)shot(Fireball,768,128,90,Flare,16,11,damage).pierce=1;
        else shot(Jet,1024,0,16,Flame,9,9,damage);
        break;
    case Tornado: {
        if(charged)s.cast(Special+2,16);
        auto& b=shot(charged?Column:Wind,0,0,charged?64:110,charged?Funnel:Gust,12,14,damage);
        if(charged)place(b,s.px,s.py);
        b.pierce=1;b.repeat=7;
        break;
    }
    case Spark:
        if(charged) {
            s.cast(Special+2,12);
            for(int side:{-1,1}) {
                auto& b=shot(Curtain,side*d*1280,0,80,Arc,14,76,damage);
                place(b,s.px,s.py);b.dir=side;b.flipX=side<0;b.pierce=1;b.repeat=12;
            }
        } else shot(Volt,1280,0,96,Ball,13,13,damage);
        break;
    case Cutter:
        if(charged) {
            s.cast(Special+2,12);
            for(int i=0;i<4;i++) {
                auto& b=shot(Pinwheel,0,0,65,Large,22,22,damage);
                place(b,s.px,s.py);b.a=i*8;b.b=s.px;b.c=s.py;b.pierce=1;b.repeat=16;
            }
        } else shot(Boomerang,1280,0,112,Blade,12,12,damage).a=s.ground?-1:1;
        break;
    case Ice:
        if(charged)shot(Platform,0,0,240,Sled,20,8,0);
        else shot(Pellet,2048,0,72,Crystal,17,9,damage);
        break;
    }
    return true;
}

void shatter(Arsenal& s,Bolt& b) {
    if(b.kind==Pellet) {
        // Five ice fragments fan back from a wall or the first target.
        for(int i=-2;i<=2;++i) {
            int j=std::abs(i);
            auto* chip=s.spawn(Ice,false,Chip,b.X(),b.Y(),-b.dir*(1536-j*465),i*670,56,Shard+2*j,6,5,4);
            if(chip) {chip->flipX=b.dir>0;chip->flipY=i>0;chip->dir=-b.dir;}
        }
    }
    b.kind=Puff;b.frame=Burst;b.life=b.age+6;b.pierce=1;b.damage=0;
}
// Slide along a solid floor, including steps. Never tunnel through a tile.
void roll(Arsenal& s,Bolt& b,int radius) {
    b.x+=b.vx;
    b.vy=std::min(1536,b.vy+64);
    int feet=b.Y()+radius;
    for(int i=0;i<=(b.vy>>8);++i)if(s.solid(b.X(),feet+i)) {
        b.y=(feet+i-radius)*256;b.vy=0;return;
    }
    b.y+=b.vy;
}
void tick(Arsenal& s,Bolt& b) {
    const int t=b.age,d=b.dir;
    switch(b.kind) {
    case Rocket: {
        if(t>=b.a) {
            int x,y;
            if(s.target(s.nearest(b.X(),b.Y(),272),x,y))steer(b,x,y,1280,112);
            else steer(b,b.X()+d*64,b.Y(),1280,80);
        }
        drift(b);
        int ax=std::abs(b.vx),ay=std::abs(b.vy);
        b.frame=(b.charged?Super:Missile)+(ay*5<ax?0:ay*2<ax?1:ay<ax?2:3);
        b.flipX=b.vx<0;b.flipY=b.vy>0;
        if(s.solid(b.X(),b.Y()))b.active=0;
        break;
    }
    case Dart:
        if(!b.a && t==6) {
            for(int slope:{-1,1}) {
                if(auto* ray=s.spawn(Sting,false,Dart,b.X(),b.Y(),d*1280,slope*1024,64,Slant,14,10,b.damage)) {
                    ray->a=1;ray->flipY=slope>0;ray->flipX=b.flipX;
                }
            }
        }
        drift(b);
        b.frame=b.a?Slant+((t/2)%4):t<6?Flash+t/2:Needle+((t/2)%4);
        break;
    case Cloak:
        s.shield(2);
        place(b,s.px,s.py);
        b.frame=t<12?Flash+(t/3):-1;
        break;
    case Roller:
        if(s.solid(b.X()+d*20,b.Y())) {
            if(b.a++) {b.active=0;break;}
            b.dir=-d;b.vx=-b.vx;b.flipX=!b.flipX;
        }
        roll(s,b,21);b.frame=Orb+(t/3)%7;
        break;
    case Bubble:
        place(b,s.px,s.py-1);b.frame=Shell+(t/4)%4;
        break;
    case Jet:
        if(s.water) {b.active=0;break;}
        b.frame=Flame+std::min(5,t/2);
        if(s.solid(b.X(),b.Y()))b.active=0;
        break;
    case Fireball:
        b.frame=Flare+(t/3)%2;
        if(s.water || s.solid(b.X()+d*12,b.Y())) {b.active=0;break;}
        roll(s,b,9);
        if(!b.vy && !(b.a++%7)) {
            if(auto* flame=s.spawn(Wave,true,Burn,b.X(),b.Y()-15,0,0,27,Pillar,14,23,b.damage)) {
                flame->pierce=1;flame->repeat=13;
            }
        }
        break;
    case Burn:
        b.frame=Pillar+t/3;
        break;
    case Wind:
        // Extend away from the barrel before releasing the whole vortex.
        b.frame=Gust+(t/3)%3;
        if(t<24) {b.rx+=3;b.x+=d*3*256;}
        else b.x+=d*1280;
        break;
    case Column:
        b.ry=std::min({t+1,64-t,12})*10;b.rx=42;
        b.frame=Funnel+(t/4)%4;
        break;
    case Volt:
        drift(b);b.frame=Ball+(t/3)%4;
        if(s.solid(b.X()+d*10,b.Y())) {
            for(int side:{-1,1})if(auto* p=s.spawn(Spark,false,WallBolt,b.X(),b.Y(),0,side*1280,64,Ball,13,13,b.damage))
                p->dir=d;
            b.active=0;
        }
        break;
    case WallBolt:
        drift(b);b.frame=Ball+(t/2)%4;
        // Round the end of the wall and follow its next surface.
        if(b.vy && !s.solid(b.X()+d*10,b.Y())) {b.vx=d*1280;b.vy=0;}
        break;
    case Curtain:
        drift(b);b.frame=Arc+(t/2)%4;
        break;
    case Boomerang:
        if(t>12 && t<32) {b.vx-=d*120;b.vy+=b.a*(t<21?88:-80);}
        if(t>=32) {
            steer(b,s.px,s.py,1750,205);
            if(std::abs(s.px-b.X())<16 && std::abs(s.py-b.Y())<24) {
                auto& ammo=s.energy[s.bank-1][Cutter-1];
                ammo=std::min(Full,ammo+weapons[Cutter-1].cost);
                b.active=0;break;
            }
        }
        drift(b);b.frame=Blade+(t/2)%2;b.flipX=((t/4)&1)^(d<0);b.flipY=((t+2)/4)&1;
        s.attract(b.X(),b.Y(),32);
        break;
    case Pinwheel: {
        // Four perpendicular blades with a shared rotating launch center.
        static constexpr int sine[32]={0,50,98,142,181,213,237,251,256,251,237,213,181,142,98,50,
            0,-50,-98,-142,-181,-213,-237,-251,-256,-251,-237,-213,-181,-142,-98,-50};
        int angle=(b.a+t/2)&31,radius=std::min(t,64-t)*5;
        b.x=b.b*256+d*radius*sine[(angle+8)&31];b.y=b.c*256+radius*sine[angle];
        b.frame=Large+((t/3)%4);b.flipX=((t/6)&1)^(d<0);b.flipY=((t+3)/6)&1;
        break;
    }
    case Pellet:
        drift(b);b.frame=t<4?Crystal:Crystal+1;
        if(s.solid(b.X()+d*14,b.Y()))shatter(s,b);
        break;
    case Chip:
        drift(b);
        if(s.solid(b.X(),b.Y()))b.active=0;
        break;
    case Platform:
        if(!b.a && t<12) {b.frame=Sled+t/3;break;}
        if(b.a>=30)b.vx=d*1024;
        if(b.vx && s.solid(b.X()+d*22,b.Y())) {shatter(s,b);break;}
        roll(s,b,8);
        if(!b.vy)++b.a;
        b.damage=b.vx?strength(Ice,true):0;
        b.frame=Sled+std::min(5,4+b.a/4)+(b.vx?(t/4)%4:0);
        break;
    case Puff:break;
    }
}
// Attach continuous effects after X4 has committed the player's displacement.
void follow(Arsenal& s) {
    int d=(byte(Player+0x15)&64)?1:-1;
    for(auto& b:s.shots)if(b.active) {
        if(b.kind==Jet) {
            auto p=muzzle(d);
            place(b,p.x+d*(4+4*b.age),p.y-((b.age+2)/5));b.flipX=d<0;b.dir=d;
        } else if(b.kind==Bubble || b.kind==Cloak)place(b,sx(Player),sy(Player)-1);
    }
}
void hit(Arsenal& s,Bolt& b,int slot,int applied) {
    if(b.kind==Pellet || b.kind==Platform)shatter(s,b);
    if(b.kind==Bubble && (byte(Enemies+slot*0x9C+0x5C)&127)>applied)b.active=0;
}
} // namespace x1
