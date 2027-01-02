// Adapted for Car Slots from ViceGaragePics 393870c, MIT, Copyright (c) 2026 ViceGarage.
// ---- The studio ----
constexpr uint64_t kPanel = 0x24C6D1CFA3E572F3ull;  // a plain door 9 x 4.8 m
// No lamps: the car is lit by our own sums (still.h). The game's lamps were dark or uneven for reasons not found, and as bright as the player's own view happened to be.
// Where the studio stands (2026-12-18): this far below the ground under the player. The detail is forced (hkWanted) and so is what the mirror may draw
// (volume.h), so the place no longer changes the picture. Not deeper: 300 and 600 m below the camera the game moved what we put there back up to the surface,
// right by the player, and the next move took the player down with it (08:49). 150 m below the camera held. Whatever is put is checked (stayed()).
constexpr float kDeep = 100, kShallower = 60, kBelowLeast = 40, kAwayMost = 200;  // the player's camera has to be this far in front of ours: the studio moves along before the picture would stop

struct Box3 { Vector3 lo, hi; };
Box3 sizeOf(uint64_t key) {  // only ever of a model that is loaded: asking for others froze the game
    alignas(16) Vector3 lo{}, hi{};
    nat::invoke<void>(0x2FAB58182347222Aull, key, reinterpret_cast<Any>(&lo), reinterpret_cast<Any>(&hi));
    return {lo, hi};
}
Vector3 turned(const Vector3& v, float pitch, float yaw) {
    const float y = v.y * std::cos(pitch) - v.z * std::sin(pitch), z = v.y * std::sin(pitch) + v.z * std::cos(pitch);
    return Vector3{v.x * std::cos(yaw) - y * std::sin(yaw), v.x * std::sin(yaw) + y * std::cos(yaw), z, 0};
}

// ---- Vehicles that don't fit into the room (trucks, buses, boats) ----
// They get no room but one wall behind them, square to the camera, as large as the picture needs, and the camera stands further back on the same line: `scale` times
// as far. Our own light only goes by the direction one looks from (still.h), so it stays the same. How far comes from the size of the vehicle's own model.
int g_layerWide = 1920, g_layerHigh = 1080;  // of the copies: the picture's shape, and how much of it the 16 points left free at its edge are
constexpr float kOut = 4.7376f, kUp = 1.4f, kLook = .7f;  // the camera at scale 1: from what it looks at, which is .7 m above the floor (still.h has the same)
constexpr float kMostScale = 9;
// Is a box of that size, its middle at `middle` above the floor, whole in the picture?
bool fits(const Vector3& size, float middle, float scale, float angle) {
    const float far_ = std::sqrt(2 * kOut * kOut + kUp * kUp), flat = kOut * std::sqrt(2.f) / far_, down = kUp / far_, h = std::sqrt(.5f);
    const float up = std::tan(angle * kPi / 360), side = up * g_layerWide / g_layerHigh, high = 1 - 40.f / g_layerHigh, wide = 1 - 40.f / g_layerWide;
    for (int i = 0; i < 8; i++) {
        const float x = (i & 1 ? .5f : -.5f) * size.x - kOut * scale, y = (i & 2 ? .5f : -.5f) * size.y - kOut * scale, z = middle + (i & 4 ? .5f : -.5f) * size.z - (kLook + kUp) * scale;
        const float ahead = -(x + y) * h * flat - z * down, right = (y - x) * h, over = -(x + y) * h * down + z * flat;
        if (ahead < .5f || std::fabs(right) > ahead * side * wide || std::fabs(over) > ahead * up * high) return false;
    }
    return true;
}

struct Studio {
    static constexpr int kMost = 160;
    alignas(16) Object parts[kMost][2] = {};
    alignas(16) Vehicle car[2] = {};
    Vector3 spot[kMost] = {};  // where each part stands in the room, and how it is turned
    float pitch[kMost] = {}, turn[kMost] = {};
    int n = 0;
    bool up = false;
    Vector3 mid{};
    float scale = 1;     // 1: the room; more: the wall, and the camera that many times as far away
    Vector3 carAt{};     // with the wall: where the car is, from the middle
    Vector3 carSize{};
    float wallAt = 0;    // how far behind the middle the wall is
    static constexpr float yaw = 0;  // never turned: our own light is worked out for a room that stands like this
    std::map<int, std::vector<uint8_t>> empty;  // the paint layer without a car, by the camera's angle (and place: view())
    int view(int angle) const { return angle + static_cast<int>(scale * 100 - 99.5f) * 1000; }
    std::map<int, still::Layer> emptyLayer;
    std::map<int, std::vector<uint8_t>> facing;  // and which way its surfaces face (still::outline)
    std::map<int, still::Layer> emptyFacing;

