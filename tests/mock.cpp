// Une DLL de test, utilisée exclusivement dans .build\sim.
#define VICEHOOK_BUILDING
#include "mock.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
Mock m;
uint64_t id = 0, args[32]{}, results[16]{};
size_t n = 0;
constexpr uint64_t ped = 23, original = 90, copy = 92;
void entity(uint64_t a) {
    results[0] = a;
    results[1] = a + 1;
}
}
VH_API Mock* mockState() { return &m; }
VH_API int worldGetAll(int kind, Entity* out, int cap) {
    assert(kind == 1 && cap > 0);
    ++m.parkingScans;
    if (!m.parkedAtHome) return 0;
    out[0] = {copy, copy + uint64_t(m.spawns)};
    return 1;
}
VH_API BOOL vehiclePlateGet(Vehicle, char* out, int cap) {
    if (!m.parkedAtHome) return FALSE;
    strcpy_s(out, cap, "FR3  8ZI");
    return TRUE;
}
VH_API void scriptRegister(HMODULE, void (*fn)()) { m.run = fn; }
VH_API void scriptUnregister(HMODULE) { m.run = nullptr; }
VH_API void unloadHandlerRegister(HMODULE, void (*fn)()) { m.unload = fn; }
VH_API void scriptWait(DWORD) {
    if (m.onWait) m.onWait();
    else SwitchToFiber(m.host);
}
VH_API void keyboardHandlerRegister(KeyboardHandler fn) { m.keyboard = fn; }
VH_API void keyboardHandlerUnregister(KeyboardHandler) { m.keyboard = nullptr; }
VH_API void blockGameKey(int vk) { if (vk == VK_GAMEPAD_X) m.blockX = true; if (vk == VK_GAMEPAD_Y) m.blockY = true; }
VH_API void blockGameInput(uint32_t) { m.locked = true; }
VH_API BOOL gameInView() { return m.inView; }
VH_API BOOL getPadState(VhPad* state) { state->buttons = m.padButtons; return m.connected; }
VH_API int getHookBuild(char* out, int cap) { strcpy_s(out, cap, "sim"); return 3; }
VH_API uint32_t getHookVersion() { return m.hook; }
VH_API uint32_t getGameVersion() { return m.version; }
VH_API void* getGameImage(size_t* size) { *size = 0; return nullptr; }
VH_API int getHookFeature(const char*) { return 1; }
VH_API void logLine(const char* line) { puts(line); }
VH_API void showNotification(const char* line) { strcpy_s(m.message, line); }
VH_API float getTextWidth(const char* text, float size) { return float(strlen(text)) * size * 0.29f; }
VH_API void drawText(const char* line, float x, float y, float size, uint32_t, int) {
    if (m.recording && m.phoneApp) {
        assert(x > 0 && x < 1 && y > 0 && size > 0 && y + size < 1);
        strcat_s(m.appText, line);
        strcat_s(m.appText, "\n");
        return;
    }
    if (m.recording) {
        assert(!strcmp(line, "Car Slots"));
        m.named = true;
        return;
    }
    strcat_s(m.screen, line);
    strcat_s(m.screen, "\n");
}
VH_API void drawRect(float x, float y, float w, float h, uint32_t color) {
    if (!m.recording) return;
    if (w == 1 && h == 1) {
        assert(x == 0 && y == 0 && (color & 0xFF) == 255);
        m.phoneApp = true;
    }
    assert(x >= 0 && y >= 0 && x + w <= 1 && y + h <= 1);
}
VH_API int createTexture(const char* path) {
    strcpy_s(m.imagePath, path);
    ++m.requests;
    return m.picture;
}
VH_API int thumbGet(const char* kind, const char* key, int size) {
    assert(strcmp(kind, "vehicle") == 0 && size == 384);
    strcpy_s(m.thumbKey, key);
    return m.thumb;
}
VH_API int createTextureFromPixels(const uint32_t* data, int w, int h) {
    if (w == 512 && h == 256) { m.photoPixel = data[0]; return 236; }
    assert(w == 128 && h == 128 && data && data[64*128+64]);
    return 235;
}
VH_API int textureSwapAdd(const char* file, uint64_t offset, uint32_t stored, uint32_t size, const void* data) {
    assert(!strcmp(file, "ttdb_ui.ttpf") && offset == 419528704 && stored == 11708 && size == 16384 && data);
    assert(!m.tileSwap && !m.swapped);
    if (m.noDirectStorage) return 0;
    return m.tileSwap = 77;
}
VH_API int textureSwapReads(int swap) { assert(swap == m.tileSwap); return 1; }
VH_API BOOL textureSwapRemove(int swap) { assert(swap == m.tileSwap); m.tileSwap = 0; return TRUE; }
VH_API void drawImage(int texture, float x, float y, float w, float h, float opacity) {
    if (m.recording && m.phoneApp) {
        assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= 1 && y + h <= 1 && opacity == 1);
        if (texture == 235) assert(w == 2 * h);
        else {
            assert(m.appPicture == -1 && texture >= 0 && (w == 4 * h || w == 2 * h));
            m.appPicture = texture;
        }
        return;
    }
    if (m.recording) {
        assert(texture == 235 && w == 78.f / 512 && h == 78.f / 1024 && opacity == 1);
        m.tileX = (x + w / 2) * 512;
        m.tileY = (y + h / 2) * 1024;
        ++m.tileDraws;
        return;
    }
    if (texture == 235) { assert(x < 0.1f && y < 0.2f); ++m.logoDraws; return; }
    assert(texture >= 0 && x > 0.374f && y > 0 && w > 0 && h == 0 && opacity == 1);
    m.drawn = texture;
}
VH_API BOOL memRead(const void* p, void* out, size_t size) { memcpy(out, p, size); return TRUE; }
VH_API BOOL nativeWatch(uint64_t event, NativeWatcher callback) {
    if (m.hook >= 0x001500 && (event != 0x0D8086C86FDC8EFCull || m.shopWatcher)) {
        m.shopWatcher = callback;
        return TRUE;
    }
    assert(event == 0x0D8086C86FDC8EFCull);
    m.watcher = callback;
    return TRUE;
}
VH_API BOOL phoneAppAdd(uint32_t tile, uint64_t icon) {
    assert(icon != 0 && tile != 0);
    if (!m.allowPhone) return FALSE;
    m.tile = tile;
    m.icon = icon;
    return TRUE;
}
VH_API int64_t moneyGet(int which) {
    assert(which == 0);
    ++m.reads;
    return m.money;
}
VH_API BOOL moneyAdd(int which, int64_t amount) {
    assert(which == 0 && amount != 0);
    if (amount < 0) {
        assert(m.money >= -amount);
        if (m.failPayment) return FALSE;
        ++m.charges;
    } else {
        if (m.failRefund) return FALSE;
        ++m.refunds;
    }
    m.money += amount;
    return TRUE;
}
VH_API int pictureDictionaryLoad(const char* dict) {
    assert(strcmp(dict, "carslots") == 0);
    return ++m.dictionaries > 1 ? 1 : 0;
}
VH_API BOOL uiPictureSwap(uint64_t key, const char* dict, const char* texture) {
    assert(key && key != m.icon && strcmp(dict, "carslots") == 0 && strcmp(texture, "app_icon_carslots") == 0);
    m.swapped = key;
    return TRUE;
}
VH_API void uiPictureRestore(uint64_t key) {
    assert(m.swapped == key);
    m.swapped = 0;
}
VH_API BOOL phoneAppRemove(uint32_t tile) { assert(m.tile == tile); m.tile = 0; return TRUE; }
VH_API int phoneAppShown(uint32_t tile) { return m.tile == tile ? m.shown : -1; }
VH_API BOOL phoneScreenOpen() { return m.phoneOpen; }
VH_API int phoneHomeApps(uint32_t* ids, int cap) {
    for (int i = 0; i < cap && i < m.stockApps; ++i)
        ids[i] = i == m.stockApps - 1 ? 0xA4FEB6F7u : uint32_t(i + 1);
    return m.stockApps;
}
VH_API int layerBegin(int layer) {
    assert(!m.recording && (m.layers ? layer == 73 : layer == 0));
    if (m.refuseLayer) return -1;
    m.phoneApp = false;
    m.appText[0] = 0;
    m.appPicture = -1;
    m.recording = true;
    m.named = false;
    m.tileX = m.tileY = -1;
    if (!layer) ++m.layers;
    return 73;
}
VH_API void layerEnd() {
    assert(m.recording && (m.named || m.tileX >= 0 || (m.phoneApp && strstr(m.appText, "Car Slots"))));
    m.recording = false;
}
VH_API BOOL phoneScreenShow(int layer) {
    assert(m.layers && !m.recording && (layer == 73 || (!layer && m.caption)));
    if (layer && m.refuseCaption) return FALSE;
    m.caption = layer;
    return TRUE;
}
VH_API void layerFree(int layer) {
    assert(m.layers && layer == 73 && !m.caption);
    --m.layers;
}
VH_API BOOL spawnVehicle(uint64_t key, Vector3 pos, float, Vehicle* out) {
    m.pos = pos;
    ++m.spawns;
    scriptWait(0);
    if (m.failSpawn) return FALSE;
    m.deleted = false;
    m.installed = 0;
    m.spawned = key;
    *out = {copy, copy + uint64_t(m.spawns)};
    return TRUE;
}
VH_API int getVehicleParts(Vehicle car, uint32_t* out, int cap) {
    assert(cap >= 5);
    if (m.unreadable) return -1;
    if (m.emptyParts) return 0;
    out[0] = m.reorder ? 0x103 : 0xFFFF4321;
    out[1] = m.reorder ? 0xFFFF4321 : 0x103;
    out[2] = m.modPart;
    int count = car.a == original ? 3 : 1 + m.installed;
    assert(count + m.extraParts + 2 <= cap);
    for (int i = 0; i < m.extraParts; ++i) out[count++] = 0x1000u + uint32_t(i);
    if (m.stockExtra) out[count++] = m.stockExtra;
    uint32_t part = car.a == original ? m.originalTracker : m.tracker;
    if (part) out[count++] = part;
    return count;
}
VH_API BOOL removeVehiclePart(Vehicle car, uint32_t part) {
    assert(car.a == copy && car.b == copy + uint64_t(m.spawns));
    if (part == m.tracker) {
        ++m.trackerRemovals;
        if (m.refuseRemoval) return FALSE;
        m.tracker = 0;
    }
    return TRUE;
}
VH_API BOOL addVehiclePart(Vehicle car, uint32_t part) {
    assert(car.a == copy && part >= 0x103 && part <= 0x105);
    if (part != 0x103) m.modPart = part;
    if (m.refusedPart && part == 0x104) return FALSE;
    ++m.installed;
    return TRUE;
}

