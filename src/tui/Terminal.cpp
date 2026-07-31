#include "zipx/tui/Terminal.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <cstdio>

// Windows-specific includes for TTY detection and ANSI enabling
#if defined(_WIN32) || defined(_WIN64)
#   include <io.h>
#   include <windows.h>
#   define IS_TTY() (_isatty(_fileno(stdout)) != 0)
#else
#   include <unistd.h>
#   define IS_TTY() (isatty(fileno(stdout)) != 0)
#endif

namespace zipx::tui {

namespace {
    std::string repeatString(const std::string& pattern, size_t count) {
        std::string result;
        result.reserve(pattern.size() * count);
        for (size_t i = 0; i < count; ++i) {
            result += pattern;
        }
        return result;
    }

    bool enableAnsiOnWindows() {
#if defined(_WIN32) || defined(_WIN64)
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut == INVALID_HANDLE_VALUE) return false;
        DWORD dwMode = 0;
        if (!GetConsoleMode(hOut, &dwMode)) return false;
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        return SetConsoleMode(hOut, dwMode) != 0;
#else
        return true;
#endif
    }

    const bool s_ansiEnabled = enableAnsiOnWindows();
} // anonymous namespace

bool Terminal::isTTY() {
    return IS_TTY();
}

const char* Terminal::ansi(const char* code) {
    return (isTTY() && s_ansiEnabled) ? code : "";
}

void Terminal::clearScreen() {
    if (isTTY()) std::cout << "\033[2J\033[H";
}

void Terminal::moveCursorUp(int lines) {
    if (isTTY()) std::cout << "\033[" << lines << "A";
}

void Terminal::hideCursor() {
    if (isTTY()) std::cout << "\033[?25l";
}

void Terminal::showCursor() {
    if (isTTY()) std::cout << "\033[?25h";
}

void Terminal::printBanner() {
    const int W = 36;
    const std::string title = " ZipX File Compressor ";
    int pad   = (W - static_cast<int>(title.size())) / 2;
    int rpad  = W - pad - static_cast<int>(title.size());
    if (pad < 0) pad = 0;
    if (rpad < 0) rpad = 0;

    std::cout << "\n"
              << ansi(Color::Cyan) << ansi(Color::Bold)
              << "  \u2554" << repeatString("\u2550", static_cast<size_t>(W)) << "\u2557\n"
              << "  \u2551" << std::string(static_cast<size_t>(pad), ' ') << title
                            << std::string(static_cast<size_t>(rpad), ' ') << "\u2551\n"
              << "  \u255a" << repeatString("\u2550", static_cast<size_t>(W)) << "\u255d\n"
              << ansi(Color::Reset) << "\n";
}

void Terminal::printMenu(std::string_view /*title*/,
                          const std::vector<std::string>& items) {
    const int W = 36;
    std::cout << ansi(Color::Cyan)
              << "  \u250c" << repeatString("\u2500", static_cast<size_t>(W)) << "\u2510\n"
              << ansi(Color::Reset);

    for (size_t i = 0; i < items.size(); ++i) {
        std::string numStr = "  " + std::to_string(i + 1) + ".  ";
        std::string content = numStr + items[i];
        int pad = W - static_cast<int>(content.size()) - 2;
        if (pad < 0) pad = 0;

        std::cout << ansi(Color::Cyan) << "  \u2502 " << ansi(Color::Reset)
                  << ansi(Color::Bold) << ansi(Color::Yellow)
                  << std::to_string(i + 1) << ". " << ansi(Color::Reset)
                  << ansi(Color::BrWhite) << items[i] << ansi(Color::Reset)
                  << std::string(static_cast<size_t>(pad), ' ')
                  << ansi(Color::Cyan) << "\u2502\n" << ansi(Color::Reset);
    }

    std::cout << ansi(Color::Cyan)
              << "  \u2514" << repeatString("\u2500", static_cast<size_t>(W)) << "\u2518\n"
              << ansi(Color::Reset) << "\n";
}

