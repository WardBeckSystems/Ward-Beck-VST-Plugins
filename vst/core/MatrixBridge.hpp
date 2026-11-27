#pragma once

#include <string>
#include <atomic>

namespace wbs::r6400 {

/**
 * @brief Abstract bridge interface for R6400 matrix routing and virtual field panel pub-sub.
 * Enables zero-dependency decoupling between DSP plugin processors and the embedded web server.
 */
class IMatrixController {
public:
    virtual ~IMatrixController() = default;
    virtual std::string getMatrixJson() = 0;
    virtual bool executeCommand(const std::string& cmdJson) = 0;
};

class MatrixBridge {
public:
    static void registerController(IMatrixController* ctrl) noexcept {
        s_controller.store(ctrl);
    }

    static void unregisterController(IMatrixController* ctrl) noexcept {
        IMatrixController* expected = ctrl;
        s_controller.compare_exchange_strong(expected, nullptr);
    }

    [[nodiscard]] static IMatrixController* getController() noexcept {
        return s_controller.load();
    }

    [[nodiscard]] static bool hasActiveController() noexcept {
        return s_controller.load() != nullptr;
    }

private:
    static inline std::atomic<IMatrixController*> s_controller{ nullptr };
};

} // namespace wbs::r6400