VH_API void nativeInit(uint64_t code) { id = code; n = 0; }
VH_API void nativePush64(uint64_t cell) { assert(n < 32); args[n++] = cell; }
VH_API uint64_t* nativeCall() {
    memset(results, 0, sizeof results);
    switch (id) {
    case 0x6A8DA5B50C5DE432ull:
        assert(n == 2 && args[0] <= 2 && (args[1] == 0x43DBF61F || args[1] == 0x308588E6));
        results[0] = m.manualBack && args[1] == 0x308588E6 && args[0] == 2;
        break;
    case 0x045C4FA1175DA798ull:
        assert(n == 3 && args[0] <= 2 && args[1] == 0x43DBF61F && uint32_t(args[2]) == 0x3F800000);
        m.menuGroups |= 1u << unsigned(args[0]);
        ++m.menuWrites;
        results[0] = 1;
        break;
    case 0x005D10DBF313339Cull:
    case 0x184772FFFD0C6410ull: break;
    case 0x37FD10C1898043D5ull:
    case 0xA2198AE3A7ABEE4Bull: {
        const auto stat = reinterpret_cast<const uint32_t*>(args[0]);
        assert(n == 2 && stat[2] == 0x5B5EEFFE);
        if (stat[0] == 0x3a9437fc && stat[1] == 0xdd245b9c) {
            *reinterpret_cast<int*>(args[1]) = m.carsSold;
            results[0] = m.carsSold >= 0;
        } else {
            assert(stat[0] == 0xd5188146 && stat[1] == 0x45d2d4c4);
            *reinterpret_cast<int64_t*>(args[1]) = m.earnings;
            results[0] = m.earnings >= 0;
        }
        break;
    }
    case 0xCB9B2320262E3240ull:
    case 0x8E544E68210C0E4Full:
        assert(n == 3 && args[2] == 0x05C88851);
        results[0] = m.official || m.temporary;
        break;
    case 0x55B7A478431ADA8Full: {
        assert(n == 4 && args[2] && args[3]);
        if (m.unknownLink) break;
        auto* inv = reinterpret_cast<uint32_t*>(args[2]);
        auto* guid = reinterpret_cast<uint32_t*>(args[3]);
        *inv = m.official ? 0xC0000003u : (m.temporary ? UINT32_MAX : 0u);
        if (m.official) {
            guid[0] = 0x80000000u;
            guid[2] = 0x1234;
            guid[3] = 0x55667788;
        }
        break;
    }
    case 0x4292902F92D3BE57ull:
        assert(n == 3 && (args[2] == 0xD5287ECCu || args[2] == 0x41B6ED57u));
        results[0] = args[2] == 0xD5287ECCu ? (m.personalIcon ? 11 : 0) : (m.tempIcon ? 12 : 0);
        break;
    case 0xDEDA33888CCE42E0ull:
    case 0xD7CA5AE9D45F5198ull:
    case 0xEAFCEB0E8164EABFull:
    case 0x53852E42645E00E9ull:
        assert(n == 1 && args[0] == m.model);
        results[0] = !m.missingType && (id == 0x53852E42645E00E9ull ? !m.bike : m.bike);
        break;
    case 0x3BA6786D32DAC86Eull:
        assert(n == 2 && !m.official && args[0] == copy && m.inventory == -1);
        ++m.inventoryRequests;
        results[0] = true;
        break;
    case 0xE4281958371DFEECull:
        assert(n == 2 && !m.official);
        results[0] = uint32_t(m.inventory);
        break;
    case 0x966C9177B27F5C85ull:
        assert(n == 1 && args[0] == uint32_t(m.inventory));
        results[0] = true;
        break;
    case 0xB5AD4707FB5E74A2ull:
        assert(n == 1 && args[0] == uint32_t(m.inventory));
        results[0] = copy;
        results[1] = copy + uint64_t(m.spawns) + int(m.wrongOwner);
        break;
    case 0x1CBF7518D855D957ull: {
        assert(n == 3 && args[0] == uint32_t(m.inventory) && args[1] < 13);
        ++m.inventoryReads;
        if (args[1] == (m.schafter ? 0u : 4u)) {
            auto* guid = reinterpret_cast<uint32_t*>(args[2]);
            guid[0] = 0x80;
            guid[2] = 1;
            results[0] = true;
        }
        break;
    }
    case 0x3B546F7668FF1710ull:
    case 0xD4C7C4BB3265B7A0ull: {
        const bool root = id == 0x3B546F7668FF1710ull;
        assert(n == 4 && args[0] == uint32_t(m.inventory));
        if (!root && m.failChild) break;
        auto* parent = reinterpret_cast<const uint32_t*>(args[1]);
        auto* item = reinterpret_cast<uint32_t*>(args[root ? 2 : 3]);
        if (m.schafter) {
            // Schafter S, structures observées pour les emplacements 1 et 6.
            const uint32_t i = root ? 1 : parent[2] == 1 ? 2 + uint32_t(args[2])
                : parent[2] == 3 ? 4 : 5 + uint32_t(args[2]);
            constexpr uint32_t keys[] = {0, 0x4f31c2d3, 0x7a2bba25, 0x53511513, 0xf8b3aa4, 0x8f07f1c7, 0x961ede90};
            assert(i <= 6);
            item[0] = 0x80;
            item[2] = i;
            item[4] = keys[i];
            if (!root) memcpy(item + 5, parent, 16);
            constexpr uint32_t slots[]{0, 0xdea71bfa, 0x5ff915fb, 0x23c538be, 0x4161789e, 0xe2f17c38, 0xe2f17c38};
            item[9] = slots[i];
            item[12] = i == 6 ? 20u : 1u;
            item[14] = i == 1 ? 2u : i == 4 ? m.lootRows : uint32_t(i == 3 && m.items > 0);
            results[0] = true;
            break;
        }
        assert(parent[0] == 0x80 && (root ? args[3] : args[2]) == 0);
        item[0] = 0x80;
        item[2] = parent[2] + int(!root && !m.badChild);
        item[4] = 0xCA00 + item[2];
        if (!root) memcpy(item + 5, parent, 16);
        item[9] = 0xDEADBEEF;
        item[12] = item[2] == 3 ? 42 : 1;
        item[14] = item[2] <= uint32_t(m.items) ? 1 : 0;
        results[0] = true;
        break;
    }
    case 0xA3DF0FC3F6E71CA9ull:
        assert(n == 8 && !m.official && !m.inCar && !m.deleted && !m.rider && !m.driver);
        assert(!m.attached && !m.inside && args[0] == copy && args[1] == copy + uint64_t(m.spawns));
        memcpy(&m.pos, args + 2, sizeof m.pos);
        ++m.moves;
        break;
    case 0xF863094301664992ull:
        assert(n == 3 && (args[0] == 0 || args[0] == 2) && args[2] == 1);
        if (args[1] == 0x7C0162C0u || args[1] == 0xCEFD9220u) {
            m.disabledY |= (args[1] == 0x7C0162C0u ? 1 : 2) << int(args[0]);
            break;
        }
        assert(args[1] == 0xFBD7B3E6u || args[1] == 0x6DB8C62Fu);
        m.disabledX |= (args[1] == 0xFBD7B3E6u ? 1 : 2) << int(args[0]);
        break;
    case 0x397CA033246E825Aull: results[0] = m.lang; break;
    case 0x6471F11FF69D8A77ull: if (m.active) entity(m.switched ? ped + 10 : ped); break;
    case 0xD1F0E9882BD42914ull:
        results[0] = args[0] != 0 && (args[0] != copy || (!m.deleted && args[1] == copy + uint64_t(m.spawns)))
            && (args[0] != original || (!m.originalGone && args[1] == original + 1));
        break;
    case 0x6DEF2C9A2589560Cull: results[0] = args[0] == copy ? m.spawned : m.model; break;
    case 0xD21824F5CAB09D98ull: results[0] = args[0] == m.model; break;
    case 0xA03313B33C26950Bull: results[0] = args[0] == original || args[0] == copy; break;
    case 0xE2DA35F466854298ull: results[0] = m.inCar; break;
    case 0xE5D157829F6B52FEull:
        if (m.playerInCopy) { results[0] = copy; results[1] = copy + uint64_t(m.spawns); }
        else if (m.inCar) entity(original);
        break;
    case 0x8F49AC9944BF22DDull:
        assert(n == 3 && uint32_t(args[2]) == 0xffffffffu);
        if (args[0] == original && m.inCar && !m.playerInCopy) entity(m.passenger ? ped + 1 : ped);
        else if (args[0] == copy && m.playerInCopy) entity(ped);
        else if (m.driver) entity(ped + 2);
        break;
    case 0x5ACC207E04945AEFull: memcpy(results, &m.speed, 4); break;
    case 0x9DB903CF05D701C5ull: m.requested = args[0]; break;
    case 0x622A2E49ED7C4747ull: results[0] = m.loaded; break;
    case 0xD742B065B5269106ull: assert(m.requested == args[0]); ++m.releases; break;
    case 0x6C660BB25792A0F9ull: {
        Vector3 p = args[0] == copy ? m.pos : Vector3{10, 20, 31};
        memcpy(results, &p, sizeof p);
        break;
    }
    case 0x9D5FCC36F5C8DF0Eull: {
        assert(n == 2);
        ++m.requestsForGround;
        break;
    }
    case 0xD69AB11FF2A2EE6Aull: results[0] = m.onWheels; break;
    case 0x23CEEE22A1E33D17ull: results[0] = m.waiting; break;
    case 0xAD4630A3414E9FF6ull: results[0] = m.collisionLoaded; break;
    case 0xB68DFF497791C813ull: results[0] = args[0] == copy && m.airborne; break;
    case 0x5F709C16F2C4A451ull: memcpy(results, &m.aboveGround, 4); break;
    case 0xB24B442EEC7E6F09ull: results[0] = m.mission; break;
    case 0xF0BA562555D0522Cull: results[0] = m.collisionOff; break;
    case 0xF6BAC47309907DF6ull:
        assert(n == 5 && m.frozen && m.mission);
        m.collisionOff = !args[2];
        break;
    case 0x294E68AB82610485ull:
        if (args[2] || m.frozen) {
            assert(n == 3 && m.mission && ((m.visible && !m.collisionOff) || (args[2] && m.frozen)));
            m.frozen = !!args[2];
            break;
        }
        [[fallthrough]];
    case 0x09931CBB0403BB8Cull:
    case 0x5EF7C058F31248D7ull:
    case 0x0F1DF8CF8EFCEE52ull:
    case 0x91692E90E3664484ull: {
        assert(args[0] == copy && args[1] == copy + uint64_t(m.spawns));
        assert(!m.deleted && !m.attached && !m.driver && !m.rider && !m.playerInCopy);
        assert(!m.onWheels && !m.inside && m.visible && !m.waiting && m.collisionLoaded);
        if (id == 0x294E68AB82610485ull) {
            assert(n == 3 && !args[2]);
            ++m.releasesOfPosition;
        } else if (id == 0x09931CBB0403BB8Cull) {
            assert(n == 3 && args[2] == 1 && m.releasesOfPosition > m.dynamic);
            ++m.dynamic;
        } else if (id == 0x5EF7C058F31248D7ull) {
            assert(n == 3 && args[2] == 1 && m.dynamic > m.gravity);
            ++m.gravity;
        } else if (id == 0x0F1DF8CF8EFCEE52ull) {
            assert(n == 2 && m.gravity > m.wakes);
            ++m.wakes;
        } else {
            assert(n == 4 && !args[2] && m.wakes == 2);
            memcpy(&m.verticalSpeed, args + 3, 4);
            ++m.nudges;
        }
        break;
    }
    case 0x4F1ED7B7E7660CD7ull: {
        assert(n == 4);
        float d[4];
        memcpy(d, args + 2, sizeof d);
        Vector3 pos{10 + d[0], 20 + d[1], 31};
        memcpy(results, &pos, sizeof pos);
        break;
    }
    case 0x9CE61954D5D63565ull: {
        float z;
        memcpy(&z, args + 1, 4);
        ++m.probes;
        *reinterpret_cast<float*>(args[2]) = m.ground;
        auto normal = reinterpret_cast<float*>(args[3]);
        normal[1] = -m.grade;
        normal[2] = 1.f;
        results[0] = !m.noGround && (!m.highProbeOnly || z > 900);
        break;
    }
    case 0xBC7CEFEA7DA35C12ull: {
        float radius;
        memcpy(&radius, args + 2, 4);
        if (!m.firstProbe) memcpy(&m.firstProbe, args + 1, 4);
        assert(radius < 1.5f && args[4] && args[5]);
        results[0] = m.full || m.occupied > 0;
        if (m.occupied > 0) --m.occupied;
        break;
    }
    case 0x12C6863A44A5C057ull: assert(args[0] == copy); m.owned = args[2] == 1; break;
    case 0x200DA36593CD037Eull: assert(args[0] == copy); m.clean = args[2] == 0; break;
    case 0xBAF45734DD937C4Eull:
        assert(args[0] == copy && n == 3);
        if (args[2] == m.tracker && !m.refuseRemoval) {
            ++m.trackerRemovals;
            m.tracker = 0;
        }
        break;
    case 0x8832864DA60C0E9Aull: results[0] = m.rider; break;
    case 0x355B131B1FAD3E4Eull: results[0] = !m.driver; break;
    case 0x40A63F48119529C5ull: results[0] = m.attached; break;
    case 0xA89B909E4BE89767ull: results[0] = m.inside; break;
    case 0x805BFB3500369134ull: results[0] = args[0] == original || m.visible; break;
    case 0x7D0DA88AD501AD08ull: results[0] = m.phoneTask; break;
    case 0xF7D1A79123E63D77ull:
        m.mission = true;
        assert((args[0] == copy && args[1] == copy + uint64_t(m.spawns))
            || (args[0] == original && args[1] == original + 1));
        break;
    case 0x73B58F071DF56F62ull: {
        assert(n == 1);
        auto* v = reinterpret_cast<Vehicle*>(args[0]);
        const bool source = v->a == original;
        assert(source ? v->b == original + 1 : v->a == copy && v->b == copy + uint64_t(m.spawns));
        assert(!m.driver && !m.rider && !m.inside && !m.attached && std::abs(m.speed) <= 0.5f);
        assert(source ? !m.originalGone && (!m.inCar || m.playerInCopy) : !m.playerInCopy && !m.deleted);
        ++m.deleteCalls;
        if (!m.refuseDelete) (source ? m.originalGone : m.deleted) = true;
        *v = {};
        break;
    }
    case 0x37B27ED0E86B4B03ull:
        assert(args[0] == copy && (args[2] || (m.mission && m.frozen && m.collisionOff)));
        m.visible = args[2] || m.refuseHide;
        break;
    case 0xFE1F80AD8D9CCCDAull:
    case 0xF8A2AA2669087595ull:
    case 0xE0EF4FFB6A7C23C7ull:
    case 0xEF7185CF3B34C7C6ull: assert(args[0] == copy); break;
    case 0x20D007B80AB8D37Full: results[0] = m.faded; break;
    case 0x18AFB44582A4E077ull:
    case 0x53BB98DC221A3EDAull:
    case 0x91D0AAF83DCF226Aull: break;
    default: assert(false && "native inconnue");
    }
    return results;
}

VH_API void scriptRegisterAdditionalThread(HMODULE, void (*)()) {}
VH_API BOOL spawnObject(uint64_t, Vector3, Object*) { return FALSE; }
VH_API int hookInstall(HMODULE, void*, void*, void**, const void*, int) { return 0; }
VH_API BOOL hookRemove(int) { return FALSE; }

VH_API BOOL setTexturePixels(int handle,const uint32_t* pixels,int w,int h) {
    assert(handle == 236 && w == 512 && h == 256);
    m.photoPixel = pixels[0];
    ++m.photoUpdates;
    return TRUE;
}