int Terminal::promptChoice(std::string_view prompt, int minVal, int maxVal) {
    while (true) {
        std::cout << ansi(Color::Green) << ansi(Color::Bold)
                  << "  » " << ansi(Color::Reset)
                  << ansi(Color::BrWhite) << prompt << " [" << minVal << "-"
                  << maxVal << "]: " << ansi(Color::Yellow);

        std::string line;
        if (!std::getline(std::cin, line)) return minVal;
        std::cout << ansi(Color::Reset);

        if (line.empty()) {
            printError("Please enter a number.");
            continue;
        }

        try {
            size_t pos = 0;
            int val = std::stoi(line, &pos);
            if (pos != line.size()) throw std::invalid_argument("trailing chars");
            if (val < minVal || val > maxVal) {
                printError("Invalid choice. Enter a number between "
                           + std::to_string(minVal) + " and "
                           + std::to_string(maxVal) + ".");
                continue;
            }
            return val;
        } catch (...) {
            printError("\"" + line + "\" is not a valid number. Please try again.");
        }
    }
}

std::string Terminal::promptString(std::string_view prompt) {
    while (true) {
        std::cout << ansi(Color::Green) << ansi(Color::Bold)
                  << "  » " << ansi(Color::Reset)
                  << ansi(Color::BrWhite) << prompt << ": "
                  << ansi(Color::Yellow);

        std::string line;
        if (!std::getline(std::cin, line)) return "";
        std::cout << ansi(Color::Reset);

        size_t start = line.find_first_not_of(" \t\r\n");
        size_t end   = line.find_last_not_of(" \t\r\n");
        if (start == std::string::npos) {
            printError("Input cannot be empty. Please try again.");
            continue;
        }
        return line.substr(start, end - start + 1);
    }
}

std::string Terminal::promptOptional(std::string_view prompt,
                                     std::string_view defaultVal) {
    std::cout << ansi(Color::Green) << ansi(Color::Bold)
              << "  » " << ansi(Color::Reset)
              << ansi(Color::BrWhite) << prompt
              << ansi(Color::Dim) << " [default: " << defaultVal << "]"
              << ansi(Color::BrWhite) << ": "
              << ansi(Color::Yellow);

    std::string line;
    if (!std::getline(std::cin, line)) return std::string(defaultVal);
    std::cout << ansi(Color::Reset);

    size_t start = line.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return std::string(defaultVal);
    size_t end = line.find_last_not_of(" \t\r\n");
    return line.substr(start, end - start + 1);
}

void Terminal::printProgressBar(std::string_view label,
                                 double progress,
                                 int width) {
    progress = std::clamp(progress, 0.0, 1.0);
    int filled = static_cast<int>(progress * width);
    int empty  = width - filled;
    int pct    = static_cast<int>(progress * 100.0);

    const char* barColor = (pct < 40) ? Color::Red
                         : (pct < 80) ? Color::Yellow
                         :              Color::Green;

    std::cout << "\r"
              << ansi(Color::Bold) << ansi(Color::Cyan)
              << "  " << label
              << ansi(Color::Reset) << " ["
              << ansi(barColor) << ansi(Color::Bold)
              << repeatString("\u2588", static_cast<size_t>(filled))
              << ansi(Color::Dim)
              << repeatString("\u2591", static_cast<size_t>(empty))
              << ansi(Color::Reset) << "] "
              << ansi(Color::Yellow) << ansi(Color::Bold)
              << pct << "%"
              << ansi(Color::Reset)
              << std::flush;
}

void Terminal::printProgressDone(std::string_view label) {
    printProgressBar(label, 1.0);
    std::cout << "  " << ansi(Color::Green) << ansi(Color::Bold)
              << "\u2714 Done" << ansi(Color::Reset) << "\n";
}

