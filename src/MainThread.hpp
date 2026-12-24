#pragma once

#include <functional>

namespace IMC::MainThread
{
	void Post(std::function<void()> a_fn);

	void StartTicker(std::function<void()> a_tick);
}
