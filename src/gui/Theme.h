// Look of the desktop program: colours, style sheet and icons drawn in code.
#pragma once

#include <QIcon>
#include <QPixmap>
#include <QString>

class QApplication;

namespace theme {

// Colours of the slides and the poster: dark grey, orange and white.
constexpr const char* kAccent = "#d9531e";
constexpr const char* kText = "#f4f5f8";
constexpr const char* kMuted = "#a9adb7";
constexpr const char* kBorder = "#3b3e46";
constexpr const char* kSuccess = "#5fd39a";
constexpr const char* kError = "#ff7a6e";
constexpr const char* kWarning = "#ffc24d";

enum class Icon { New, Open, Save, Compile, Run, Pause, Step, Reset };

QIcon icon(Icon kind, const QString& colour);

QPixmap picture(const QString& name);  // a file from the images folder

void apply(QApplication& app);

} // namespace theme
