#pragma once
// Included by the MMX4 armor mod inside namespace light.
namespace x2 {

enum Weapon {
    Hunter = 1, BubbleSplash, Silk, Spin, Sonic, Strike, Magnet, Burner
};
// X2 $08:B88A uses the 8.8 cost at $06:AF28 + (slot * 2), adding
// $06:AF3E for charged shots. The common bank uses sixteenths of a pip.
// Reserve all seven shield bubbles on release ($01:9F74 charges each).
constexpr WeaponDef weapons[8] = {
    {"Crystal Hunter",16, 32, 16, 0xB391FF},
    {"Bubble Splash",  2, 16,  5, 0x39E8FF},
    {"Silk Shot",     16, 48, 22, 0xE3A640},
    {"Spin Wheel",    16, 48, 26, 0x42FFBB},
    {"Sonic Slicer",   8, 32, 16, 0x8EB8FF},
    {"Strike Chain",   8,  8, 24, 0xEF66F1},
    {"Magnet Mine",   16, 48, 20, 0xE14776},
    {"Speed Burner",  16, 48, 18, 0xFF7D24}
};

// Starblue3, Giga Armor, original 3207 x 3202 canvas.
constexpr Frame center(int x, int y, int w, int h) {
    return {x, y, w, h, w/2, h/2};
}
enum Art {
    Gem = 0, Prism = 7, Shatter = 11,
    Foam = 14, Pop = 26,
    Scrap = 31, Saw = 63, Ring = 69,
    Blade = 76, Rain = 82, Hook = 86, Link = 90,
    Mine = 92, Singularity = 101,
    Flame = 117, Ember = 126, Jet = 132, Edge = 136, Glint = 142, WheelStart = 145, Aura = 152, End = 155
};
constexpr Frame frames[] = {
    center(2151,1944,23,18), center(2189,1944,16,16), center(2219,1945,13,12),
    center(2239,1944,11,15), center(2260,1939,13,25), center(2286,1936,16,28),
    center(2312,1938,23,22),
    center(2160,2005,64,72), center(2232,2005,64,72), center(2304,2005,64,72),
    center(2376,2005,64,72),
    center(2171,2107,19,18), center(2271,2107,25,22), center(2314,2109,16,15),

    center(2161,2178,7,7), center(2172,2176,10,10), center(2186,2173,15,15), center(2205,2170,20,20),
    center(2161,2202,7,7), center(2172,2200,10,10), center(2186,2197,15,15), center(2205,2194,20,20),
    center(2161,2227,7,7), center(2172,2225,10,10), center(2186,2222,15,15), center(2205,2219,20,20),
    center(2241,2170,20,20), center(2265,2171,18,18), center(2287,2171,18,18),
    center(2309,2171,18,18), center(2331,2171,18,18),

    // Each group holds compact debris, two loose parts and a chip,
    // followed by the corresponding charged palette.
    center(2156,2509,32,29), center(2194,2513,15,20), center(2215,2513,20,20), center(2291,2523,10,9),
    center(2369,2509,32,29), center(2407,2513,15,20), center(2428,2513,20,20), center(2504,2523,10,9),
    center(2155,2545,33,32), center(2195,2553,18,18), center(2215,2554,16,15), center(2292,2555,14,15),
    center(2368,2545,33,32), center(2408,2553,18,18), center(2428,2554,16,15), center(2505,2555,14,15),
    center(2154,2583,32,31), center(2193,2592,18,18), center(2218,2592,18,18), center(2293,2596,11,10),
    center(2367,2583,32,31), center(2406,2592,18,18), center(2431,2592,18,18), center(2506,2596,11,10),
    center(2157,2623,29,29), center(2198,2630,13,15), center(2217,2630,13,15), center(2274,2631,9,11),
    center(2370,2623,29,29), center(2411,2630,13,15), center(2430,2630,13,15), center(2487,2631,9,11),

    center(2412,2197,26,26), center(2445,2198,24,24), center(2477,2198,24,24),
    center(2412,2228,26,26), center(2445,2229,24,24), center(2477,2229,24,24),
    center(2526,2217,16,16), center(2548,2208,36,34), center(2590,2199,54,52),
    center(2649,2194,64,62), center(2718,2190,76,72), center(2801,2189,80,74), center(2886,2187,82,78),

    center(2151,2337,40,11), center(2195,2337,40,11), center(2239,2337,40,11),
    center(2151,2358,40,11), center(2195,2358,40,11), center(2239,2358,40,11),
    center(2154,2426,36,31), center(2193,2426,26,31), center(2228,2426,12,31), center(2247,2428,8,28),
    center(2500,2345,14,11), center(2516,2340,17,23), center(2535,2344,17,13), center(2535,2366,17,27),
    center(2493,2325,8,3), center(2495,2424,8,8),

    center(2615,1917,23,23), center(2640,1918,22,21), center(2664,1920,17,17),
    center(2683,1924,21,10), center(2706,1924,23,9), center(2732,1923,21,10),
    center(2756,1920,17,17), center(2779,1918,22,21), center(2803,1917,23,23),
    center(2902,1942,25,25), center(2931,1942,25,25), center(2960,1942,25,25), center(2988,1942,25,25),
    center(2902,1971,35,35), center(2941,1971,35,35), center(2980,1971,35,35), center(3019,1971,35,35),
    center(2902,2010,45,45), center(2951,2010,45,45), center(3000,2010,45,45), center(3049,2010,45,45),
    center(2902,2059,55,55), center(2961,2059,55,55), center(3020,2059,55,55), center(3079,2059,55,55),

    center(2607,2338,9,9), center(2620,2336,21,16), center(2647,2324,33,39),
    center(2695,2314,45,61), center(2748,2315,53,58), center(2805,2317,58,55),
    center(2865,2320,60,49), center(2926,2325,53,40), center(2984,2320,50,49),
    center(2708,2393,8,3), center(2720,2391,11,5), center(2735,2390,16,6),
    center(2755,2389,22,8), center(2781,2388,28,9), center(2813,2386,30,11),
    {2607,2418,102,48,98,24}, {2717,2410,117,60,113,30},
    {2842,2418,102,48,98,24}, {2952,2410,117,60,113,30},
    center(2284,2337,40,9), center(2328,2337,40,9), center(2372,2337,40,9),
    center(2284,2358,40,9), center(2328,2358,40,9), center(2372,2358,40,9),
    center(2151,2306,25,25), center(2180,2303,24,29), center(2213,2308,48,20),
    center(2413,2178,8,8), center(2426,2176,12,12), center(2443,2176,12,12),
    center(2459,2176,12,12), center(2475,2176,12,12), center(2496,2174,16,16),
    center(2520,2172,20,20),
    giga::frames[giga::Charge],giga::frames[giga::Charge+1],giga::frames[giga::Charge+2]
};
static_assert(sizeof(frames)/sizeof(Frame) == End);

enum Kind {
    Crystal = 1, Encased, Slow, Spray, Orbit, Clump, Fragment,
    Wheel, Hub, Spoke, Slicer, Falling, Chain,
    Bomb, Vortex, FireShot, FireDash, Cinder, Splash, Pulse, Splinter, BladeFlash
};

constexpr int cos32[] = {
    256,251,237,213,181,142,98,50,0,-50,-98,-142,-181,-213,-237,-251,
    -256,-251,-237,-213,-181,-142,-98,-50,0,50,98,142,181,213,237,251
};
constexpr int dx(int angle) { return cos32[angle & 31]; }
constexpr int dy(int angle) { return cos32[(angle+24) & 31]; }

inline void advance(Bolt& b) {
    b.x += b.vx;
    b.y += b.vy;
}

// X2 $08:DA9B looks up damage by both target and shot at $06:F3A4.
// Use the ordinary $06:F40A row's relative strengths against a 10-point
// buster for direct hits. X4 uses a 4-point reference. Multi-hit bursts,
// dash and tether hits are balanced separately for X4's collision windows.
constexpr int strength(int snes) { return std::max(1,(snes*4+5)/10); }

inline void fire(Arsenal& s, int weapon, bool charged) {
    s.cast(s.ground ? Fire+1 : JumpFire+3,9);
    const int dir = s.dir, x = s.px + 25*dir, y = s.py - 4;
    auto shot = [&](int kind, int speed, int vy, int life, int frame, int rx, int ry, int damage) {
        return s.spawn(weapon,charged,kind,x,y,speed*dir,vy,life,frame,rx,ry,damage);
    };
    switch (weapon) {
    case Hunter:
        if (charged) {
            s.cast(Special+2,12);
            s.spawn(weapon,true,Slow,s.px,s.py,0,0,180,Prism,0,0,0);
        } else {
            shot(Crystal,s.up ? 0x300 : 0x340,s.up ? -0x140 : 0,96,Gem,8,8,1);
        }
        break;
    case BubbleSplash:
        if (charged) {
            for (auto& b : s.shots) if (b.active && b.kind == Orbit) b.active = 0;
            for (int i=0; i<7; ++i) {
                auto* b = s.spawn(weapon,true,Orbit,s.px,s.py,0,0,240,Foam,8,8,2);
                if (b) b->a = i;
            }
        } else {
            auto* b = shot(Spray,0x100+((s.age*47)&255)+(s.right||s.left ? 256 : 0),0,54,Foam,6,6,1);
            if (b) b->a = (s.age&255)%3;
        }
        break;
    case Silk: {
        auto* b = shot(Clump,charged ? 0x400 : 0x200,charged ? -0x100 : -0x300,
                       100,Scrap,charged?15:9,charged?15:9,strength(charged?6:3));
        if (b) {
            // X2 $01:91BF selects the debris by stage. Map X4's jungle,
            // snowfield and volcano to foliage, crystals and rock.
            int material = s.stage == 1 ? 1 : s.stage == 2 ? 3 : s.stage == 4 ? 2 : 0;
            b->a = Scrap + material*8 + (charged ? 4 : 0);
            b->frame = b->a + (charged ? 0 : 1);
        }
        break;
    }
    case Spin:
        if (charged) {
            s.cast(Special+2,10);
            shot(Hub,0,0,19,Saw,11,11,3);
        } else shot(Wheel,0,0,188,WheelStart,11,11,0);
        break;
    case Sonic:
        if (charged) {
            // $01:A5DE and $06:B9F9. Five blades rise in a fan, then
            // shed horizontal momentum and accelerate straight down.
            constexpr int speed[] = {0,0x190,-0x190,0x313,-0x313};
            constexpr int lift[] = {0x900,0x8DD,0x8DD,0x875,0x875};
            s.cast(Special+2,10);
            for (int i=0;i<5;i++) {
                auto* b = s.spawn(weapon,true,Falling,s.px,s.py-24,speed[i],-lift[i],75,Rain,14,12,4);
                if (b) { b->a = 0x50-(i ? (i<3 ? 2 : 5) : 0); b->pierce = 1; }
            }
        } else {
            for (int i=0;i<2;i++) {
                auto* b = shot(Slicer,0x300+i*0x80,-0x80,126,-1,16,7,0);
                if (b) { b->a=i; b->y-=7*256; }
            }
        }
        break;
    case Strike: {
        for (auto& b : s.shots)
            if (b.active && (b.kind == Chain)) b.active = 0;
        int speed = charged ? 0x600 : 0x400;
        auto lip=muzzle(dir);
        auto* b=s.spawn(weapon,charged,Chain,lip.x,lip.y,speed*dir,(s.down-s.up)*speed,
                        75,Hook,8,10,charged?5:2);
        if (b) b->b=s.jump;
        break;
    }
    case Magnet:
        if (charged) {
            auto* b = shot(Vortex,0x80,0,270,Singularity,12,12,2);
            if (b) { b->pierce = 1; b->repeat = 16; }
        } else shot(Bomb,0x200,0,180,Mine,7,7,strength(1));
        break;
    case Burner:
        if (charged) {
            auto* b = s.spawn(weapon,true,FireDash,s.px,s.py,0,0,25,s.water ? -1 : Jet,25,14,s.water?0:6);
            if (b) b->pierce = 1;
        } else if (s.water) {
            shot(Spray,0x100,-0x400,52,Foam,8,8,2);
            shot(Spray,0x100,-0x280,52,Foam,8,8,2);
        } else shot(FireShot,0x500,0,80,Flame,13,13,strength(5));
        break;
    }
}

// Secondary hits are separate shot records so terrain and enemy contact
// share the same burst and the main projectile cannot keep dealing damage.
inline void burst(Arsenal& s, Bolt& b) {
    if (b.kind == Crystal || b.kind == Encased || b.kind == Clump || b.kind == Hub) {
        const bool saw = b.kind == Hub;
        const bool silk = b.kind == Clump;
        const int count = b.charged ? 8 : 4;
        for (int i=0; i<count; ++i) {
            const int angle = (i*32/count) + (count == 4 ? 4 : 0);
            const int speed = saw ? 5 : silk ? 3 : 2;
            const int frame = saw ? Saw : silk ? b.a+1+i%3 : Shatter+i%3;
            auto* p = s.spawn(b.weapon,b.charged,saw ? Spoke : silk ? Fragment : Splinter,
                b.X(),b.Y(),dx(angle)*speed,dy(angle)*speed,saw?56:silk?28:16,
                frame,7,7,saw?3:silk?1:0);
            if (p) p->flipX = p->vx < 0;
        }
    }
    if (b.kind == Hub || b.kind == Bomb || b.kind == Vortex) {
        auto* p = s.spawn(b.weapon,b.charged,Pulse,b.X(),b.Y(),0,0,14,Ring,6,6,b.kind==Hub?0:4);
        if (p) p->pierce = 1;
    }
    if (b.kind == Slicer || b.kind == Falling)
        s.spawn(b.weapon,b.charged,BladeFlash,b.X(),b.Y(),0,0,6,Glint,0,0,0);
    if (b.kind == Spray || b.kind == Orbit)
        s.spawn(b.weapon,b.charged,Splash,b.X(),b.Y(),0,0,10,Pop,0,0,0);
    b.active = 0;
}

inline void chain(Arsenal& s, Bolt& b) {
    // b.a is extending (0), pulling X (1) or retracting empty (2).
    auto hand=muzzle((byte(Player+0x15)&64)?1:-1);
    int handX=hand.x,handY=hand.y;
    if (!b.a) {
        advance(b);
        if (s.solid(b.X(),b.Y())) b.a = 1;
        else if (b.age >= (b.charged ? 26 : 20)) b.a = 2;
    }
    int x = b.X()-handX, y = b.Y()-handY;
    int length = std::max(std::abs(x),std::abs(y));
    const bool release = b.a==1 && s.jump && !b.b;
    b.b=s.jump;
    if (b.c || b.age+1 >= b.life || (b.a && length < 9) || release) {
        if (b.a==2) {
            // The claw retracts to the muzzle. Continue pulling a held
            // pickup the last few pixels into the player's pickup box.
            s.attract(s.px,s.py,42);
            b.frame=-1;
            b.damage=0;
            if (++b.c<6) return;
        }
        b.active=0;
        return;
    }
    if (b.a == 1) {
        int speed = b.charged ? 0x600 : 0x400;
        s.move(x*speed/length, y*speed/length);
        s.shield(2);
    } else if (b.a == 2) {
        // Pickups move at most five pixels per tick, so the return
        // claw must stay within reach until the pickup reaches X.
        s.attract(b.X(),b.Y(),28);
        b.x -= x*0x500/length;
        b.y -= y*0x500/length;
    }
    b.dir=(byte(Player+0x15)&64)?1:-1;
    b.frame = Hook + (b.charged ? (b.a==1 ? 2 : 3) : b.a==1 ? 0 : 1);
    s.cast(Fire+1,2);
}

// Lay out links after native movement, using the very same barrel as
// the pull calculation. Do not count links as independent projectiles.
template<class Draw> void drawChain(const Bolt& b,Draw emit) {
    auto hand=muzzle((byte(Player+0x15)&64)?1:-1);
    int dx=b.X()-hand.x,dy=b.Y()-hand.y;
    int count=std::clamp((std::max(std::abs(dx),std::abs(dy))+5)/6,1,40);
    for(int i=0;i<count;i++)
        emit(Link+(b.charged || std::abs(dy)>5),hand.x+dx*i/count,hand.y+dy*i/count);
}

// Rotate a forward direction by a quarter-turn toward the floor on a
// convex edge, away from it at a wall. Stepping one pixel at a time
// keeps the teeth against slopes and thin platforms.
inline void roll(Arsenal& s, Bolt& b) {
    // $2F:EDFA, animation $46.0 holds the wheel at its release point
    // for 27 ticks, spinning faster as the hub forms.
    int t=b.age;
    if(t<27) {
        b.frame=t<12?WheelStart+t/2:t<14?WheelStart+6:
            Saw+(t<17?0:t<21?2:t<24?1:t<26?0:2);
        return;
    }
    b.damage=strength(5);
    b.frame=Saw+(t-27)%3;
    if (!b.a) {
        b.vy = std::min(0x600,b.vy+0x40);
        if (!s.solid(b.X(),(b.y+b.vy)/256+12)) {
            b.y += b.vy;
            return;
        }
        while (!s.solid(b.X(),b.Y()+12) && b.vy>=256) {
            b.y+=256;
            b.vy-=256;
        }
        b.a = 1;
        b.e = 30; // $07:8603 spins on contact before tracking terrain
        b.b = b.dir;
        b.c = 0;
    }
    if(b.e) {--b.e;return;}
    for (int i=0; i<4; ++i) {
        int tx=b.b, ty=b.c, nx=-ty*b.dir, ny=tx*b.dir;
        if (s.solid(b.X()+tx*12,b.Y()+ty*12)) {
            b.b=-nx; b.c=-ny;
        } else if (b.d>0) {
            --b.d;
        } else if (!s.solid(b.X()+nx*13,b.Y()+ny*13) &&
                   !s.solid(b.X()+nx*13-tx*11,b.Y()+ny*13-ty*11)) {
            // Both the hub and the trailing tooth have cleared the ledge.
            // Follow its face for one radius before looking for support.
            b.b=nx; b.c=ny;
            b.d=12;
        }
        b.x+=b.b*256;
        b.y+=b.c*256;
    }
}

inline void tick(Arsenal& s,Bolt& b) {
    const int t = b.age;
    switch (b.kind) {
    case Crystal:
        b.frame=Gem+(t/3)%7;
        b.vy=std::min(0x500,b.vy+0x10);
        advance(b);
        if (s.solid(b.X(),b.Y())) burst(s,b);
        break;
    case Encased: {
        int x,y;
        if (t+1 >= b.life || unsigned(b.a)>=48 || !s.ice[b.a]) burst(s,b);
        else {
            // Hurt frames can temporarily hide a frozen enemy's hurtbox.
            if (s.target(b.a,x,y)) { b.x=x*256; b.y=y*256; }
            b.frame=Prism+(t/5)%4;
        }
        break;
    }
    case Slow:
        b.frame = t<16 ? Prism+(t/4) : -1;
        if (!(t%3)) {
            for (int i=0;i<48;i++) {
                int x,y;
                if (s.target(i,x,y) && std::abs(x-s.px)<320 && std::abs(y-s.py)<220)
                    s.freeze(i,2);
            }
        }
        break;
    case Spray:
        b.frame=Foam+4*b.a+std::min(3,t/3);
        b.vy=std::max(-0x400,b.vy-(s.water ? 24 : 12));
        advance(b);
        if (t+1>=b.life || s.solid(b.X(),b.Y())) burst(s,b);
        break;
    case Orbit: {
        if (s.weapon!=b.weapon || t+1>=b.life) { burst(s,b); break; }
        const int angle = b.a*32/7+t/2;
        const int radius = std::min(34,8+t*2);
        b.x=s.px*256+dx(angle)*radius;
        b.y=s.py*256+dy(angle)*radius;
        b.frame=Foam+4*(b.a%3)+std::min(3,t/3);
        if (s.water && s.jump && s.vy<0 && s.vy>-0x600 && !b.b) {
            s.move((s.right-s.left)*0x200,-0x600);
            b.b=1;
        }
        if (!s.jump) b.b=0;
        break;
    }
    case Clump:
        if (b.charged && t<18) {
            s.attract(s.px,s.py,240);
            b.x=(s.px+24*b.dir)*256;
            b.y=(s.py-4)*256;
            b.frame=b.a+(t<10 ? 1+(t/3)%3 : 0);
            s.cast(Fire+1,2);
            break;
        }
        b.vy=std::min(0x600,b.vy+0x20);
        advance(b);
        if (!b.charged) b.frame=b.a+1+(t/4)%2;
        if (s.solid(b.X(),b.Y()+8) && b.vy>0 && !b.charged &&
                b.a!=Scrap+8 && b.b<(b.a==Scrap+24 ? 2 : 1)) {
            b.y-=b.vy;
            b.vy=-std::max(0x180,b.vy/2);
            ++b.b;
        } else if (s.solid(b.X(),b.Y()+8) || s.solid(b.X()+b.dir*8,b.Y()) ||
                   t+1>=b.life) burst(s,b);
        break;
    case Splinter:
    case Fragment:
        b.vy+=0x20;
        advance(b);
        if (t>1 && s.solid(b.X(),b.Y())) b.active=0;
        break;
    case Wheel:
        b.pierce=1;
        b.repeat=12;
        roll(s,b);
        break;
    case Hub:
        b.pierce=1;
        b.frame=Saw+t%6;
        if (t+1>=b.life) burst(s,b);
        break;
    case Spoke:
        b.frame=Saw+3+(t/2)%3;
        advance(b);
        if (s.solid(b.X(),b.Y())) b.active=0;
        break;
    case BladeFlash:
        b.frame=Glint+2-t/2;
        break;
    case Slicer:
        // $01:9622 releases the pair together after the launch flash.
        if(t<8) {b.frame=b.a?-1:Glint+std::min(t/3,2);break;}
        b.damage=strength(4);
        b.f=b.e;b.e=b.d;b.d=b.c;b.c=b.b;
        b.b=(b.X()&65535)|(unsigned(b.Y())<<16);
        b.frame=Blade;
        b.vy=std::min(0x300,b.vy+(b.a ? 8 : 4));
        if(s.solid(b.X()+(b.vx>0?16:-16),b.Y())) {
            b.vx=-b.vx;b.flipX=b.vx<0;
        }
        if(s.solid(b.X(),b.Y()+(b.vy>0?8:-8))) {
            b.vy=(b.vy>0?-1:1)*std::min(0x300,std::abs(b.vy)+0x80);
        }
        advance(b);
        if (t+1>=b.life) burst(s,b);
        break;
    case Falling:
        b.vy+=b.vy<0 ? b.a : 0x60;
        if (b.vy>=0) { b.vx=0; b.flipY=1; }
        b.frame=Rain+std::min(3,std::abs(b.vy)/0x400);
        advance(b);
        if (b.vy>0 && s.solid(b.X(),b.Y()+10)) burst(s,b);
        break;
    case Chain:
        chain(s,b);
        break;
    case Bomb:
        if (!b.a) {
            b.frame=Mine+(t/2)%9;
            b.vy=(s.down-s.up)*0x200;
            advance(b);
            if (s.solid(b.X()+6*b.dir,b.Y()) || s.solid(b.X(),b.Y()+(b.vy>0?6:-6)))
                b.a=60;
        } else {
            b.frame=Mine+((t/2)&1)*8;
            if (--b.a==0) burst(s,b);
        }
        break;
    case Vortex:
        b.vy=(s.down-s.up)*0x100;
        advance(b);
        // Feed the singularity with stray mines and pull nearby mobs
        // toward its core. The shared nudge skips bosses and solid tiles.
        for (int i=0; i<48; ++i) {
            int x,y;
            if (!s.target(i,x,y)) continue;
            int u=b.X()-x,v=b.Y()-y;
            if (std::abs(u)<b.rx+24 && std::abs(v)<b.ry+24)
                s.nudge(i,std::clamp(u,-1,1),std::clamp(v,-1,1));
        }
        for (auto& other:s.shots) {
            if (other.active && other.kind==Bomb && std::abs(other.X()-b.X())<b.rx+6 &&
                    std::abs(other.Y()-b.Y())<b.ry+6) {
                other.active=0;
                b.a=std::min(3,b.a+1);
            }
        }
        b.rx=b.ry=12+b.a*5;
        b.damage=2+b.a;
        b.frame=Singularity+b.a*4+(t/3)%4;
        if (t+1>=b.life) burst(s,b);
        break;
    case FireShot:
        b.frame=Flame+(t<6 ? t/2 : 3+((t-6)/2)%6);
        advance(b);
        if (s.solid(b.X()+10*b.dir,b.Y())) b.active=0;
        break;
    case FireDash:
        if (s.solid(s.px+18*b.dir,s.py)) { b.active=0; break; }
        s.cast(Dash+2+(t/3)%3,2);
        s.move(0x600*b.dir,0);
        s.shield(2);
        b.x=s.px*256;
        b.y=(s.py+5)*256;
        b.frame=s.water ? -1 : Jet+(t/2)%4;
        if (s.water && t%3==0)
            s.spawn(b.weapon,true,Spray,s.px-16*b.dir,s.py,0,-0x100,28,Foam,0,0,0);
        break;
    case Cinder:
        b.frame=Ember+5-std::min(t/2,5);
        break;
    case Pulse:
        b.frame=Ring+t/2;
        b.rx=b.ry=8+t*3;
        break;
    case Splash:
        b.frame=Pop+t/2;
        break;
    }
    if ((b.kind==FireShot || b.kind==FireDash) && !s.water && !(t%3)) {
        for (int drop=0;drop<=24;drop+=4) {
            if (s.solid(b.X(),b.Y()+drop)) {
                s.spawn(b.weapon,b.charged,Cinder,b.X(),b.Y()+drop-5,0,0,12,Ember+5,9,5,1);
                break;
            }
        }
    }
}

inline void hit(Arsenal& s, Bolt& b, int slot, bool boss) {
    switch (b.kind) {
    case Crystal:
        if (boss) burst(s,b);
        else {
            s.freeze(slot,120);
            int x,y;
            if (s.target(slot,x,y)) { b.x=x*256; b.y=y*256; }
            b.kind=Encased;
            b.a=slot;
            b.life=b.age+120;
            b.pierce=1;
            b.damage=0;
            b.frame=Prism;
        }
        break;
    case Clump:
    case Slicer:
    case Spray:
    case Orbit:
    case Bomb:
        burst(s,b);
        break;
    case Chain:
        b.a=2;
        b.pierce=1;
        b.damage=0;
        break;
    case Vortex:
        b.a=std::min(3,b.a+1);
        break;
    }
}

} // namespace x2
