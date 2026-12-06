#include "application_log.h"

#include <Windows.h>

#include <spdlog/logger.h>
#include <spdlog/pattern_formatter.h>
#include <spdlog/sinks/basic_file_sink.h>

#include <cctype>
#include <mutex>
#include <string>
#include <system_error>
#include <utility>

namespace world_architect::logging {
namespace {

class UppercaseLevel final : public spdlog::custom_flag_formatter {
    void format(const spdlog::details::log_msg &record, const std::tm &,
                spdlog::memory_buf_t &output) override {
        for (const auto character :
             spdlog::level::to_string_view(record.level)) {
            output.push_back(static_cast<char>(
                std::toupper(static_cast<unsigned char>(character))));
        }
    }

    std::unique_ptr<spdlog::custom_flag_formatter> clone() const override {
        return std::make_unique<UppercaseLevel>();
    }
};

std::unique_ptr<spdlog::formatter> logFormatter() {
    auto formatter = std::make_unique<spdlog::pattern_formatter>();
    formatter->add_flag<UppercaseLevel>('*').set_pattern(
        "%Y-%m-%dT%H:%M:%S.%e%z [%*] %v");
    return formatter;
}

void writeToWindowsDebugger(std::string_view line) {
    OutputDebugStringA(std::string(line).c_str());
}

class DebugSink final : public spdlog::sinks::base_sink<std::mutex> {
  public:
    explicit DebugSink(DebugOutput output) : output_(std::move(output)) {}

  private:
    void sink_it_(const spdlog::details::log_msg &record) override {
        spdlog::memory_buf_t line;
        formatter_->format(record, line);
        output_({line.data(), line.size()});
    }

    void flush_() override {}

    DebugOutput output_;
};

std::string_view diagnostic(LogFileError error) {
    switch (error) {
    case LogFileError::locateDirectory:
        return "operation=locate_log_directory outcome=failed";
    case LogFileError::createDirectory:
        return "operation=create_log_directory outcome=failed";
    case LogFileError::openFile:
        return "operation=open_log_file outcome=failed";
    }
    return "operation=initialize_log_file outcome=failed";
}

} // namespace

struct ApplicationLog::State {
    explicit State(DebugOutput output)
        : debugSink(std::make_shared<DebugSink>(
              output ? std::move(output) : writeToWindowsDebugger)),
          logger("world-architect", debugSink) {
        debugSink->set_formatter(logFormatter());
        logger.set_error_handler([debug = debugSink](const std::string &) {
            // spdlog's default error handler may include an exception's full
            // filename.
            spdlog::logger debugOnly("world-architect", debug);
            debugOnly.error(
                "[logging] operation=write_or_flush_log outcome=failed");
        });
    }

    std::shared_ptr<DebugSink> debugSink;
    spdlog::logger logger;
    std::optional<LogFileError> fileError;
};

ApplicationLog::ApplicationLog(const std::filesystem::path &directory,
                               DebugOutput debugOutput)
    : state_(std::make_unique<State>(std::move(debugOutput))) {
    if (directory.empty()) {
        state_->fileError = LogFileError::locateDirectory;
        return;
    }

    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error) {
        state_->fileError = LogFileError::createDirectory;
        return;
    }

    try {
        auto fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(
            (directory / L"WorldArchitect.log").native());
        fileSink->set_formatter(logFormatter());
        state_->logger.sinks().push_back(std::move(fileSink));
    } catch (const spdlog::spdlog_ex &) {
        state_->fileError = LogFileError::openFile;
    }
}

ApplicationLog::~ApplicationLog() = default;

std::optional<LogFileError> ApplicationLog::fileError() const {
    return state_->fileError;
}

void ApplicationLog::applicationStarted() {
    state_->logger.info("[app] Application started");
}

void ApplicationLog::applicationStopped() {
    state_->logger.info("[app] Application shut down normally");
    state_->logger.flush();
}

void ApplicationLog::recordError(LogFileError error) {
    state_->logger.error("[logging] {}", diagnostic(error));
}

} // namespace world_architect::logging
