#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string_view>

namespace world_architect::logging {

enum class LogFileError { locateDirectory, createDirectory, openFile };

using DebugOutput = std::function<void(std::string_view)>;

class ApplicationLog final {
  public:
    explicit ApplicationLog(const std::filesystem::path &directory,
                            DebugOutput debugOutput = {});
    ~ApplicationLog();

    [[nodiscard]] std::optional<LogFileError> fileError() const;
    void applicationStarted();
    void applicationStopped();
    void recordError(LogFileError error);

  private:
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace world_architect::logging
