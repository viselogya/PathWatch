#pragma once

namespace copy_control {

void Start();
bool ShouldBlock(LPCWSTR source, LPCWSTR destination) noexcept;

} // namespace copy_control
