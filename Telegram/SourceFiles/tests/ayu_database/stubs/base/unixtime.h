#pragma once

#include <ctime>

namespace base::unixtime {

[[nodiscard]] inline int now() {
	return int(std::time(nullptr));
}

} // namespace base::unixtime
