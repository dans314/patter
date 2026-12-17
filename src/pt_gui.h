/*
 * Patter - the plugin window (from Three's Company).
 *
 * The window is a web view showing gui/index.html (built into the plugin as pt_gui_html.h).
 * The page and the plugin talk through a Bridge:
 *   page -> plugin: short text messages ("ready", "set <id> <value>", "begin <id>", "end <id>", "pat ...",
 *                   "reset <id>", "learn <id>", "taps <ms> ...")
 *   plugin -> page: JavaScript to run, about 30 times a second ("tc.init({...})", "tc.upd({...})")
 * Only the web view itself is platform code: pt_gui_mac.mm (WKWebView) on macOS, pt_gui_win.cpp
 * (WebView2) on Windows. Elsewhere there is no window, and the host shows its own controls.
 */
#ifndef PATTER_GUI_H
#define PATTER_GUI_H

#include <string>

namespace tcgui
{
struct Bridge
{
    virtual ~Bridge() = default;
    virtual void onMessage(const char *msg) = 0; // from the page (main thread)
    virtual std::string poll() = 0;              // JavaScript for the page, or "" (main thread)
    virtual const char *html() = 0;              // the page
};

// PT_NO_WINDOW: a build without the web view (the test build run by run-tests.sh)
#if (defined(__APPLE__) || defined(_WIN32)) && !defined(PT_NO_WINDOW)
void *create(Bridge *b, int w, int h);
bool setParent(void *gui, void *parentNSView);
void setSize(void *gui, int w, int h);
void show(void *gui, bool on);
void destroy(void *gui);
std::string chooseFolder(void *gui, const std::string &start); // the system's folder picker; "" if cancelled
void reveal(const std::string &path);                          // opens a folder in Finder / Explorer
void openWeb(const std::string &url);                          // opens an https link in the default browser
bool screenRoom(int &w, int &h); // the room on the screen for a plugin window, less the host's title bar (points; pixels on Windows)
inline bool available() { return true; }
#else
inline void *create(Bridge *, int, int) { return nullptr; }
inline bool setParent(void *, void *) { return false; }
inline void setSize(void *, int, int) {}
inline void show(void *, bool) {}
inline void destroy(void *) {}
inline std::string chooseFolder(void *, const std::string &) { return std::string(); }
inline void reveal(const std::string &) {}
inline void openWeb(const std::string &) {}
inline bool screenRoom(int &, int &) { return false; }
inline bool available() { return false; }
#endif
} // namespace tcgui

#endif