    Vector3 from(float x, float y, float z) const { return Vector3{mid.x + x * std::cos(yaw) - y * std::sin(yaw), mid.y + x * std::sin(yaw) + y * std::cos(yaw), mid.z + z, 0}; }
    Object add(uint64_t key, const Vector3& at) {
        const bool got = n < kMost && ::spawnObject(key, at, &parts[n][0]);
        if (!got || !parts[n][0].valid()) { checkShot(); return {}; }
        const Object o = parts[n++][0];
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(o, TRUE, TRUE), ENTITY::FREEZE_ENTITY_POSITION(o, TRUE), ENTITY::SET_ENTITY_COLLISION(o, FALSE, FALSE, FALSE);
        checkShot();
        return o;
    }
    void place(int i) const {
        const Object o = parts[i][0];
        ENTITY::FREEZE_ENTITY_POSITION(o, FALSE);
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(o, from(spot[i].x, spot[i].y, spot[i].z), FALSE, FALSE, FALSE, 0.f);
        ENTITY::SET_ENTITY_ROTATION(o, Vector3{pitch[i], 0, yaw + turn[i], 0}, 2, TRUE);
        ENTITY::FREEZE_ENTITY_POSITION(o, TRUE);
    }
    // The last part, so that its middle is at that place of the room.
    void put(const Box3& b, const Vector3& at, float p, float t) {
        const Vector3 c = turned(Vector3{(b.lo.x + b.hi.x) / 2, (b.lo.y + b.hi.y) / 2, (b.lo.z + b.hi.z) / 2, 0}, p, t);
        const int i = n - 1;
        spot[i] = Vector3{at.x - c.x, at.y - c.y, at.z - c.z, 0}, pitch[i] = p, turn[i] = t;
        place(i);
    }
    // depth below the ground under the player (kDeep). Neither the place nor the player's camera changes the picture any more: what the mirror may draw is
    // forced (volume.h), and so is the car's detail (hkWanted).
    Vector3 under(float depth = kDeep) const {
        const Ped me = PLAYER::PLAYER_PED_ID();
        const Vector3 p = ENTITY::GET_ENTITY_COORDS(me, FALSE);
        const float above = ENTITY::GET_ENTITY_HEIGHT_ABOVE_GROUND(me, FALSE);  // on a roof: the roof's height; the studio goes below the street
        return Vector3{p.x, p.y, p.z - (above > -5 && above < 600 ? above : 0) - depth, 0};
    }
    // A car the game makes below a water surface it puts on the surface (2026-12-18 09:3x: by the player's boat, and on the beach too: the sea's water reaches
    // under the beach). WATER::GET_WATER_HEIGHT_NO_WAVES(point, &height) says whether a point lies below water (tried at the beach: under the player yes, 100 m
    // inland no). So: below the player if that is dry, else the nearest dry place up to 120 m to the side; false when there is none.
    // skip: how many of them to pass by, because nothing could be seen in a studio there. When there are no more, the first one again.
    int skip = 0;
    bool dryPlace(float depth, Vector3& out) const {
        const Vector3 below = under(depth);
        int passed = 0;
        Vector3 first{};
        static const float kRing[] = {0, 40, 80, 120};
        for (const float r : kRing)
            for (int k = 0; k < (r ? 8 : 1); k++) {
                const float a = k * kPi / 4;
                const Vector3 at{below.x + r * std::cos(a), below.y + r * std::sin(a), below.z, 0};
                alignas(16) float h[4] = {};
                if (nat::invoke<bool>(0x5D9D3FC0230C96F5ull, at, reinterpret_cast<Any>(h))) continue;
                if (!passed) first = at;
                if (passed++ < skip) continue;
                out = at;
                return true;
            }
        return passed ? out = first, true : false;
    }
    // Did the game leave everything where it was put, and is the studio well below the player? false: something is wrong, said in the log.
    bool stayed(const char* when) const {
        const Vector3 me = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), FALSE);
        float moved = 0;
        for (int i = 0; i < n; i++) {
            const Vector3 a = ENTITY::GET_ENTITY_COORDS(parts[i][0], FALSE), b = from(spot[i].x, spot[i].y, spot[i].z);
            moved = (std::max)(moved, std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)));
        }
        if (car[0].valid()) {
            const Vector3 c = ENTITY::GET_ENTITY_COORDS(car[0], FALSE);
            if (scale > 1) moved = (std::max)(moved, std::hypot(c.x - mid.x - carAt.x, c.y - mid.y - carAt.y, c.z - mid.z - carAt.z));
            else moved = (std::max)(moved, (std::max)(std::hypot(c.x - mid.x, c.y - mid.y), std::fabs(c.z - mid.z - 1.5f) - 1.5f));  // the car: over the middle, 0 to 3 m up
        }
        const float below = me.z - mid.z;
        if (moved <= 1.f && below >= kBelowLeast) return true;
        logf("studio %s: NOT where it was put (moved %.1f m; %.0f m below the player)", when, moved, below);
        return false;
    }
    void aim() const {
        const float a = yaw + kPi / 4;  // from the corner at +x +y
        const Vector3 look = from(0, 0, kLook * scale);
        camera::aim(Vector3{look.x + 6.7f * scale * std::cos(a), look.y + 6.7f * scale * std::sin(a), look.z + kUp * scale, 0}, Vector3{look.x, look.y, look.z, 0});
    }
    // Everything to under the player again, the car too.
    // As near as the detail rule asks, but under everything: the game tells how far an object is above the ground, and for one below the ground how far the
    // ground is above it (60 m under the player on a roof 34 m up: -26.8). The roof of the studio is 4.4 m above its floor; the first panel's middle 2.15 m.
    Vector3 seen{};  // where the player's camera was when the studio was put here
    // To below the player; shallower when the game will not leave it at the usual depth. false: nowhere it stays.
    bool follow() {
        for (const float depth : {kDeep, kShallower}) {
            Vector3 to{};
            if (!dryPlace(depth, to)) { logf("studio: water everywhere near the player"); return false; }
            moveTo(to);
            for (int i = 0; i < 5; i++) camera::frame();
            if (!stayed("after a move")) continue;
            seen = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), FALSE);
            logf("studio %.0f m below the ground under the player, %.0f m below the player, %.0f m to the side", depth, seen.z - to.z, std::hypot(seen.x - to.x, seen.y - to.y));
            return true;
        }
        return false;
    }
    void moveTo(const Vector3& to) {
        const Vector3 was = mid;
        mid = to;
        for (int i = 0; i < n; i++) place(i);
        if (car[0].valid()) {
            const Vector3 c = ENTITY::GET_ENTITY_COORDS(car[0], FALSE);
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(car[0], Vector3{c.x - was.x + mid.x, c.y - was.y + mid.y, c.z - was.z + mid.z, 0}, FALSE, FALSE, FALSE, -1.0f);
            ENTITY::SET_ENTITY_HEADING(car[0], yaw);
        }
        aim();
    }
    void removeCar() {
        if (car[0].valid() && ENTITY::DOES_ENTITY_EXIST(car[0])) VEHICLE::DELETE_VEHICLE(reinterpret_cast<Any>(&car[0]));
        car[0] = {};
    }
    void forgetWalls() {  // and the narrow views: a copy can be over 30 MB
        for (auto i = empty.begin(); i != empty.end();)
            if (i->first >= 1000 || i->first < 36) emptyLayer.erase(i->first), emptyFacing.erase(i->first), facing.erase(i->first), i = empty.erase(i);
            else ++i;
    }
    void removeParts() {
        for (int i = 0; i < n; i++) if (ENTITY::DOES_ENTITY_EXIST(parts[i][0])) ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&parts[i][0]));
        n = 0;
    }
    void down() {
        removeCar(), removeParts(), forgetWalls();
        up = false, scale = 1;  // the empty studio's picture is kept: the studio looks the same wherever it stands, by its own light (2026-12-18)
    }
    bool build() {
        if (!car[0].valid()) mid = under();
        up = true;
        if (scale > 1) return buildWall();
        const Object first = add(kPanel, mid);
        if (!first.valid()) return logf("the game gave no panel"), false;
        const Box3 b = sizeOf(kPanel);
        const float w = b.hi.x - b.lo.x, h = b.hi.z - b.lo.z;
        int made = 0;
        const auto panel = [&](float x, float y, float z, float pitch, float turn) {
            const bool level = pitch != 0, high = z > 2.5f;
            const Object o = made ? add(kPanel, mid) : first;
            const float apart = 0.01f * (made % 11);  // no two in one plane: they would flicker where they overlap
            const Vector3 at = level ? Vector3{x, y, z + (high ? apart : -apart), 0} : turn != 0 ? Vector3{x + (x > 0 ? apart : -apart), y, z, 0} : Vector3{x, y + (y > 0 ? apart : -apart), z, 0};
            if (!o.valid()) return;
            put(b, at, pitch, turn), made++;
            (void)high;  // no panel can be stood on: a floor that could be carried the player along when the studio moved (2026-12-18 08:49)
        };
        // A room of 11 x 11 x 4.3 m. Every surface reaches past the next one, and a second layer behind it covers the first one's seams.
        const float in = 5.5f, top = 4.3f, out = 0.12f;
        for (float s : {-1.f, 1.f}) {
            for (float e : {-1.f, 1.f}) panel(e * 2.2f, s * in, 2.15f, 0, 0), panel(s * in, e * 2.2f, 2.15f, 0, kPi / 2);
            panel(0, s * (in + out), 2.15f, 0, 0), panel(s * (in + out), 0, 2.15f, 0, kPi / 2);
            panel(s * (w / 2 + 2), in + out, 2.15f, 0, 0), panel(s * (w / 2 + 2), -in - out, 2.15f, 0, 0);
            for (float k : {-1.f, 0.f, 1.f}) panel(s * 2.2f, k * 4.2f, 0, kPi / 2, 0), panel(s * 2.2f, k * 4.2f, top, kPi / 2, 0);
        }
        for (int k = 0; k < 4; k++)  // second layers of floor and roof, laid the other way
            for (float e : {-1.f, 1.f}) panel((k - 1.5f) * (h - 0.9f), e * 2.2f, -out, kPi / 2, kPi / 2), panel((k - 1.5f) * (h - 0.9f), e * 2.2f, top + out, kPi / 2, kPi / 2);
        logf("studio: %d panels", made);
        if (made <= 30 || !follow()) return down(), logf("studio taken down again"), false;
        aim();
        return true;
    }
    // The wall: as far behind the middle as the car reaches, a little larger than the picture there. The panels overlap, no two in one plane.
    float reach() const { return std::hypot(carSize.x, carSize.y) / 2 + carSize.z * .15f + 1; }
    bool buildWall() {
        const float flat = kOut * std::sqrt(2.f), far_ = std::hypot(flat, kUp), behind = wallAt = reach();
        const float high = 2 * std::tan(18 * kPi / 180) * (far_ * scale + behind) * 1.06f, wide = high * g_layerWide / g_layerHigh;
        const Vector3 ahead{-kOut / far_, -kOut / far_, -kUp / far_, 0}, right{-std::sqrt(.5f), std::sqrt(.5f), 0, 0};
        const Vector3 over{-kUp / far_ * std::sqrt(.5f), -kUp / far_ * std::sqrt(.5f), flat / far_, 0};
        Box3 b{};
        int across = 1, rows = 1;
        for (int i = 0; i < across * rows; i++) {
            if (!add(kPanel, mid).valid()) return down(), logf("the game gave no panel"), false;
            if (!i) {
                b = sizeOf(kPanel);
                across = static_cast<int>(std::ceil(wide / (b.hi.x - b.lo.x - .4f))), rows = static_cast<int>(std::ceil(high / (b.hi.z - b.lo.z - .4f)));
                if (across * rows > kMost) return down(), logf("the wall would need %d panels", across * rows), false;
            }
            const float r = (i % across - (across - 1) / 2.f) * (b.hi.x - b.lo.x - .4f), o = (i / across - (rows - 1) / 2.f) * (b.hi.z - b.lo.z - .4f), d = behind + .15f * (i % across % 2 + i / across % 2 * 2);
            put(b, Vector3{right.x * r + over.x * o + ahead.x * d, right.y * r + over.y * o + ahead.y * d, right.z * r + over.z * o + ahead.z * d + kLook * scale, 0}, -std::asin(kUp / far_), kPi * .75f);
        }
        logf("a wall of %d x %d panels, %.1f m behind the middle; the camera %.2f times as far away", across, rows, behind, scale);
        if (!follow()) return down(), logf("studio taken down again"), false;
        return true;
    }
    // The scale the car in the studio needs: 1 when it fits into the room as it always was.
    float needs() {
        const Box3 m = sizeOf(nat::invoke<uint64_t>(0x6DEF2C9A2589560Cull, car[0]));
        carSize = Vector3{m.hi.x - m.lo.x, m.hi.y - m.lo.y, m.hi.z - m.lo.z, 0};
        if (!(carSize.x > .1f && carSize.y > .1f && carSize.z > .1f && carSize.x < 100 && carSize.y < 100 && carSize.z < 100)) return carSize = {}, 1.f;
        if (fits(carSize, carSize.z / 2 + .07f, 1, 50) && carSize.y < 9.5f && carSize.x < 9.5f) return 1;
        return wallScale();
    }
    float wallScale() const {
        float s = 1.25f;
        while (s < kMostScale && !fits(carSize, kLook * s, s, 36)) s += .25f;
        return s;
    }
    // The camera's angle to begin with: narrower for small ones, a bicycle was a sixth of the picture.
    int lens() const {
        if (scale > 1 || !(carSize.z > 0)) return 36;
        for (const int angle : {14, 20, 28})
            if (fits(carSize, carSize.z / 2 + .07f, 1, static_cast<float>(angle))) return angle;
        return 36;
    }
    // Something reaches out of the picture at the top that the model's own size leaves out (a yacht's mast, 2026-12-22): room for one and a half times the length.
    float taller() { return carSize.z += carSize.y * 1.5f, wallScale(); }
    // Another scale, around the car that stands there.
    bool rebuild(float to) {
        removeParts();
        scale = to, forgetWalls();
        if (car[0].valid()) stand();
        return build();
    }
    // Stands the car on the floor in the middle, wheels straight, dark and silent. Before the wall: its middle in the middle of the picture.
    void stand() {
        const Vehicle v = car[0];
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, TRUE);
        VEHICLE::SET_VEHICLE_ENGINE_ON(v, FALSE, TRUE, FALSE), VEHICLE::SET_VEHICLE_LIGHTS(v, 1), VEHICLE::SET_VEHICLE_HANDBRAKE(v, TRUE);
        // Frozen at once (2026-12-18 09:3x): left free for 14 frames under the sea, the bike rose 101.75 m, up to the player's boat. Its height comes from its
        // model below, so the game's settling is not needed.
        ENTITY::FREEZE_ENTITY_POSITION(v, TRUE);
        ENTITY::SET_ENTITY_HEADING(v, yaw);
        camera::frame();
        const Vector3 c = ENTITY::GET_ENTITY_COORDS(v, FALSE);
        // So far down the game lets no car fall onto the floor: it stays where it was made, 0.8 m above the middle of the floor. For a lifted truck with big
        // wheels that is too low, the floor hid the lower part of its tyres and they were keyed out with it (the grey Caracara, 2026-12-18). So the car's own
        // model says how far its lowest point is below its middle, and that point goes onto the floor's top (half a panel's thickness above the floor's middle).
        const uint64_t model = nat::invoke<uint64_t>(0x6DEF2C9A2589560Cull, v);  // its 64-bit model key
        if (scale > 1) {
            const Box3 m = sizeOf(model);
            carAt = Vector3{-(m.lo.x + m.hi.x) / 2, -(m.lo.y + m.hi.y) / 2, kLook * scale - m.lo.z - carSize.z / 2, 0};
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(v, from(carAt.x, carAt.y, carAt.z), FALSE, FALSE, FALSE, -1.0f);
            ENTITY::SET_ENTITY_HEADING(v, yaw), VEHICLE::SET_VEHICLE_STEER_BIAS(v, 0.f);
            return logf("car of %.1f x %.1f x %.1f m before the wall", carSize.y, carSize.x, carSize.z);
        }
        const Box3 m = sizeOf(model), p = sizeOf(kPanel);
        const float floorTop = (p.hi.y - p.lo.y) / 2, lowest = m.lo.z;
        const bool sane = lowest < -0.2f && lowest > -3.f && floorTop >= 0 && floorTop < 0.5f;
        const float z = sane ? floorTop - lowest + 0.02f : (std::fabs(c.z - mid.z) < 1.8f ? c.z - mid.z : .6f);
        logf("car settled %.2f m from the middle, %.2f m up; its model reaches %.2f m below its middle and %.2f above, the floor's top is %.3f up: put %.2f m up%s",
             std::hypot(c.x - mid.x, c.y - mid.y), c.z - mid.z, -lowest, m.hi.z, floorTop, z, sane ? "" : " (the sizes looked wrong: as before)");
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(v, Vector3{mid.x, mid.y, mid.z + z, 0}, FALSE, FALSE, FALSE, -1.0f);
        ENTITY::SET_ENTITY_HEADING(v, yaw);
        VEHICLE::SET_VEHICLE_STEER_BIAS(v, 0.f);
    }
} g_studio;

