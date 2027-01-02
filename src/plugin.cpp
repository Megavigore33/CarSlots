#include "menu.hpp"

namespace {
HMODULE instance{};
gl::Menu menu;
bool ready = false;

void unload() {
    if (ready) menu.shutdown();
    ready = false;
}

void run() {
    try {
        gl::log("ViceHook=" + gl::hex(getHookVersion()) + " build=" + std::to_string(getGameVersion()));
        if (getGameVersion() != gl::build || getHookVersion() < 0x000D00) {
            gl::tell(gl::t(gl::T::Version));
        } else {
            std::wstring path(32768, L'\0');
            DWORD size = GetModuleFileNameW(instance, path.data(), DWORD(path.size()));
            if (size && size < path.size()) {
                path.resize(size);
                menu.init(gl::fs::path(path).parent_path(), instance);
                ready = true;
            } else gl::tell(gl::t(gl::T::Path));
        }
        while (ready) {
            menu.tick();
            WAIT(0);
        }
    } catch (const std::exception& e) {
        unload();
        logLine(e.what());
        showNotification(gl::t(gl::T::Disabled));
    }
    for (;;) WAIT(1000);
}
}

BOOL APIENTRY DllMain(HMODULE self, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        instance = self;
        scriptRegister(self, run);
        scriptRegisterAdditionalThread(self, gl::photos::run);
        keyboardHandlerRegister(gl::onKey);
        unloadHandlerRegister(self, unload);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(gl::onKey);
        scriptUnregister(self);
    }
    return TRUE;
}
