#include <services/base.hpp>
#include <services/service_manager.hpp>
#include <event/event_type.hpp>
#include <JuiceAgent/Logger.hpp>
#include <global.hpp>

#include <cstring>

namespace JuiceAgent {
namespace Services {

class BytecodeService : public IService {
public:
    const char* name() const override { return "BytecodeService"; }

    bool onInitialize() override {
        listen<BytecodeService, EventClassFileLoadHook>(
            &BytecodeService::captureBytecodes
        );

        listen<BytecodeService, EventClassFileLoadHook>(
            &BytecodeService::patchBytecodes
        );

        spdlog::info("[BytecodeService] Initialized");
        return true;
    }

    void onShutdown() override {
        unlistenAll();
        spdlog::info("[BytecodeService] Shutdown");
    }

private:
    void captureBytecodes(const EventClassFileLoadHook& e) {
        if (!e.name) return;

        // This handler runs for every class load; skip the map lookup (and the
        // temporary std::string it used to build) when nothing is requested.
        auto& store = BytecodeStore::getInstance();
        if (!store.hasPendingCapture()) return;

        const std::size_t len = store.tryCapture(e.name, e.classbytes, e.class_data_len);

        if (len > 0) {
            spdlog::info("[BytecodeService] Captured class: {} (length: {})",
                         e.name, len);
        }
    }

    void patchBytecodes(const EventClassFileLoadHook& e) {
        if (!e.name || !e.jvmti_env ||
            !e.new_class_data_len || !e.new_classbytes) {
            return;
        }

        auto& store = BytecodeStore::getInstance();
        if (!store.hasPendingPatch()) return;

        std::vector<unsigned char> bytes;
        if (!store.takePatch(e.name, bytes) || bytes.empty()) {
            return;
        }

        const jlong new_len = static_cast<jlong>(bytes.size());
        unsigned char* new_buf = nullptr;
        if (e.jvmti_env->Allocate(new_len, &new_buf) != JVMTI_ERROR_NONE) {
            // Put bytes back so a future hook can retry instead of losing the patch.
            store.putBackPatch(e.name, std::move(bytes));
            spdlog::error("[BytecodeService] Failed to allocate buffer for: {}", e.name);
            return;
        }

        std::memcpy(new_buf, bytes.data(), bytes.size());

        *e.new_class_data_len = static_cast<jint>(new_len);
        *e.new_classbytes = new_buf;

        spdlog::info("[BytecodeService] Patched class: {} (new length: {})",
                     e.name, new_len);
    }
};

}
}

JUICEAGENT_REGISTER_SERVICE(::JuiceAgent::Services::BytecodeService)