bool playing() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    return me.valid() && yes(ENTITY::DOES_ENTITY_EXIST(me)) && !yes(DLC::GET_IS_LOADING_SCREEN_ACTIVE()) && yes(CAM::IS_SCREEN_FADED_IN());
}
float away() {
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), FALSE);
    return std::hypot(p.x - g_studio.mid.x, p.y - g_studio.mid.y);
}
// Before every photograph: the studio comes along when the player is far from it. g_moved counts the moves.
uint32_t g_moved = 0;
bool wellPlaced() {  // the player still above it, roughly: with the detail forced, the camera's place no longer matters
    const Vector3 me = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), FALSE);
    return std::hypot(me.x - g_studio.mid.x, me.y - g_studio.mid.y) < kAwayMost;
}
void comeAlong() {
    if (!g_studio.up || (wellPlaced() && g_studio.stayed("before a picture"))) return;
    g_moved++;
    if (!g_studio.follow()) g_studio.down(), logf("studio taken down");
}
// Frames of the studio as it is now, while it stays where it has to be. false: it had to move, or stands wrong.
bool freshFrames(int n) {
    const uint32_t moved = g_moved;
    for (int i = 0; i < n; i++) {
        camera::frame();
        if (!wellPlaced()) return g_moved++, false;
    }
    return moved == g_moved;
}
uint32_t sumOf(const still::Layer& l) {
    uint32_t sum = 0;
    for (int y = l.height / 8; y < l.height * 7 / 8; y += 40)
        for (int x = l.width / 8; x < l.width * 7 / 8; x += 40) sum = sum * 31 + l.at(x, y);
    return sum;
}
// High up in the air the studio would be too far below for a good picture.

