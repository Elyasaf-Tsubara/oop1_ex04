#include "Board.h"
#include "BoardInput.h"
#include "Editor.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {
std::filesystem::path executableDirectory(const char* program)
{
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    const auto length = GetModuleFileNameW(nullptr, path.data(),
                                           static_cast<DWORD>(path.size()));
    if (length > 0 && length < path.size())
        return std::filesystem::path(path.substr(0, length)).parent_path();
#elif defined(__linux__)
    std::error_code error;
    const auto path = std::filesystem::read_symlink("/proc/self/exe", error);
    if (!error) return path.parent_path();
#endif
    return std::filesystem::absolute(program).parent_path();
}
}

int main(int argc, char* argv[])
{
    try {
        const auto dir = executableDirectory(argc > 0 ? argv[0] : ".");
        auto saved = Board::load(dir / "Board.txt"); // טעינת שלב שמור אם קיים
        if (saved) {
            Editor(std::move(*saved), dir).run();
        } else {
            const auto [rows, columns] = readBoardSize(); // לוח חדש במסוף
            Editor(Board(rows, columns), dir).run();
        }
    } catch (const std::exception& error) {
        std::cerr << "שגיאה: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
