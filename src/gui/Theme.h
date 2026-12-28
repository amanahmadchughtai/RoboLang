// Look of the desktop program: colours, style sheet and icons drawn in code.
#pragma once

#include <QIcon>
#include <QString>

class QApplication;

namespace theme {

// Colours shared by the widgets that paint themselves.
constexpr const char* kNavy = "#14213d";
constexpr const char* kAccent = "#2563eb";
constexpr const char* kText = "#1e293b";
constexpr const char* kMuted = "#64748b";
constexpr const char* kBorder = "#dbe2ec";
constexpr const char* kSuccess = "#15803d";
constexpr const char* kError = "#c62828";
constexpr const char* kWarning = "#a85f00";

enum class Icon { Robot, New, Open, Save, Compile, Run, Pause, Step, Reset };

QIcon icon(Icon kind, const QString& colour);

void apply(QApplication& app);

} // namespace theme
