#pragma once

#include <string>
#include <string_view>
#include <functional>
#include <vector>
#include <cstdint>

namespace zipx::tui {

// ---------------------------------------------------------------------------
// ANSI color / style escape codes
// ---------------------------------------------------------------------------
namespace Color {
    inline constexpr const char* Reset     = "\033[0m";
    inline constexpr const char* Bold      = "\033[1m";
    inline constexpr const char* Dim       = "\033[2m";

    // Foreground
    inline constexpr const char* Black     = "\033[30m";
    inline constexpr const char* Red       = "\033[31m";
    inline constexpr const char* Green     = "\033[32m";
    inline constexpr const char* Yellow    = "\033[33m";
    inline constexpr const char* Blue      = "\033[34m";
    inline constexpr const char* Magenta   = "\033[35m";
    inline constexpr const char* Cyan      = "\033[36m";
    inline constexpr const char* White     = "\033[37m";
    inline constexpr const char* BrWhite   = "\033[97m";

    // Background
    inline constexpr const char* BgBlack   = "\033[40m";
    inline constexpr const char* BgBlue    = "\033[44m";
    inline constexpr const char* BgCyan    = "\033[46m";
}

// ---------------------------------------------------------------------------
// A single table row: label / value pairs
// ---------------------------------------------------------------------------
struct TableRow {
    std::string label;
    std::string value;
    const char* valueColor{Color::BrWhite}; ///< ANSI code for the value column
};

// ---------------------------------------------------------------------------
// Terminal — all TUI primitives
// ---------------------------------------------------------------------------
/**
 * @brief Low-level terminal rendering utilities.
 *
 * Every method is static so callers never need an instance.
 * All ANSI codes are suppressed automatically when stdout is not a TTY.
 */
class Terminal {
public:
    // -----------------------------------------------------------------------
    // TTY detection
    // -----------------------------------------------------------------------

    /// Returns true when stdout is connected to an interactive terminal.
    [[nodiscard]] static bool isTTY();

    /// Returns the ANSI code only when running in a TTY; empty string otherwise.
    [[nodiscard]] static const char* ansi(const char* code);

    // -----------------------------------------------------------------------
    // Screen utilities
    // -----------------------------------------------------------------------

    static void clearScreen();
    static void moveCursorUp(int lines);
    static void hideCursor();
    static void showCursor();

    // -----------------------------------------------------------------------
    // Banner / header
    // -----------------------------------------------------------------------

    /**
     * @brief Prints the ZipX application banner.
     *
     * Example output:
     *   ╔══════════════════════════════════╗
     *   ║       ZipX File Compressor       ║
     *   ╚══════════════════════════════════╝
     */
    static void printBanner();

    // -----------------------------------------------------------------------
    // Menus
    // -----------------------------------------------------------------------

    /**
     * @brief Prints a numbered menu from a list of item labels.
     * @param title  Section header (printed above the items).
     * @param items  Menu item labels; the number is prepended automatically.
     */
    static void printMenu(std::string_view title,
                          const std::vector<std::string>& items);

    /**
     * @brief Reads a validated integer choice from stdin.
     *
     * Keeps prompting until the user enters a number in [min, max].
     * Handles non-numeric input gracefully (prints an error and re-prompts).
     *
     * @param prompt  Text shown before the input cursor.
     * @param min     Minimum valid choice (inclusive).
     * @param max     Maximum valid choice (inclusive).
     * @return        The validated choice.
     */
    [[nodiscard]] static int promptChoice(std::string_view prompt,
                                          int min, int max);

    /**
     * @brief Reads a non-empty string from stdin.
     *
     * Re-prompts if the user presses Enter on an empty line.
     *
     * @param prompt  Text shown before the input cursor.
     * @return        Trimmed, non-empty user input.
     */
    [[nodiscard]] static std::string promptString(std::string_view prompt);

    /**
     * @brief Reads an optional string; returns defaultVal if user hits Enter.
     */
    [[nodiscard]] static std::string promptOptional(std::string_view prompt,
                                                     std::string_view defaultVal);

    // -----------------------------------------------------------------------
    // Progress bar
    // -----------------------------------------------------------------------

    /**
     * @brief Renders a single-line animated progress bar.
     *
     * Must be called inside a loop; each call overwrites the previous line.
     * Call printProgressDone() after the loop to finalise.
     *
     * @param label    Short description shown before the bar (max ~20 chars).
     * @param progress Value in [0.0, 1.0].
     * @param width    Total bar width in characters (default 40).
     */
    static void printProgressBar(std::string_view label,
                                  double progress,
                                  int width = 40);

    /// Finalises the progress bar with a ✔ Done line.
    static void printProgressDone(std::string_view label);

    // -----------------------------------------------------------------------
    // Formatted tables
    // -----------------------------------------------------------------------

    /**
     * @brief Prints a two-column key/value table with a title.
     *
     * @param title   Centred header for the table.
     * @param rows    Label/value pairs to display.
     * @param width   Total table width in characters (default 56).
     */
    static void printTable(std::string_view title,
                           const std::vector<TableRow>& rows,
                           int width = 56);

    // -----------------------------------------------------------------------
    // Status messages
    // -----------------------------------------------------------------------

    static void printSuccess(std::string_view msg);
    static void printError  (std::string_view msg);
    static void printWarning(std::string_view msg);
    static void printInfo   (std::string_view msg);

    /// Prints a horizontal divider.
    static void printDivider(int width = 56);

    /// Press any key to continue…
    static void pauseForKey();

private:
    Terminal() = delete; // pure static utility class
};

} // namespace zipx::tui
