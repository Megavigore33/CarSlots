#pragma once
#include "storage.hpp"
#include <main.h>
#include <bit>

namespace gl::photos {
constexpr int width = 512, height = 256;
using Pixels = std::vector<uint32_t>;

// Separate cache from vehicules.gl. Compare the entire saved configuration,
// including the order in which the parts are fitted to a delivered copy.
inline std::string signature(const Car& car) {
    std::string key = "CSP1 512 256 " + hex(car.model);
    for (auto id : car.parts) key += " " + hex(id);
    return key + "\n";
}
inline fs::path file(const fs::path& folder, int id) {
    return folder / (std::to_wstring(id + 1) + L".csp");
}
inline bool save(const fs::path& folder, int id, const Car& car, const Pixels& pixels) {
    if (pixels.size() != width * height || !car.model || id < 0 || id >= capacity) return false;
    std::error_code ec;
    fs::create_directories(folder, ec);
    if (ec) return false;
    auto data = signature(car);
    data.append(reinterpret_cast<const char*>(pixels.data()), pixels.size() * sizeof(uint32_t));
    data += hex(checksum(data));
    return Store::atomicWrite(file(folder, id), data);
}
inline bool load(const fs::path& folder, int id, const Car& car, Pixels& pixels) {
    std::string data;
    if (Store::read(file(folder, id), data) != Store::Read::ok) return false;
    const auto head = signature(car);
    constexpr size_t bytes = width * height * sizeof(uint32_t);
    const size_t end = head.size() + bytes;
    if (!data.starts_with(head) || data.size() <= end || data.size() > end + 8 ||
        hex(checksum(std::string_view(data).substr(0, end))) != data.substr(end)) return false;
    pixels.resize(width * height);
    memcpy(pixels.data(), data.data() + head.size(), bytes);
    return true;
}

// Both ViceHook fibers run on the game's script thread. Only the most recent
// stable selection is queued. Jobs own a copy, never a reference across WAIT.
struct Queue {
    HMODULE module{};
    const Store* store{};
    fs::path folder;
    bool enabled = false, unavailable = false;
    int next = -1, running = -1;
    uint64_t revision = 0;
    std::array<uint64_t,capacity> retry{};
    void enable(bool value) {
        enabled = value;
        if (!value) next = -1;
    }
    bool valid(int id, const Car& car) const {
        return enabled && store && id >= 0 && id < capacity && (*store)[id] == car && car.model;
    }
    void request(int id, uint64_t now) {
        if (enabled && !unavailable && id >= 0 && id < capacity && id != running && now >= retry[id])
            next = id;
    }
};
inline Queue jobs;
inline Vehicle prop{};
void run();
void stop();

class Viewer {
    using Create = int (*)(const uint32_t*, int, int);
    using Update = BOOL (*)(int, const uint32_t*, int, int);
    Create create{};
    Update update{};
    int texture = -1, selected = -1;
    uint64_t seen = 0, since = 0;
    Car config;
    bool loaded = false, pending = false;
public:
    void init(HMODULE owner, const fs::path& folder, const Store& store) {
        jobs.module = owner;
        jobs.store = &store;
        jobs.folder = folder / L"photos";
        const auto dll = GetModuleHandleW(L"ViceHook.dll");
        if (dll) {
            create = std::bit_cast<Create>(GetProcAddress(dll,"createTextureFromPixels"));
            update = std::bit_cast<Update>(GetProcAddress(dll,"setTexturePixels"));
        }
        if (!create || !update) {
            jobs.unavailable = true;
            logLine("[GarageLibre] studio : textures dynamiques indisponibles");
        }
    }
    void close() { selected = -1; jobs.next = -1; }
    int get(int id, uint64_t now) {
        if (!jobs.enabled || !create || !update || id < 0 || id >= capacity ||
            !jobs.store || !(*jobs.store)[id].model) { close(); return -1; }
        const auto& car = (*jobs.store)[id];
        const bool changed = selected != id || config != car;
        if (changed || (!loaded && seen != jobs.revision)) {
            if (changed) { since = now; jobs.next = -1; }
            selected = id;
            seen = jobs.revision;
            config = car;
            loaded = pending = false;
            Pixels pixels;
            if (load(jobs.folder, id, car, pixels)) {
                if (texture < 0) texture = create(pixels.data(), width, height);
                else if (!update(texture,pixels.data(),width,height)) return -1;
                else pending = true; // updated pixels are visible next frame
                loaded = texture >= 0;
                if (loaded) logLine(("[GarageLibre] studio : vignette lue #" + std::to_string(id+1)).c_str());
            }
        }
        if (pending) { pending = false; return -1; }
        if (loaded) return texture;
        if (now - since >= 450) jobs.request(id, now);
        return -1;
    }
};
} // namespace gl::photos
