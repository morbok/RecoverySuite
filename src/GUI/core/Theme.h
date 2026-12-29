#pragma once
#include <QString>

namespace recoverysuite::gui::core {

// Application-wide look: Fusion style, a light or dark palette and one shared
// style sheet. Widgets opt into variants through dynamic properties, e.g.
//   button->setProperty("role", "primary");   // accent-filled call to action
//   label->setProperty("role", "heading");    // page title
//   label->setProperty("role", "hint");       // secondary/muted text
//   label->setProperty("role", "notice");     // boxed safety note
class Theme {
public:
    enum class Mode { System, Light, Dark };

    // Applies the mode to the running QApplication. Safe to call repeatedly.
    static void apply(Mode mode);
    // Reads the saved choice (QSettings "ui/theme"), defaulting to System.
    static Mode saved();
    // Persists and applies.
    static void choose(Mode mode);
    // True when the palette currently in use is dark.
    static bool isDark();

    static QString name(Mode mode);
};

}
