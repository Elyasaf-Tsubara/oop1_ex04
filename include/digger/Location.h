#pragma once

namespace digger {
struct Location
{
    int row;
    int col;
    bool operator==(const Location&) const = default;
};
} // namespace digger