still::Layer keep(const still::Layer& l, std::vector<uint8_t>& to) {
    to.assign(l.data, l.data + static_cast<size_t>(l.pitch) * l.height);
    return {to.data(), l.width, l.height, l.pitch};
}
void waitMs(int ms) { for (const uint64_t from = GetTickCount64(); GetTickCount64() - from < static_cast<uint64_t>(ms);) camera::frame(); }

// The empty studio's paint layer: what differs from it later is the car. First the picture has to be alive: with another angle of the camera it must change.
// An old picture taken for the empty studio would put the outline of whatever was in it into every still.
bool shootEmpty(int angle) {
    if (g_studio.emptyLayer.count(g_studio.view(angle))) return true;
    uint32_t sums[2] = {};
    const char* why = nullptr;
    for (int k = 0; k < 2 && !why; k++) {  // with another angle, then with this one
        comeAlong();
        camera::g_angle = static_cast<float>(k ? angle : angle == 36 ? 50 : 36);
        if (!freshFrames(12)) { why = "the studio would not stay behind the camera"; break; }
        if (!camera::copyLayers()) { why = "no copy of the layers"; break; }
        const still::Layer l = camera::layerOf(1);
        if (l.data) g_layerWide = l.width, g_layerHigh = l.height;
        if (!l.data) why = "the copy holds no picture";
        else if (!wellPlaced()) why = "the studio had to move";
        else if (k < 2 && (sums[k] = sumOf(l), k) && sums[0] == sums[1]) why = "the mirror's picture stands still";
        else if (k == 1) apart([&] { g_studio.emptyLayer[g_studio.view(angle)] = keep(l, g_studio.empty[g_studio.view(angle)]);
            if (const still::Layer f = camera::layerOf(2); f.data) g_studio.emptyFacing[g_studio.view(angle)] = keep(f, g_studio.facing[g_studio.view(angle)]); });
        camera::releaseLayers();
    }
    camera::g_angle = static_cast<float>(angle);
    if (why) logf("the empty studio: %s", why);
    return g_studio.emptyLayer.count(g_studio.view(angle)) != 0;
}

