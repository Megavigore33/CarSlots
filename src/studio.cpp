// Studio adapted from ViceGaragePics (393870c), MIT, Copyright (c) 2026 ViceGarage.
// The photo fiber never registers a car in the game or reads the phone's garage.
#include "game.hpp"
#include "photos.hpp"
#include <map>
#include <exception>
#pragma warning(push)
#pragma warning(disable: 4244 4267 4458 4706 4456 4100)
#include "../vendor/vicegaragepics/volume.h"

namespace {
struct Shot {
    unsigned key{};
    gl::Car car;
    Ped player{};
    uint64_t deadline{};
} shot;
struct Cancel {};
bool playing();
void checkShot() {
    if (GetTickCount64() > shot.deadline || !playing() || PLAYER::PLAYER_PED_ID() != shot.player ||
        !gl::photos::jobs.valid(static_cast<int>(shot.key)-1, shot.car)) throw Cancel{};
}
// ViceHook unload handlers cannot wait on threads. Keep CPU work on the
// photo fiber, with no outstanding job pointing at a game layer on unload.
template<class F> void apart(F work) { work(); }
#include "../vendor/vicegaragepics/studio.inl"
#pragma warning(pop)

// ViceGaragePics targets the mirror passes only. The general camera
// function cannot be hooked by MinHook in Suspect Native (0.40.1).
std::array<int,2> hooks{};
void detach() {
    camera::g_on = false;
    camera::g_drawing = false;
    if (camera::g_hooked) {
        camera::putBack();
        camera::g_hooked = false;
    }
    for (auto& handle : hooks) if (handle > 0) {
        hookRemove(handle);
        handle = 0;
    }
}
bool attach() {
    using namespace camera;
    if (g_hooked) return true;
    size_t size = 0;
    g_base = static_cast<uint8_t*>(getGameImage(&size));
    if (GetModuleHandleW(L"ViceGaragePics.asi")) {
        logf("ViceGaragePics already owns the mirror");
        return false;
    }
    if (getGameVersion() != kBuild || !g_base || size < 0xB06D000 ||
        !codeAsExpected() || !codeIs({0xD35050,6,0xC2BEDC9BE76D419Cull}) ||
        !camera::install()) return false;

    // The two optional detail improvements are independent of capture.
    // Older hosts may refuse one. Never disable the camera for this.
    if (codeIs(volume::kVolumeCode))
        hooks[0] = hookInstall(gl::photos::jobs.module, g_base + volume::kVolume,
            reinterpret_cast<void*>(volume::hkVolume),reinterpret_cast<void**>(&volume::g_volume),nullptr,0);
    if (codeIs({0x4E6F7B0,19,0x1721E682A2F2DB37ull}))
        hooks[1] = hookInstall(gl::photos::jobs.module, g_base + 0x4E6F7B0,
            reinterpret_cast<void*>(hkWanted),reinterpret_cast<void**>(&g_wanted),nullptr,0);
    logf("mirror ready, volume=%d detail=%d",hooks[0]>0,hooks[1]>0);
    return true;
}

bool pose() {
    auto& s = g_studio;
    auto& car = shot.car;
    Vehicle& v = s.car[0];
    if (!gl::game::vehicleModel(car.model)) return false;
    struct Model {
        uint64_t key;
        ~Model() { gl::game::release(key); }
    } model{car.model};
    gl::game::request(car.model);
    const auto until = GetTickCount64() + 5000;
    while (!gl::game::loaded(car.model) && GetTickCount64() < until) camera::frame();
    if (!gl::game::loaded(car.model) || !spawnVehicle(car.model,s.from(0,0,.8f),s.yaw,&v)) {
        logf("model unavailable for photo");
        return false;
    }
    gl::photos::prop = v;
    checkShot();
    if (!gl::game::matches(v, car.model)) return false;
    ENTITY::FREEZE_ENTITY_POSITION(v, TRUE);
    ENTITY::SET_ENTITY_COLLISION(v, FALSE, FALSE, FALSE);
    alignas(16) Vehicle ref = v;
    g_forced = game<uint64_t>(0xD35050, &ref);
    if (hooks[1] <= 0) vh::invoke<void>(0x58378840A04BF80Full,v,2000);
    std::vector<uint32_t> live;
    if (!gl::game::readParts(v,live)) return false;
    unsigned count = 0;
    for (auto part : car.parts) {
        if (gl::game::tracker(part) || std::find(live.begin(),live.end(),part) != live.end()) continue;
        addVehiclePart(v,part);
        if (++count % 6 == 0) camera::frame();
    }
    VEHICLE::SET_VEHICLE_DIRT_LEVEL(v,0.f);
    vh::invoke<void>(0x64F3F1110638A77Eull,v);
    waitMs(300);
    if (!gl::game::matches(v,car.model) || !gl::game::readParts(v,live)) return false;
    for (auto part : car.parts)
        if (!gl::game::tracker(part) && std::find(live.begin(),live.end(),part) == live.end()) {
            logf("missing part %X, keeping catalogue preview",part);
            return false;
        }
    logf("copy ready #%u, parts=%zu",shot.key,car.parts.size());
    const float needs = s.needs();
    s.stand();
    if (needs != s.scale || (needs > 1 && s.reach() > s.wallAt + .1f)) {
        ENTITY::SET_ENTITY_VISIBLE(v,FALSE);
        if (!s.rebuild(needs)) return false;
        waitMs(700);
        if (!shootEmpty(36)) return false;
        ENTITY::SET_ENTITY_VISIBLE(v,TRUE);
        waitMs(300);
    }
    const int angle = s.lens();
    if (angle != 36) {
        ENTITY::SET_ENTITY_VISIBLE(v,FALSE);
        waitMs(300);
        if (!shootEmpty(angle)) return false;
        camera::g_angle = float(angle);
        ENTITY::SET_ENTITY_VISIBLE(v,TRUE);
        waitMs(300);
    }
    return s.stayed("pose") && settled();
}

bool render(gl::photos::Pixels& pixels) {
    camera::hold();
    camera::g_angle = 36;
    // Building the scenery yields over many frames. Only enable the view
    // after build() has assigned the first complete camera matrix.
    if (!g_studio.build()) return false;
    camera::g_on = true;
    logf("studio ready, checking empty view");
    waitMs(2500);
    g_lastSum = 0;
    if (!shootEmpty(36)) return false;
    if (!pose()) return false;
    if (!shoot(shot,pixels)) return false;
    // still::cut outputs straight RGBA. ViceHook expects premultiplied BGRA.
    for (auto& c : pixels) {
        const auto a = c >> 24;
        const auto channel = [a](uint32_t n){return ((n & 255)*a + 127)/255;};
        c = (a<<24) | (channel(c)<<16) | (channel(c>>8)<<8) | channel(c>>16);
    }
    return true;
}
void clean() {
    camera::g_on = false;
    g_forced = 0;
    g_studio.down();
    gl::photos::prop = {};
    g_studio = Studio{};
}
} // namespace

