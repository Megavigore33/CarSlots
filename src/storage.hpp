#pragma once
#include <windows.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <optional>
#include <numeric>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace gl {
namespace fs = std::filesystem;
constexpr uint32_t build = 1794606036;
constexpr int legacyCapacity = 100;
constexpr int capacity = 200;
constexpr int favoriteCapacity = 50;
constexpr int maxParts = 1024;
struct Car {
    uint64_t model = 0;
    std::vector<uint32_t> parts;
    bool operator==(const Car&) const = default;
};
using Fleet = std::array<Car, capacity>;

template<typename T>
bool parseHex(std::string_view text, T& value) {
    auto result = std::from_chars(text.data(), text.data() + text.size(), value, 16);
    return !text.empty() && result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

inline std::string hex(uint64_t value) {
    char text[17];
    auto result = std::to_chars(text, text + sizeof text, value, 16);
    return {text, result.ptr};
}

// FNV-1a, pour repérer les écritures incomplètes ou les erreurs de copie.
inline uint32_t checksum(std::string_view data) {
    uint32_t value = 2166136261u;
    for (unsigned char c : data) value = (value ^ c) * 16777619u;
    return value;
}

// Les indices de la flotte sont permanents : le coffre, le parking et les
// exemplaires en jeu y restent rattachés, même pour deux voitures identiques.
struct Positions {
    std::array<int, capacity> general{};
    std::array<int, favoriteCapacity> favorites{};
    Positions() {
        std::iota(general.begin(), general.end(), 0);
        favorites.fill(-1);
    }
    bool operator==(const Positions&) const = default;
    void remove(int id) { std::replace(favorites.begin(), favorites.end(), id, -1); }
    std::string bytes() const {
        std::string data = "order";
        for (int id : general) data += " " + std::to_string(id + 1);
        data += "\nfavorites";
        for (int id : favorites) data += " " + std::to_string(id + 1);
        return data + "\n";
    }
    bool parse(std::string_view data, const Fleet& fleet) {
        std::istringstream stream{std::string(data)};
        std::array<bool, capacity> seen{};
        std::string key;
        if (!(stream >> key) || key != "order") return false;
        for (int& id : general) {
            if (!(stream >> id) || id < 1 || id > capacity) return false;
            if (seen[--id]) return false;
            seen[id] = true;
        }
        seen.fill(false);
        if (!(stream >> key) || key != "favorites") return false;
        for (int& id : favorites) {
            if (!(stream >> id) || id < 0 || id > capacity) return false;
            if (--id < 0) continue;
            if (!fleet[id].model || seen[id]) return false;
            seen[id] = true;
        }
        return data == bytes();
    }
};
inline std::string header(int version = 2) {
    return "GarageLibre " + std::to_string(version) + " " + std::to_string(build) + "\n";
}
inline std::string encode(const Fleet& fleet, const Positions& positions = {}) {
    std::string out = header();
    for (const Car& c : fleet) {
        out += hex(c.model);
        for (auto part : c.parts) out += " " + hex(part);
        out += '\n';
    }
    out += positions.bytes();
    return out + "#" + hex(checksum(out)) + "\n";
}

inline bool decode(std::string_view bytes, Fleet& fleet, Positions* layout = nullptr) {
    const auto tag = bytes.rfind('#');
    uint32_t expected = 0;
    if (tag == bytes.npos || bytes.back() != '\n' ||
        !parseHex(bytes.substr(tag + 1, bytes.size() - tag - 2), expected) ||
        checksum(bytes.substr(0, tag)) != expected) return false;
    bytes = bytes.substr(0, tag);
    const bool legacy = bytes.starts_with(header(1));
    const auto prefix = header(legacy ? 1 : 2);
    if (!bytes.starts_with(prefix)) return false;
    bytes.remove_prefix(prefix.size());
    Fleet parsed{};
    for (int i = 0; i < (legacy ? legacyCapacity : capacity); ++i) {
        auto& car = parsed[i];
        auto end = bytes.find('\n');
        if (end == bytes.npos) return false;
        auto line = bytes.substr(0, end);
        bytes.remove_prefix(end + 1);
        auto sep = line.find(' ');
        if (!parseHex(line.substr(0, sep), car.model)) return false;
        while (sep != line.npos) {
            line.remove_prefix(sep + 1);
            sep = line.find(' ');
            uint32_t part = 0;
            if (!car.model || car.parts.size() >= maxParts ||
                !parseHex(line.substr(0, sep), part) || !part) return false;
            car.parts.push_back(part);
        }
    }
    Positions positions;
    if (legacy ? !bytes.empty() : !positions.parse(bytes, parsed)) return false;
    fleet = std::move(parsed);
    if (layout) *layout = positions;
    return true;
}

// Les paiements n'interviennent qu'une fois le nouveau fichier écrit et vidé sur disque.
struct Payment {
    bool bank = false;
    bool unresolved = false;
    virtual bool debit() = 0;
    virtual void undo() = 0;
protected:
    ~Payment() = default;
};

class Store {
    fs::path file, backup;
    std::optional<std::string> original;
    Fleet fleet{};
    Positions positions;
    bool writable = false;

public:
    enum class Read { missing, error, ok };
    static Read read(const fs::path& path, std::string& data) {
        HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) {
            DWORD error = GetLastError();
            return error == ERROR_FILE_NOT_FOUND ? Read::missing : Read::error;
        }
        LARGE_INTEGER size{};
        DWORD got = 0;
        bool ok = GetFileSizeEx(f, &size) && size.QuadPart > 0 && size.QuadPart <= 2 * 1024 * 1024;
        if (ok) {
            data.resize(size_t(size.QuadPart));
            ok = ReadFile(f, data.data(), DWORD(data.size()), &got, nullptr) && got == data.size();
        }
        CloseHandle(f);
        return ok ? Read::ok : Read::error;
    }
    static bool atomicWrite(const fs::path& path, const std::string& data, Payment* payment = nullptr) {
        const bool bank = payment && payment->bank;
        if (bank && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
            // Écarter un fichier verrouillé avant d'envoyer un débit différé.
            HANDLE test = CreateFileW(path.c_str(), DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                      nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (test == INVALID_HANDLE_VALUE) return false;
            CloseHandle(test);
        }
        // Une transaction indécise laisse la fiche prête à récupérer. Ne jamais
        // écraser cette preuve ni lancer un deuxième débit à sa place.
        const fs::path tmp = path.wstring() + (bank ? L".buckme.pending" : L".tmp");
        HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, bank ? CREATE_NEW : CREATE_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        DWORD written = 0;
        bool ok = WriteFile(f, data.data(), DWORD(data.size()), &written, nullptr)
                  && written == data.size() && FlushFileBuffers(f);
        CloseHandle(f);
        if (ok && (!payment || payment->debit())) {
            if (MoveFileExW(tmp.c_str(), path.c_str(),
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
            if (payment) payment->undo();
        }
        if (!bank || !payment->unresolved) DeleteFileW(tmp.c_str());
        return false;
    }
    bool recovered = false;
    const Car& operator[](int i) const { return fleet.at(i); }
    int atPosition(int pos, bool favorites = false) const {
        return favorites ? positions.favorites.at(pos) : positions.general.at(pos);
    }
    int number(int id) const {
        auto& row = positions.general;
        return 1 + int(std::find(row.begin(), row.end(), id) - row.begin());
    }
    bool favorite(int id) const {
        auto& row = positions.favorites;
        return id >= 0 && std::find(row.begin(), row.end(), id) != row.end();
    }
    int favoriteCount() const {
        return favoriteCapacity - int(std::count(positions.favorites.begin(), positions.favorites.end(), -1));
    }
    bool canWrite() const { return writable; }
    int used() const {
        return int(std::count_if(fleet.begin(), fleet.end(), [](const Car& car){ return car.model != 0; }));
    }

    void open(const fs::path& dir) {
        *this = Store{};
        file = dir / L"vehicules.gl";
        backup = dir / L"vehicules.gl.bak";
        std::error_code ec;
        fs::create_directories(dir, ec);
        if (ec) return;
        std::string data;
        auto state = read(file, data);
        if (state == Read::ok && decode(data, fleet, &positions)) {
            original = std::move(data);
            writable = true;
            return;
        }
        auto previous = read(backup, data);
        recovered = previous == Read::ok && decode(data, fleet, &positions);
        writable = state == Read::missing && previous == Read::missing;
    }

    bool move(int from, int to, bool favorites) {
        const int size = favorites ? favoriteCapacity : capacity;
        if (!writable || from < 0 || to < 0 || from >= size || to >= size) return false;
        const int id = atPosition(from, favorites);
        if (id < 0 || !fleet[id].model) return false;
        if (from == to) return true;
        auto next = positions;
        if (favorites) std::swap(next.favorites[from], next.favorites[to]);
        else std::swap(next.general[from], next.general[to]);
        return commit(fleet, next);
    }
    bool setFavorite(int id, bool enabled, int destination = -1) {
        if (!writable || id < 0 || id >= capacity || !fleet[id].model) return false;
        auto next = positions;
        if (enabled) {
            if (favorite(id)) return false;
            auto& row = next.favorites;
            if (destination == -1) destination = int(std::find(row.begin(), row.end(), -1) - row.begin());
            if (destination < 0 || destination >= favoriteCapacity || row[destination] != -1) return false;
            row[destination] = id;
        } else next.remove(id);
        return commit(fleet, next);
    }
    bool update(int i, Car replacement, Payment* payment = nullptr, bool replaceVehicle = false) {
        if (!writable || i < 0 || i >= capacity || replacement.parts.size() > maxParts ||
            (!replacement.model && !replacement.parts.empty()) ||
            std::find(replacement.parts.begin(), replacement.parts.end(), 0u) != replacement.parts.end()
            || (payment && (fleet[i].model || !replacement.model))) return false;
        auto next = fleet;
        auto order = positions;
        if (replaceVehicle || replacement.model != fleet[i].model || !replacement.model) order.remove(i);
        next[i] = std::move(replacement);
        return commit(std::move(next), order, payment);
    }
private:
    // Une seule écriture atomique pour les fiches, l'ordre et les favoris.
    // Le verrou et la comparaison protègent aussi les changements d'ordre.
    bool commit(Fleet next, const Positions& order, Payment* payment = nullptr) {
        struct Lock {
            HANDLE h;
            ~Lock() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
        } lock{ CreateFileW((file.wstring() + L".lock").c_str(), GENERIC_WRITE | DELETE,
                            0, nullptr, OPEN_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, nullptr) };
        if (lock.h == INVALID_HANDLE_VALUE) return false;
        std::string current;
        auto state = read(file, current);
        if (original ? (state != Read::ok || current != *original) : state != Read::missing) {
            writable = false;
            return false;
        }
        auto bytes = encode(next, order);
        if (original && !atomicWrite(backup, *original)) return false;
        if (!atomicWrite(file, bytes, payment)) return false;
        original = std::move(bytes);
        fleet = std::move(next);
        positions = order;
        return true;
    }
};
} // namespace gl
