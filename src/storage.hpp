#pragma once
#include <windows.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace gl {
namespace fs = std::filesystem;
constexpr uint32_t build = 1794606036;
constexpr int capacity = 100;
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

inline std::string header() { return "GarageLibre 1 " + std::to_string(build) + "\n"; }
inline std::string encode(const Fleet& fleet) {
    std::string out = header();
    for (const Car& c : fleet) {
        out += hex(c.model);
        for (auto part : c.parts) out += " " + hex(part);
        out += '\n';
    }
    return out + "#" + hex(checksum(out)) + "\n";
}

inline bool decode(std::string_view bytes, Fleet& fleet) {
    const auto tag = bytes.rfind('#');
    uint32_t expected = 0;
    if (tag == bytes.npos || bytes.back() != '\n' ||
        !parseHex(bytes.substr(tag + 1, bytes.size() - tag - 2), expected) ||
        checksum(bytes.substr(0, tag)) != expected) return false;
    bytes = bytes.substr(0, tag);
    const auto prefix = header();
    if (!bytes.starts_with(prefix)) return false;
    bytes.remove_prefix(prefix.size());
    Fleet parsed{};
    for (Car& car : parsed) {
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
    if (!bytes.empty()) return false;
    fleet = std::move(parsed);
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
    bool writable = false;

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
        bool ok = GetFileSizeEx(f, &size) && size.QuadPart > 0 && size.QuadPart <= 1024 * 1024;
        if (ok) {
            data.resize(size_t(size.QuadPart));
            ok = ReadFile(f, data.data(), DWORD(data.size()), &got, nullptr) && got == data.size();
        }
        CloseHandle(f);
        return ok ? Read::ok : Read::error;
    }
public:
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
public:
    bool recovered = false;
    const Car& operator[](int i) const { return fleet.at(i); }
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
        if (state == Read::ok && decode(data, fleet)) {
            original = std::move(data);
            writable = true;
            return;
        }
        auto previous = read(backup, data);
        recovered = previous == Read::ok && decode(data, fleet);
        writable = state == Read::missing && previous == Read::missing;
    }

    // Le verrou sérialise les écritures de deux instances. Une modification externe
    // ou un fichier illisible interdit toute réécriture jusqu'au rechargement.
    bool update(int i, Car replacement, Payment* payment = nullptr) {
        if (!writable || i < 0 || i >= capacity || replacement.parts.size() > maxParts ||
            (!replacement.model && !replacement.parts.empty()) ||
            std::find(replacement.parts.begin(), replacement.parts.end(), 0u) != replacement.parts.end()) return false;
        struct Lock {
            HANDLE h;
            ~Lock() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
        } lock{ CreateFileW((file.wstring() + L".lock").c_str(), GENERIC_WRITE | DELETE,
                            0, nullptr, OPEN_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, nullptr) };
        if (lock.h == INVALID_HANDLE_VALUE || (payment && (fleet[i].model || !replacement.model))) return false;
        std::string current;
        auto state = read(file, current);
        if (original ? (state != Read::ok || current != *original) : state != Read::missing) {
            writable = false;
            return false;
        }
        auto next = fleet;
        next[i] = std::move(replacement);
        auto bytes = encode(next);
        if (original && !atomicWrite(backup, *original)) return false;
        if (!atomicWrite(file, bytes, payment)) return false;
        original = std::move(bytes);
        fleet = std::move(next);
        return true;
    }
};
} // namespace gl