uint32_t g_lastSum = 0;
// The still of the car in the studio. When it doesn't come out, the empty studio is photographed anew where it stands now; too large for the view: with a wider one.
bool shoot(const Shot& c, std::vector<uint32_t>& pixels) {
    const auto emptyAgain = [&](int angle) {
        camera::g_angle = static_cast<float>(angle), g_studio.emptyLayer.erase(g_studio.view(angle));
        ENTITY::SET_ENTITY_VISIBLE(g_studio.car[0], FALSE), waitMs(700);
        const bool ok = shootEmpty(angle);
        ENTITY::SET_ENTITY_VISIBLE(g_studio.car[0], TRUE), waitMs(700);
        return ok;
    };
    int nothing = 0;  // so often there was no car to be seen
    bool roomAbove = false;  // made for something that reached out at the top
    for (int attempt = 0; attempt < 4; attempt++) {
        comeAlong();
        const int angle = static_cast<int>(camera::g_angle);
        const bool fresh = freshFrames(12);
        if (!camera::copyLayers()) return logf("no copy of the car"), false;
        const bool stayed = fresh && wellPlaced();
        still::Layers l{camera::layerOf(1), camera::layerOf(2), camera::layerOf(3), camera::layerOf(4), camera::layerOf(6), static_cast<float>(angle)};
        still::Result r;
        apart([&] { r = still::cut(l, g_studio.emptyLayer[g_studio.view(angle)], g_studio.emptyFacing[g_studio.view(angle)], kWidth, kHeight); });  // read where the card's copies are: they stay until released
        const still::Layer& paint = l.paint;
        if (!r.why && (r.car.x0 > paint.width * .45f || r.car.x1 < paint.width * .55f || (g_studio.scale <= 1 && angle >= 36 && (r.car.y0 > paint.height * .5f || r.car.y1 < paint.height * .5f)) || r.car.x0 < 16 || r.car.y0 < 16)) r.why = "not where the car stands";
        if (!r.why && !roomAbove && (r.car.x1 - r.car.x0 < paint.width / 6 || r.car.y1 - r.car.y0 < paint.height / 8)) r.why = "too small for a car";
        if (!stayed) r.why = "the studio had to move";
        const uint32_t sum = l.paint.data ? sumOf(l.paint) : 0;
        if (!r.why && sum == g_lastSum) r.why = "the same picture as the car before";  // an old one
        if (!r.why) g_lastSum = sum;
        camera::releaseLayers();
        if (!r.why && roomAbove && attempt < 3) {  // now its real height shows: from no further than that needs
            roomAbove = false;
            const float tall = static_cast<float>(r.car.y1 - r.car.y0) / paint.height * 2 * std::tan(18 * kPi / 180) * 6.845f * g_studio.scale * 1.05f, was = g_studio.carSize.z;
            g_studio.carSize.z = (std::min)(was, tall);
            const float to = g_studio.wallScale();
            if (to < g_studio.scale * .85f && g_studio.rebuild(to) && emptyAgain(36)) continue;
            if (!g_studio.up) return false;
        }
        if (!r.why) {
            logf("car %08X: picture from %d..%d x %d..%d, studio %.0f m to the side of the player", c.key, r.car.x0, r.car.x1, r.car.y0, r.car.y1, away());
            pixels = std::move(r.pixels);
            return true;
        }
        logf("car %08X: %s (%d..%d x %d..%d of %d x %d), studio %.0f m away, our mirror drawn %d", c.key, r.why, r.car.x0, r.car.x1, r.car.y0, r.car.y1, g_layerWide, g_layerHigh, away(), camera::drawing());
        // Four times nothing to be seen: something is wrong with this studio (seen 2026-12-25 with one that was set up while the save was still loading; it stood there for
        // every later try, and each failed the same way). It goes, and the next one stands somewhere else.
        if (strstr(r.why, "no car") && ++nothing == 4) return g_studio.skip = (g_studio.skip + 1) % 8, g_studio.down(), logf("nothing can be seen in this studio: the next one stands elsewhere"), false;
        const bool wider = strstr(r.why, "edge") || (g_studio.scale > 1 && r.car.x1 > r.car.x0 && (r.car.x0 < 16 || r.car.y0 < 16)) || (r.car.x1 > r.car.x0 && (r.car.x0 < 16 || r.car.y0 < 16) && r.car.x1 - r.car.x0 > paint.width / 3);
        // Not even with the wider angle, or already before the wall: from further away.
        const bool further = wider && (g_studio.scale > 1 || angle == 50);
        if (attempt < 3 && further) {
            const bool top = attempt == 0 && g_studio.scale > 1 && r.car.y0 < 16 && r.car.x0 >= 16 && r.car.x1 <= paint.width - 16 && r.car.y1 <= paint.height - 16;
            const float to = top ? g_studio.taller() : g_studio.scale * 1.25f;
            roomAbove = top;
            if (to > kMostScale || !g_studio.rebuild(to)) return false;
        }
        if (attempt < 3 && !emptyAgain(further ? 36 : wider ? 50 : angle)) return false;
    }
    return false;
}

