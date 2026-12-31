#pragma once

// Included by the X4 armor mod inside namespace light.
namespace x3 {
enum Weapon {
    Acid = 1, Bomb, Triad, Blade, Ray, Gravity, Frost, Fang
};

// X3 04:A55A charges the base cost at 06:B352, then the surcharge
// at 06:B368. Keep the fractional Ray Splasher cost in sixteenths.
// Cadence and contact radii use X4 frames and Starblue3's PS1 art.
constexpr WeaponDef weapons[8] = {
    {"Acid Burst",     16, 32, 15, 0x70df40},
    {"Parasitic Bomb", 16, 16, 19, 0xffcf40},
    {"Triad Thunder",  16, 48, 20, 0xae88ff},
    {"Spinning Blade", 16, 48, 22, 0xff6048},
    {"Ray Splasher",   16, 40, 30, 0xffa435},
    {"Gravity Well",   16, 16, 36, 0xff69ed},
    {"Frost Shield",   16, 48, 22, 0x59eff7},
    {"Tornado Fang",   16, 48, 10, 0x50d6a2}
};

constexpr Frame art(int x, int y, int w, int h) {
    return {x, y, w, h, w / 2, h / 2};
}

enum Graphic {
    Glob = 0, Puddle = 4, Drop = 8, Mine = 11, Clasp = 20,
    Reticle = 24, Hornet = 29, Ball = 33, Zap = 37, Diagonal = 40,
    Horizontal = 44, Spark = 48, Quake = 52, Disc = 55, Saw = 59,
    Link = 67, Pulse = 70, Projector = 75, Flash = 88, Pod = 92,
    Well = 100, Invert = 108, Ice = 115, Seed = 120, Spike = 129,
    Guard = 134, Shards = 142, Block = 146, Drill = 150, Auger = 158,
    Exhaust = 163, Fork = 167, ShortFork = 170,
    FrameCount = 171
};

constexpr Frame frames[] = {
    // Glob
    art(3920, 2466, 16, 20), art(3919, 2490, 18, 19), art(3918, 2513, 20, 18),
    art(3919, 2490, 18, 19),
    // Puddle
    art(4016, 2470, 20, 15), art(4043, 2472, 32, 14), art(4084, 2468, 38, 18),
    art(4130, 2472, 38, 14),
    // Drop
    art(4045, 2542, 10, 11), art(4061, 2543, 10, 10), art(4077, 2543, 8, 10),
    // Mine
    art(3237, 2279, 25, 25), art(3268, 2281, 21, 21), art(3295, 2283, 17, 17),
    art(3318, 2284, 15, 16), art(3343, 2282, 19, 19), art(3374, 2279, 25, 25),
    art(3408, 2277, 29, 29), art(3445, 2274, 35, 35), art(3488, 2271, 41, 42),
    // Clasp
    art(3237, 2318, 53, 53), art(3296, 2318, 53, 53), art(3355, 2318, 53, 53),
    art(3414, 2318, 53, 53),
    // Reticle
    art(3237, 2408, 25, 25), art(3275, 2405, 31, 31), art(3315, 2404, 33, 33),
    art(3356, 2403, 35, 35), art(3395, 2401, 39, 39),
    // Hornet
    art(3237, 2447, 27, 24), art(3270, 2447, 27, 24), art(3306, 2451, 27, 20),
    art(3340, 2453, 28, 18),
    // Ball
    art(2792, 1855, 20, 20), art(2822, 1855, 20, 20), art(2854, 1855, 20, 20),
    art(2886, 1855, 20, 20),
    // Zap
    art(2782, 1883, 44, 40), art(2831, 1887, 30, 32), art(2867, 1887, 36, 32),
    // Diagonal
    art(2912, 1836, 51, 87), art(2965, 1834, 57, 89), art(3026, 1836, 51, 87),
    art(3079, 1834, 57, 89),
    // Horizontal
    art(3092, 1939, 96, 12), art(3092, 1962, 96, 26), art(3092, 1998, 96, 12),
    art(3092, 2018, 96, 26),
    // Spark
    art(2785, 2170, 32, 31), art(2828, 2170, 31, 32), art(2864, 2170, 32, 32),
    art(2903, 2170, 31, 29),
    // Quake
    art(3010, 2150, 62, 73), art(3073, 2150, 79, 82), art(3153, 2161, 59, 60),
    // Disc
    art(3918, 2207, 39, 14), art(3964, 2207, 33, 14), art(4013, 2206, 21, 16),
    art(4053, 2207, 29, 14),
    // Saw
    art(3928, 2255, 33, 47), art(3980, 2267, 51, 23), art(4043, 2262, 47, 33),
    art(4116, 2253, 23, 49), art(3918, 2308, 53, 53), art(3979, 2308, 53, 53),
    art(4040, 2308, 53, 53), art(4101, 2308, 53, 53),
    // Link
    art(3941, 2418, 5, 5), art(3948, 2417, 7, 7), art(3958, 2416, 9, 9),
    // Pulse
    art(3235, 1869, 23, 23), art(3260, 1870, 21, 21), art(3285, 1876, 9, 9),
    art(3298, 1874, 13, 13), art(3315, 1872, 17, 17),
    // Projector
    art(3235, 1900, 26, 20), art(3265, 1900, 24, 20), art(3293, 1900, 20, 20),
    art(3317, 1900, 20, 20), art(3341, 1900, 20, 20), art(3365, 1900, 20, 20),
    art(3389, 1900, 20, 20), art(3413, 1900, 24, 20), art(3235, 1930, 26, 20),
    art(3265, 1930, 26, 20), art(3295, 1930, 26, 20), art(3326, 1930, 26, 20),
    art(3356, 1930, 26, 20),
    // Flash
    art(3311, 1983, 16, 16), art(3332, 1977, 26, 28), art(3363, 1963, 32, 56),
    art(3400, 1960, 40, 62),
    // Pod
    art(2779, 2262, 17, 17), art(2800, 2262, 17, 17), art(2821, 2262, 17, 17),
    art(2842, 2262, 17, 17), art(2863, 2262, 17, 17), art(2884, 2262, 17, 17),
    art(2905, 2262, 17, 17), art(2926, 2262, 17, 17),
    // Well
    art(2779, 2310, 21, 21), art(2806, 2304, 33, 33), art(2845, 2298, 45, 45),
    art(2896, 2293, 55, 55), art(2957, 2290, 61, 61), art(3024, 2290, 61, 61),
    art(3091, 2290, 61, 61), art(3158, 2290, 60, 61),
    // Invert
    art(2784, 2373, 99, 99), art(2894, 2373, 99, 99), art(3008, 2373, 99, 99),
    art(3118, 2373, 99, 99), art(2784, 2493, 99, 99), art(2895, 2492, 99, 99),
    art(3008, 2492, 99, 99),
    // Ice
    art(3563, 1879, 39, 13), art(3606, 1879, 39, 13), art(3649, 1879, 39, 13),
    art(3692, 1879, 39, 13), art(3735, 1879, 39, 13),
    // Seed
    art(3563, 1915, 14, 7), art(3588, 1915, 14, 9), art(3612, 1914, 12, 11),
    art(3634, 1913, 11, 12), art(3654, 1913, 11, 12), art(3679, 1913, 11, 12),
    art(3703, 1913, 12, 12), art(3723, 1914, 14, 9), art(3747, 1915, 14, 7),
    // Spike
    art(3563, 1989, 47, 34), art(3614, 1989, 47, 34), art(3665, 1989, 47, 34),
    art(3716, 1989, 47, 34), art(3767, 1989, 47, 34),
    // Guard
    art(3563, 2046, 14, 31), art(3585, 2046, 18, 31), art(3612, 2046, 26, 31),
    art(3644, 2047, 32, 29), art(3680, 2046, 31, 31), art(3713, 2042, 36, 39),
    art(3754, 2037, 46, 49), art(3804, 2037, 46, 49),
    // Shards
    art(3578, 2111, 36, 19), art(3619, 2111, 32, 19), art(3656, 2113, 27, 16),
    art(3687, 2112, 20, 17),
    // Block
    art(3708, 2353, 25, 33), art(3743, 2347, 30, 42), art(3783, 2339, 42, 56),
    art(3833, 2339, 42, 56),
    // Drill
    art(3243, 2057, 20, 15), art(3267, 2057, 20, 15), art(3291, 2057, 20, 15),
    art(3315, 2057, 20, 15), art(3347, 2057, 19, 15), art(3370, 2057, 19, 15),
    art(3393, 2057, 19, 15), art(3416, 2057, 19, 15),
    // Auger
    art(3244, 2103, 30, 13), art(3276, 2103, 30, 13), art(3308, 2103, 30, 13),
    art(3258, 2118, 30, 13), art(3290, 2118, 30, 13),
    // Exhaust
    art(3243, 2143, 15, 7), art(3261, 2141, 24, 11), art(3288, 2138, 15, 17),
    art(3306, 2140, 9, 13),
    // Outgoing lightning uses a shallower angle than the triangle.
    art(2906,1939,87,51), art(2994,1939,89,53), art(3192,1938,26,55), art(2856,1939,46,32),
};
static_assert(sizeof(frames) / sizeof(Frame) == FrameCount);

enum Kind {
    AcidBall, Droplet, Sticky, Attached, LockOn, Bee,
    Node, Arc, Discharge, Slam, GroundBolt, Boomerang, Grapple, Salvo,
    Turret, Pellet, Singularity, Arrow, Falling, Trap, ArmIce,
    FloatIce, SmallDrill, ArmDrill, Animation
};

inline void place(Bolt& b, int x, int y) {
    b.x = x * 256;
    b.y = y * 256;
}

inline void advance(Bolt& b) {
    b.x += b.vx;
    b.y += b.vy;
}

inline void effect(Arsenal& s, const Bolt& b, int x, int y, int frame,
                   int count, int delay) {
    if (auto* p = s.spawn(b.weapon, b.charged, Animation, x, y, 0, 0,
                          count * delay, frame, 0, 0, 0)) {
        p->a = frame;
        p->b = delay;
        p->flipX = b.flipX;
    }
}

inline void piercing(Bolt* p, int interval = 0) {
    if (!p) return;
    p->pierce = 1;
    p->repeat = interval;
}

// Integer sin/cos table for the charged saw and the projector's spread.
constexpr int wave[] = {
      0,   50,   98,  142,  181,  213,  237,  251,
    256,  251,  237,  213,  181,  142,   98,   50,
      0,  -50,  -98, -142, -181, -213, -237, -251,
   -256, -251, -237, -213, -181, -142,  -98,  -50
};

// Base mob responses follow the ordinary 06:E55D damage row divided
// by the X-Buster pellet's three units. Multi-hit attacks spread damage
// over their contacts. Boss scaling and immunity belong to the adapter.
inline void fire(Arsenal& s, int weapon, bool charged) {
    const int x = s.px + 30 * s.dir, y = s.py - 4;
    s.cast(Fire + 1, 9);
    switch (weapon) {
    case Acid:
        if (charged) {
            for (int i = 0; i < 2; ++i)
                piercing(s.spawn(Acid, true, AcidBall, x, y, (550 + 430*i)*s.dir,
                                 -1250 + 470*i, 205, Glob, 9, 9, 3), 22);
        } else {
            s.spawn(Acid, false, AcidBall, x, y, 1024*s.dir, -450, 100, Glob, 9, 9, 3);
        }
        break;
    case Bomb:
        if (charged) {
            for (auto& p : s.shots)
                if (p.active && p.kind == LockOn) p.active = 0;
            for (int i = 0; i < 4; ++i) {
                if (auto* p = s.spawn(Bomb, true, LockOn, s.px, s.py,
                                      0, 0, 245, Reticle, 0, 0, 0))
                    p->a = i;
            }
        } else {
            s.spawn(Bomb, false, Sticky, x, y, 1100*s.dir, 0, 104, Mine, 10, 10, 1);
        }
        break;
    case Triad:
        if (charged) {
            s.cast(Special + 7, 5);
            s.spawn(Triad, true, Slam, s.px, s.py, 0, 0, 110, -1, 0, 0, 0);
        } else {
            // A second tap inverts the live triangle.
            int sign = 1;
            for (auto& p : s.shots) {
                if (!p.active || (p.kind != Node && p.kind != Arc) || p.age >= 76) continue;
                sign = -p.b;
                p.active = 0;
            }
            s.cast(Special + 5, 10);
            for (int i = 0; i < 6; ++i) {
                auto* p = s.spawn(Triad, false, i < 3 ? Node : Arc, s.px, s.py,
                                  0, 0, 76, -1, 12, 12, i < 3 ? 3 : 0);
                if (!p) break;
                p->a = i % 3 - 1;
                p->b = sign;
                piercing(p, 16);
            }
        }
        break;
    case Blade:
        if (charged) {
            piercing(s.spawn(Blade, true, Grapple, x, y, 0, 0, 79, Saw, 24, 24, 6), 14);
        } else {
            for (int side : {-1, 1})
                piercing(s.spawn(Blade, false, Boomerang, x, y, s.dir*1376,
                                 side*48, 78, Disc, 13, 7, 3));
        }
        break;
    case Ray:
        if (charged) {
            s.cast(Fire + 5, 10);
            s.spawn(Ray, true, Turret, s.px, s.py - 25,
                    0, -1024, 126, Projector, 0, 0, 0);
        } else {
            s.spawn(Ray, false, Salvo, x, y, 0, 0, 25, -1, 0, 0, 0);
        }
        break;
    case Gravity:
        for (auto& p : s.shots)
            if (p.active && p.kind == Singularity) p.active = 0;
        if (charged) s.cast(Fire + 5, 12);
        piercing(s.spawn(Gravity, charged, Singularity,
                         charged ? s.px : x, charged ? s.py - 26 : y,
                         charged ? 0 : 1024*s.dir, charged ? -1100 : 0,
                         charged ? 142 : 236, Pod, 0, 0, 0));
        break;
    case Frost:
        if (!charged) {
            s.spawn(Frost, false, Arrow, x, y, 150*s.dir, 0, 106, Ice, 15, 6, 5);
        } else if (s.water) {
            piercing(s.spawn(Frost, true, FloatIce, x, y, 0, -440, 135, Block, 19, 23, 5));
        } else {
            for (auto& p : s.shots)
                if (p.active && p.kind == ArmIce) p.active = 0;
            piercing(s.spawn(Frost, true, ArmIce, x, y, 0, 0, 115, Guard, 18, 18, 5), 16);
        }
        break;
    case Fang:
        if (charged) {
            for (auto& p : s.shots)
                if (p.active && p.kind == ArmDrill) p.active = 0;
            piercing(s.spawn(Fang, true, ArmDrill, x, y, 0, 0, 148, Auger, 16, 9, 2), 7);
        } else {
            bool spread = false;
            for (const auto& p : s.shots)
                if (p.active && p.kind == SmallDrill && p.age < 35 && p.a == 0) spread = true;
            for (int i = spread ? -1 : 0; i <= (spread ? 1 : 0); i += 2) {
                auto* p = s.spawn(Fang, false, SmallDrill, x, y, 370*s.dir, i*325,
                                  112, Drill, 10, 7, 2);
                if (p) p->a = i;
                piercing(p, 8);
            }
        }
        break;
    }
}

inline void splash(Arsenal& s, const Bolt& b) {
    effect(s, b, b.X(), b.Y(), Puddle, 4, 3);
    for (int i : {-2, -1, 1, 2}) {
        s.spawn(Acid, b.charged, Droplet, b.X(), b.Y() - 4,
                375*i, -890 + 200*std::abs(i), 42, Drop, 4, 4, 1);
    }
}

inline void acid(Arsenal& s, Bolt& b) {
    b.vy += 57;
    advance(b);
    if (b.kind == Droplet) {
        b.frame = Drop + (b.age / 5) % 3;
        if (s.solid(b.X(), b.Y())) b.active = 0;
        return;
    }
    b.frame = Glob + (b.age / 4) % 4;
    const bool wall = s.solid(b.X() + (b.vx < 0 ? -7 : 7), b.Y());
    const bool floor = b.vy > 0 && s.solid(b.X(), b.Y() + 8);
    if (!wall && !floor) return;
    splash(s, b);
    if (!b.charged || ++b.a >= 5) {
        b.active = 0;
        return;
    }
    if (wall) {
        b.x -= b.vx;
        b.vx = -b.vx;
    }
    if (floor) {
        b.y -= b.vy;
        b.vy = -1040;
        int x, y;
        const int slot = s.nearest(b.X(), b.Y(), 175);
        if (!wall && slot >= 0 && s.target(slot, x, y))
            b.vx = std::clamp((x - b.X()) * 8, -1060, 1060);
    }
}

inline void explode(Arsenal& s, Bolt& b) {
    // A separate contact record lets the blast hit the captive once,
    // independent of the initial latch. Reuse this slot if the pool is full.
    b.active = 0;
    auto* p = s.spawn(Bomb, false, Animation, b.X(), b.Y(), 0, 0, 12,
                      Flash, 28, 28, 5);
    if (!p) return;
    p->a = Flash;
    p->b = 3;
    p->pierce = 1;
}

inline void parasite(Arsenal& s, Bolt& b) {
    if (b.kind == Sticky) {
        advance(b);
        b.frame = Mine + std::min(6, b.age / 2);
        if (s.solid(b.X(), b.Y())) explode(s, b);
        return;
    }
    int x, y;
    if (b.kind == Attached) {
        if (!s.target(b.a, x, y) || b.age >= 46) {
            explode(s, b);
            return;
        }
        place(b, x, y);
        b.frame = b.age < 6 ? Mine + 6 + b.age / 3 : Clasp + (b.age / 3) % 4;
        if (b.age < 12 || b.b) return;
        int tx = 0, ty = 0, best = 180;
        for (int i = 0; i < 48; ++i) {
            int ex, ey;
            if (i == b.a || !s.target(i, ex, ey)) continue;
            int dist = std::abs(ex - x) + std::abs(ey - y);
            if (dist >= best) continue;
            best = dist;
            tx = ex - x;
            ty = ey - y;
        }
        if (best < 19) explode(s, b);
        else if (best < 180) s.nudge(b.a, std::clamp(tx, -4, 4), std::clamp(ty, -4, 4));
        return;
    }
    if (b.kind == LockOn) {
        if (s.weapon != Bomb) { b.active = 0; return; }
        int phase = ((b.age / 3) + 8*b.a + 4) & 31;
        place(b, s.px + wave[phase] / 7, s.py + wave[(phase+8)&31] / 7);
        b.frame = Reticle + (b.age / 4) % 5;
        if (b.age < 8 + 11*b.a || (b.age % 8) != (b.a * 3) % 8) return;
        const int target = s.nearest(b.X(), b.Y(), 198);
        if (target < 0) return;
        b.kind = Bee;
        b.a = target;
        b.life = 68;
        b.age = 0;
        b.frame = Hornet;
        b.rx = b.ry = 8;
        b.damage = 2;
    }
    if (b.a >= 0 && s.target(b.a, x, y)) {
        int dx = x - b.X(), dy = y - b.Y();
        int norm = std::max({1, std::abs(dx), std::abs(dy)});
        b.vx = dx * 1270 / norm;
        b.vy = dy * 1270 / norm;
        b.flipX = dx < 0;
    } else {
        b.a = s.nearest(b.X(), b.Y(), 165);
    }
    b.frame = Hornet + (b.age / 2) % 4;
    advance(b);
}

inline void lightning(Arsenal& s, Bolt& b) {
    const int t = b.age;
    if (b.kind == Slam) {
        if (b.f) { b.active = 0; return; }
        if (s.weapon != Triad) { b.active = 0; return; }
        place(b, s.px, s.py + 13);
        if (t < 12) {
            s.cast(Special + 7 + t/4, 2);
            return;
        }
        if (!s.ground) {
            s.move(0, 1280);
            s.cast(Special + 10, 2);
            return;
        }
        s.cast(Special + 11, 11);
        effect(s, b, s.px, s.py, Quake, 3, 4);
        for (int side : {-1, 1}) {
            auto* p = s.spawn(Triad, true, GroundBolt, s.px + 10*side, s.py + 6,
                              1260*side, 0, 130, Spark, 16, 16, 5);
            if (p) p->dir = side;
            piercing(p, 16);
        }
        // The initial ground pound reaches beyond the moving sparks.
        b.rx = 165;
        b.ry = 62;
        b.damage = 2;
        b.pierce = 1;
        // Remain live for this frame's native enemy pass.
        b.f = 1;
        b.life = t + 2;
        return;
    }
    if (b.kind == GroundBolt) {
        b.frame = Spark + (t / 2) % 4;
        // Walk the perimeter from floor to wall to ceiling.
        if (b.vx && s.solid(b.X() + b.dir * 13, b.Y())) {
            b.vx = 0;
            b.vy = b.a ? 1260 : -1260;
        } else if (b.vy && s.solid(b.X(), b.Y() + (b.vy < 0 ? -13 : 13))) {
            b.a ^= 1;
            b.dir = -b.dir;
            b.vx = 1260*b.dir;
            b.vy = 0;
        }
        advance(b);
        if (t % 4 == 0) effect(s, b, b.X(), b.Y(), Zap, 3, 2);
        return;
    }
    const int side=b.a,sign=b.b;
    // $01:9AEA, $9B05 and $9B34. Spread for 8 ticks, wait 30,
    // link for 38. Reuse each node slot (and its contact history) for
    // the corresponding $01:9D48 bolt, keeping all three in phase.
    if(b.kind==Node && t+1==b.life) {
        b.kind=Discharge;
        b.age=0;
        b.life=56;
        // $06:B980 indexes the velocity table at $06:E18E.
        b.vx=side*0x664;
        b.vy=sign*(side?0x4cc:-0x800);
        b.repeat=0;
    }
    if (b.kind==Discharge) {
        int t=b.age;
        if (t<18) {
            int extent=t<6?3:6;
            place(b,s.px+side*(46+7*extent),s.py+sign*(side?33+4*extent:-47-8*extent));
            b.rx=side?7*extent:7;
            b.ry=side?4*extent:8*extent;
        } else advance(b);
        b.frame=side?(t<6?ShortFork:Fork+((t/2)&1)):Fork+2;
        b.flipX=side<0;
        b.flipY=sign<0;
        return;
    }
    if (b.kind==Arc) {
        if (t<38) return;
        place(b,s.px+side*23,s.py+(side?-7:33)*sign);
        b.flipX=side>0;
        b.flipY=sign<0;
        b.frame=(side?Diagonal:Horizontal)+(t/2)%4;
        b.rx=side?23:45;
        b.ry=side?40:7;
        b.damage=2;
        return;
    }
    int k=std::min(t+1,8);
    place(b,s.px+side*46*k/8,s.py+sign*(side?33:-47)*k/8);
    b.frame=Ball+(t/2)%4;
}

// Reject the empty corners of a diagonal lightning segment.
inline bool lightningContact(const Bolt& b,int x,int y,int w,int h) {
    if ((b.kind!=Arc && b.kind!=Discharge) || !b.a)return true;
    if(!b.rx)return false;
    int slope=b.a*b.b;
    int x0=std::clamp(x-b.X()-5,-b.rx,b.rx),x1=std::clamp(x+w-b.X()+5,-b.rx,b.rx);
    int y0=b.Y()+slope*x0*b.ry/b.rx,y1=b.Y()+slope*x1*b.ry/b.rx;
    return std::min(y0,y1)<=y+h+5 && std::max(y0,y1)>=y-5;
}

inline void blades(Arsenal& s, Bolt& b) {
    if (b.kind == Boomerang) {
        b.frame = Disc + (b.age / 2) % 4;
        b.vx -= b.dir * 78;
        if (b.age < 31) b.vy += b.vy < 0 ? -15 : 15;
        b.flipY = b.vy > 0;
        advance(b);
        return;
    }
    // Extend in front of X, allow up/down steering, then reel back.
    if (s.weapon != Blade) { b.active = 0; return; }
    s.cast(Fire + 1, 2);
    b.dir = s.dir;
    if (b.age < 57) b.a = std::clamp(b.a + s.down - s.up, -16, 16);
    const int radius = 23 + std::min({b.age, b.life - b.age, 20}) * 4;
    const int dx = b.dir * radius * wave[(b.a+8)&31] / 256;
    const int dy = radius * wave[b.a&31] / 256;
    place(b, s.px + dx, s.py - 4 + dy);
    b.frame = Saw + (b.age < 8 ? b.age/2 : 4 + (b.age/2)%4);
    for (int r = 26; r < radius - 18; r += 13)
        effect(s, b, s.px + dx*r/radius, s.py - 4 + dy*r/radius,
               Link + ((r/13 + b.age/2) % 3), 1, 1);
}

inline void rays(Arsenal& s, Bolt& b) {
    if (b.kind == Pellet) {
        advance(b);
        b.frame = Pulse + (b.age < 2 ? b.age : 2 + b.age%3);
        if (s.solid(b.X(), b.Y())) {
            effect(s, b, b.X(), b.Y(), Flash, 2, 2);
            b.active = 0;
        }
        return;
    }
    if (b.kind == Salvo) {
        if (s.weapon != Ray) { b.active = 0; return; }
        if (b.age % 3) return;
        constexpr int slope[] = {0, -330, 275, -138, 124, -440, 390, 180, 0};
        s.cast(Fire + (b.age/3)%3, 3);
        s.spawn(Ray, false, Pellet, s.px + 30*s.dir, s.py - 4, 1610*s.dir,
                slope[b.age/3], 64, Pulse, 5, 5, 1);
        return;
    }
    if (b.age < 16) {
        if (!s.solid(b.X(), b.Y() - 12)) advance(b);
        b.frame = Projector + b.age/2;
        return;
    }
    b.frame = Projector + 8 + (b.age/2) % 5;
    if (b.age % 3 == 0) {
        // A deterministic permutation of all 32 directions also replays
        // identically on both co-op views.
        const int phase = (11*(b.age/3) + b.dir*5) & 31;
        s.spawn(Ray, true, Pellet, b.X(), b.Y(), wave[phase]*5,
                wave[(phase+8)&31]*5, 75, Pulse, 6, 6, 3);
    }
    if (b.age == b.life - 1) effect(s, b, b.X(), b.Y(), Flash, 4, 3);
}

inline void gravity(Arsenal& s, Bolt& b) {
    const int t = b.age, remain = b.life - t;
    if (t < 16) {
        b.frame = Pod + t/2;
        if (!s.solid(b.X()+b.vx/128, b.Y()+b.vy/128)) advance(b);
        return;
    }
    if (remain <= 12) {
        b.frame = Well + (remain - 1)/2;
        b.damage = 0;
        return;
    }
    if (t < 32) {
        b.frame = Well + (t - 16)/2;
        return;
    }
    if (b.charged) {
        b.frame = Invert + (remain < 24 ? 4 + (24 - remain)/4 : (t/4)%4);
    } else {
        b.frame = Well + 4 + (t/4)%4;
        b.rx = b.ry = 27;
        b.damage = 2;
    }
    for (int slot = 0; slot < 48; ++slot) {
        int x, y;
        if (!s.target(slot, x, y)) continue;
        if (b.charged) {
            if (std::abs(x - s.px) > 224 || std::abs(y - s.py) > 145) continue;
            if (!s.solid(x, y - 17)) s.nudge(slot, 0, -3);
            s.freeze(slot, 2);
        } else {
            int dx = b.X() - x, dy = b.Y() - y;
            if (std::abs(dx) > 120 || std::abs(dy) > 120 || dx*dx + dy*dy > 14400) continue;
            s.nudge(slot, std::clamp(dx, -2, 2), std::clamp(dy, -2, 2));
            s.freeze(slot, 2);
        }
    }
}

inline void dropIce(Bolt& b) {
    b.kind = Falling;
    b.frame = Seed;
    b.age = 0;
    b.life = 90;
    b.damage = 0;
    b.pierce = 1;
    b.vx = -240*b.dir;
    b.vy = -460;
}

inline void ice(Arsenal& s, Bolt& b) {
    switch (b.kind) {
    case Arrow:
        b.vx = std::clamp(b.vx + 56*b.dir, -1680, 1680);
        b.frame = Ice + std::min(4, b.age / 6);
        advance(b);
        if (s.solid(b.X() + 13*b.dir, b.Y())) dropIce(b);
        break;
    case Falling:
        b.frame = Seed + (b.age/3)%9;
        b.vy = std::min(1600, b.vy + 64);
        advance(b);
        if (b.vy > 0 && s.solid(b.X(), b.Y() + 5)) {
            b.kind = Trap;
            b.frame = Spike;
            b.y -= 11*256;
            b.age = 0;
            b.life = 158;
            b.rx = 18;
            b.ry = 13;
            b.damage = 3;
            b.pierce = 0;
        }
        break;
    case Trap:
        b.frame = Spike + std::min(4, b.age/4);
        if (b.age == b.life - 1) effect(s, b, b.X(), b.Y(), Shards, 4, 3);
        break;
    case FloatIce:
        if (!s.solid(b.X(), b.Y() - 26)) advance(b);
        b.frame = Block + std::min(3, b.age / 5);
        break;
    case ArmIce:
        if (s.weapon != Frost) { b.active = 0; break; }
        b.flipX = s.dir < 0;
        b.frame = Guard + (b.age < 12 ? b.age/2 : 6 + (b.age/3)%2);
        s.cast(Fire + 1, 2);
        s.shield(2);
        if (b.age == b.life - 1) effect(s, b, b.X(), b.Y(), Shards, 4, 3);
        break;
    }
}

inline void drill(Arsenal& s, Bolt& b) {
    if (b.kind == ArmDrill) {
        if (s.weapon != Fang) { b.active = 0; return; }
        b.flipX = s.dir < 0;
        b.frame = Auger + (b.age/2)%5;
        s.cast(Fire + 1, 2);
        s.shield(2);
        if (!s.ground && (s.left || s.right) && s.solid(s.px + s.dir*17, s.py))
            s.move(0, 0);
        return;
    }
    b.frame = Drill + (b.age > 19 ? 4 : 0) + (b.age/2)%4;
    if (b.age >= 14) b.vy = 0;
    if (b.b) {
        --b.b;
        b.vx = 52*b.dir;
    } else if (b.age >= 19) {
        b.vx = std::clamp(b.vx + 140*b.dir, -1630, 1630);
        if (b.age % 3 == 0)
            effect(s, b, b.X() - b.dir*15, b.Y(), Exhaust + (b.age/3)%4, 1, 3);
    }
    advance(b);
    if (s.solid(b.X() + 10*b.dir, b.Y())) {
        b.x -= b.vx;
        if (++b.c > 18) b.active = 0;
    }
}

inline void tick(Arsenal& s, Bolt& b) {
    if (b.kind == Animation) {
        b.frame = b.a + b.age/b.b;
        return;
    }
    switch (b.weapon) {
    case Acid:    acid(s, b); break;
    case Bomb:    parasite(s, b); break;
    case Triad:   lightning(s, b); break;
    case Blade:   blades(s, b); break;
    case Ray:     rays(s, b); break;
    case Gravity: gravity(s, b); break;
    case Frost:   ice(s, b); break;
    case Fang:    drill(s, b); break;
    }
}

inline void hit(Arsenal& s, Bolt& b, int slot, bool boss) {
    switch (b.kind) {
    case AcidBall:
        if (!b.charged) splash(s, b);
        break;
    case Sticky:
        b.pierce = 1;
        b.kind = Attached;
        b.age = 0;
        b.life = 50;
        b.damage = 0;
        b.a = slot;
        b.b = boss;
        if (!boss) s.freeze(slot, 47);
        break;
    case Bee:
    case Pellet:
        effect(s, b, b.X(), b.Y(), Flash, 3, 2);
        break;
    case Arrow:
        dropIce(b);
        break;
    case Trap:
    case ArmIce:
        if (!boss) s.freeze(slot, 24);
        effect(s, b, b.X(), b.Y(), Shards, 4, 2);
        break;
    case SmallDrill:
        b.b = 11;
        break;
    }
}

} // namespace x3
