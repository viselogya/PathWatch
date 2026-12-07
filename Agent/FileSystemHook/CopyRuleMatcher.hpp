#pragma once

#include <string>

namespace agent::policy {

struct CopyRule;
struct MonitoringPolicySnapshot;

} // namespace agent::policy

namespace copy_control {

const agent::policy::CopyRule* FindCopyRule(
	const agent::policy::MonitoringPolicySnapshot& snapshot,
	const std::wstring& executable,
	const wchar_t* source,
	const wchar_t* destination);

} // namespace copy_control
