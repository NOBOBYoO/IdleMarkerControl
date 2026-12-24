#include "MainThread.hpp"

#include "F4SE/TaskDelegate.hpp"
#include "F4SE/TaskInterface.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>

namespace IMC::MainThread
{
	namespace
	{
		struct TaskInterfaceProxy
		{
			std::uint32_t interfaceVersion;
			void (*AddTask)(void*);
			void (*AddUITask)(void*);
		};

		std::atomic_bool g_uiQueueRan{ false };
		std::atomic_bool g_fallback{ false };
		std::atomic_bool g_tickPending{ false };
		std::mutex g_tickLock;

		void PostUi(std::function<void()> a_fn)
		{
			const F4SE::TaskInterface* tasks = F4SE::GetTaskInterface().get();
			const auto* proxy = reinterpret_cast<const TaskInterfaceProxy*>(tasks);
			if (!proxy || !proxy->AddUITask) {
				g_fallback = true;
				tasks->AddTask(std::move(a_fn));
				return;
			}
			proxy->AddUITask(new F4SE::TaskDelegate(
				[fn = std::move(a_fn)]() {
					if (!g_uiQueueRan.exchange(true, std::memory_order_relaxed)) {
						REX::LogDebug("IMC: F4SE UI task queue is running.");
					}
					fn();
				}));
		}
	}

	void Post(std::function<void()> a_fn)
	{
		if (!a_fn) {
			return;
		}
		if (g_fallback.load(std::memory_order_relaxed)) {
			F4SE::GetTaskInterface()->AddTask(std::move(a_fn));
			return;
		}
		PostUi(std::move(a_fn));
	}

	void StartTicker(std::function<void()> a_tick)
	{
		auto tick = std::make_shared<std::function<void()>>(std::move(a_tick));
		std::thread([tick]() {
			using namespace std::chrono_literals;
			using clock = std::chrono::steady_clock;
			const auto started = clock::now();
			for (;;) {
				std::this_thread::sleep_for(8ms);

				if (!g_uiQueueRan.load(std::memory_order_relaxed) && !g_fallback.load(std::memory_order_relaxed) &&
					clock::now() - started > 30s) {
					g_fallback = true;
					g_tickPending = false;
					REX::LogWarning("IMC: F4SE UI task queue never ran; falling back to the regular task queue.");
				}

				if (g_tickPending.exchange(true)) {
					continue;
				}
				Post([tick]() {
					struct Clear
					{
						~Clear() { g_tickPending = false; }
					} clear;
					std::unique_lock lock{ g_tickLock, std::try_to_lock };
					if (!lock.owns_lock()) {
						return;
					}
					(*tick)();
				});
			}
		}).detach();
		REX::LogDebug("IMC: focus tick runs on the F4SE UI task queue (game UI thread).");
	}
}
