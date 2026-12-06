#pragma once

#include "application_log.h"

class QWidget;

namespace world_architect::app {

int runApplication(const std::filesystem::path &logDirectory,
                   logging::DebugOutput debugOutput = {});
void reportRecoverableError(logging::ApplicationLog &log, QWidget &parent,
                            logging::LogFileError error);

} // namespace world_architect::app