void partsFromAfar() {
    const Vehicle v = g_studio.car[0];
    const int set = nat::invoke<int>(0xCCDFF9A55E50E9F7ull, FALSE);  // CREATE_ITEMSET
    if (!set) return;
    const int n = nat::invoke<int>(0xF9ACE1E1A64A83B4ull, ENTITY::GET_ENTITY_COORDS(v, FALSE), g_studio.reach() + 3, set, 3);  // _GET_ENTITIES_NEAR_POINT: objects
    for (int i = 0; i < n && i < 400; i++) {
        const Object o = nat::invoke<Object>(0xAFE31A23E7FECC6Dull, nat::invoke<int>(0xF05489EDD8A5D1D3ull, i, set));  // _GET_OBJECT_FROM_INDEXED_ITEM
        if (o.valid() && nat::invoke<BOOL>(0x6B68FAC1EAB5C3ADull, o, v)) nat::invoke<void>(0x58378840A04BF80Full, o, 2000);  // IS_ENTITY_ATTACHED_TO_ENTITY, SET_ENTITY_LOD_DIST
    }
    nat::invoke<void>(0xEFAB646D8ED43960ull, set);  // DESTROY_ITEMSET
}

// A car just made is not in the picture yet: it comes about a second later, and its last parts (spokes, a grille) some 0.1 s after it. Without looking for the car
// itself two copies of the empty studio passed for a car that had settled, and the photograph came right after it appeared, often without its spokes (B-082,
// 2026-12-28: a third of the cars in Tequila's native mode at 4K). So before the photograph: until the car can be seen, then kPartsMs for its parts, then copies of
// the paint layer until two show next to no change (an unchanged studio: under 0.008 of the samples), five at most.
constexpr uint64_t kPartsMs = 400, kSeenMs = 5000;
bool settled() {
    const int view = g_studio.view(static_cast<int>(camera::g_angle));
    const uint64_t began = GetTickCount64();
    uint64_t seen = 0;
    while (!seen && GetTickCount64() - began < kSeenMs) {
        if (!camera::copyLayers()) return false;
        bool there = false;
        const still::Layer paint = camera::layerOf(1), facing = camera::layerOf(2);
        apart([&] { there = still::carThere(paint, g_studio.emptyLayer[view], facing, g_studio.emptyFacing[view]); });
        camera::releaseLayers();
        if (there) seen = GetTickCount64();
        else waitMs(50);
    }
    if (seen) waitMs(static_cast<int>(kPartsMs));  // never seen: the photograph says what is wrong
    std::vector<uint32_t> last, now;
    int calm = 0, copies = 0;
    float change = -1;
    for (; copies < 5 && calm < 1; copies++) {
        partsFromAfar();  // each time: they come one after the other
        if (!camera::copyLayers()) return false;
        const still::Layer l = camera::layerOf(1);
        now.clear();
        if (l.data)
            for (int y = l.height / 8; y < l.height * 7 / 8; y += 16)
                for (int x = l.width / 8; x < l.width * 7 / 8; x += 16) now.push_back(l.at(x, y));
        camera::releaseLayers();
        if (now.empty()) return false;
        if (last.size() == now.size()) {
            size_t n = 0;
            for (size_t i = 0; i < now.size(); i++) n += still::differs(now[i], last[i]);
            change = static_cast<float>(n) / now.size();
            calm = change < 0.02f ? calm + 1 : 0;
        }
        last.swap(now);
        if (calm < 1) waitMs(400);  // was 900 while the studio followed the camera
    }
    if (seen) logf("car seen after %llu ms, settled after %d copies (last change %.4f)", static_cast<unsigned long long>(seen - began), copies, change);
    else logf("car not seen in %llu ms", static_cast<unsigned long long>(kSeenMs));
    return true;  // a car that keeps changing is photographed all the same
}

std::atomic<uint64_t> g_forced{0};
using Wanted = int (*)(uint64_t, uint64_t, float, float);
Wanted g_wanted = nullptr;
int hkWanted(uint64_t record, uint64_t object, float distance, float scale) { return object && object == g_forced ? 0 : g_wanted(record, object, distance, scale); }