void Terminal::printTable(std::string_view title,
                           const std::vector<TableRow>& rows,
                           int width) {
    auto titleStr = std::string(title);
    int titlePad  = (width - 2 - static_cast<int>(titleStr.size())) / 2;
    int titleRPad = width - 2 - titlePad - static_cast<int>(titleStr.size());

    const int LABEL_W = 22;
    const int VALUE_W = width - LABEL_W - 5;

    auto border = [&](const std::string& left, const std::string& fill, const std::string& right) {
        std::cout << ansi(Color::Cyan)
                  << "  " << left << repeatString(fill, static_cast<size_t>(width - 2)) << right
                  << ansi(Color::Reset) << "\n";
    };

    auto rowLine = [&](const TableRow& r) {
        std::string lbl = r.label;
        std::string val = r.value;

        if (static_cast<int>(lbl.size()) > LABEL_W)
            lbl = lbl.substr(0, static_cast<size_t>(LABEL_W - 1)) + "\u2026";
        if (static_cast<int>(val.size()) > VALUE_W)
            val = val.substr(0, static_cast<size_t>(VALUE_W - 1)) + "\u2026";

        int lpad = LABEL_W - static_cast<int>(lbl.size());
        int vpad = VALUE_W - static_cast<int>(val.size());

        std::cout << ansi(Color::Cyan) << "  \u2502 " << ansi(Color::Reset)
                  << ansi(Color::BrWhite) << lbl << ansi(Color::Reset)
                  << std::string(static_cast<size_t>(lpad > 0 ? lpad : 0), ' ')
                  << ansi(Color::Cyan) << "\u2502 " << ansi(Color::Reset)
                  << ansi(r.valueColor) << val << ansi(Color::Reset)
                  << std::string(static_cast<size_t>(vpad > 0 ? vpad : 0), ' ')
                  << ansi(Color::Cyan) << "\u2502\n" << ansi(Color::Reset);
    };

    std::cout << "\n";
    border("\u250c", "\u2500", "\u2510");

    std::cout << ansi(Color::Cyan) << "  \u2502" << ansi(Color::Reset)
              << std::string(static_cast<size_t>(titlePad > 0 ? titlePad : 0), ' ')
              << ansi(Color::Bold) << ansi(Color::Cyan) << titleStr << ansi(Color::Reset)
              << std::string(static_cast<size_t>(titleRPad > 0 ? titleRPad : 0), ' ')
              << ansi(Color::Cyan) << "\u2502\n" << ansi(Color::Reset);

    border("\u251c", "\u2500", "\u2524");

    for (const auto& r : rows) rowLine(r);

    border("\u2514", "\u2500", "\u2518");
    std::cout << "\n";
}

void Terminal::printSuccess(std::string_view msg) {
    std::cout << "\n  " << ansi(Color::Green) << ansi(Color::Bold)
              << "\u2714 " << msg << ansi(Color::Reset) << "\n";
}

void Terminal::printError(std::string_view msg) {
    std::cout << "\n  " << ansi(Color::Red) << ansi(Color::Bold)
              << "\u2718 Error: " << msg << ansi(Color::Reset) << "\n";
}

void Terminal::printWarning(std::string_view msg) {
    std::cout << "\n  " << ansi(Color::Yellow) << ansi(Color::Bold)
              << "\u26a0 Warning: " << msg << ansi(Color::Reset) << "\n";
}

void Terminal::printInfo(std::string_view msg) {
    std::cout << "  " << ansi(Color::Blue) << ansi(Color::Bold)
              << "\u2139 " << ansi(Color::Reset)
              << ansi(Color::BrWhite) << msg << ansi(Color::Reset) << "\n";
}

void Terminal::printDivider(int width) {
    std::cout << ansi(Color::Dim) << ansi(Color::Cyan)
              << "  " << repeatString("\u2500", static_cast<size_t>(width))
              << ansi(Color::Reset) << "\n";
}

void Terminal::pauseForKey() {
    std::cout << "\n  " << ansi(Color::Dim)
              << "Press Enter to continue..." << ansi(Color::Reset);
    std::string dummy;
    std::getline(std::cin, dummy);
}

} // namespace zipx::tui