inline void frame() {
    WAIT(0);
    checkShot();
}

namespace gl::photos {
void stop() {
    jobs.enable(false);
    if (camera::g_hooked) {
        clean();
        detach();
    }
    jobs.store = nullptr;
}
void run() {
    for (;;) {
        WAIT(0);
        if (!jobs.enabled || jobs.unavailable) {
            if (camera::g_hooked) detach();
            continue;
        }
        if (!jobs.store || jobs.next < 0 || !playing()) continue;
        int id = std::exchange(jobs.next,-1);
        const auto& car = (*jobs.store)[id];
        if (!car.model || !jobs.store->canWrite() || GetTickCount64() < jobs.retry[id]) continue;
        if (!attach()) {
            jobs.unavailable = true;
            logf("incompatible renderer or camera already in use, catalogue only");
            continue;
        }
        jobs.running = id;
        shot = {unsigned(id+1),car,PLAYER::PLAYER_PED_ID(),GetTickCount64()+60000};
        logf("start #%d", id+1);
        bool ok = false;
        try {
            Pixels pixels;
            if (render(pixels) && jobs.valid(id,shot.car)) ok = save(jobs.folder,id,shot.car,pixels);
        } catch (const Cancel&) { logf("cancelled #%d",id+1); }
        catch (...) { logf("exception #%d",id+1); jobs.unavailable = true; }
        if (camera::g_step == 2) camera::g_step = 3;
        for (int i=0; camera::g_step > 0 && i<60; ++i) {
            if (camera::g_step == 2) camera::g_step = 3;
            WAIT(0);
        }
        if (camera::g_step != 0 || camera::g_stopped) {
            logf("capture stopped, step=%d",int(camera::g_step));
            jobs.unavailable = true;
        }
        clean();
        jobs.running = -1;
        if (ok) {
            jobs.retry[id] = 0;
            ++jobs.revision;
        } else if (jobs.valid(id,shot.car)) jobs.retry[id] = GetTickCount64()+30000;
        logf("%s #%d",ok ? "saved" : "fallback", id+1);
    }
}
} // namespace gl::photos
