#include "pch.h"
#include <deque>
#include <chrono>
#include <cmath>
#include <windows.h>
#pragma comment(lib, "user32.lib")
#include "SystemMonitor.h"

namespace DesktopPetCore {

	SystemMonitor::SystemMonitor() :
		monitorSampleTimer(0.5),
		preIdelTime(0),
		preKernelTime(0),
		preUserTime(0),
		hasCpuSample(false),
		cpuUsage(0),
		ramUsage(0),
		activeWindow{},
		batteryPercent(-1),
		isCharging(false),
		hasBattery(false),
		currentTime{},
		kpm(0),
		elapsedSeconds(0) {
	}

	// Convert Win32 FILETIME to 64-bit unsigned integer.
	static unsigned long long FileTimeToULL(const FILETIME& ft) {
		return (static_cast<unsigned long long>(ft.dwHighDateTime) << 32 |
			static_cast<unsigned long long>(ft.dwLowDateTime));
	}

	void SystemMonitor::update(float dt) {
		updateKeyPressMetrics(dt);
		monitorSampleTimer += static_cast<double>(dt);
		if (monitorSampleTimer < 0.5f) {
			return;
		}
		monitorSampleTimer = 0.0;

		MEMORYSTATUSEX memStatus;
		memStatus.dwLength = sizeof(memStatus);
		if (GlobalMemoryStatusEx(&memStatus)) {
			ramUsage = static_cast<float>(memStatus.dwMemoryLoad);
		}

		auto now = std::chrono::system_clock::now();
		std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
		std::tm localTm{};
		if (localtime_s(&localTm, &nowTime) == 0) {
			currentTime.hour = localTm.tm_hour;
			currentTime.minute = localTm.tm_min;
			currentTime.second = localTm.tm_sec;
		}

		SYSTEM_POWER_STATUS powerStatus{};
		if (GetSystemPowerStatus(&powerStatus)) {
			bool noSystemBattery = (powerStatus.BatteryFlag & 0x80) != 0;
			if (powerStatus.BatteryLifePercent <= 100 && !noSystemBattery) {
				hasBattery = true;
				batteryPercent = static_cast<int>(powerStatus.BatteryLifePercent);
			}
			else {
				hasBattery = false;
				batteryPercent = -1;
			}
			isCharging = (powerStatus.ACLineStatus == 1);
		}

		HWND hwnd = GetForegroundWindow();
		RECT rect{};
		if (hwnd != nullptr && GetWindowRect(hwnd, &rect)) {
			activeWindow.top = rect.top;
			activeWindow.bottom = rect.bottom;
			activeWindow.left = rect.left;
			activeWindow.right = rect.right;
			activeWindow.valid = true;
		}
		else {
			activeWindow.valid = false;
		}

		FILETIME idleFT{}, kernelFT{}, userFT{};
		if (GetSystemTimes(&idleFT, &kernelFT, &userFT)) {
			unsigned long long curIdle = FileTimeToULL(idleFT);
			unsigned long long curKernel = FileTimeToULL(kernelFT);
			unsigned long long curUser = FileTimeToULL(userFT);
			if (!hasCpuSample) {
				preIdelTime = curIdle;
				preKernelTime = curKernel;
				preUserTime = curUser;
				hasCpuSample = true;
				cpuUsage = 0.0;
			}
			else {
				unsigned long long deltaIdle = curIdle - preIdelTime;
				unsigned long long deltaKernel = curKernel - preKernelTime;
				unsigned long long deltaUser = curUser - preUserTime;
				preIdelTime = curIdle;
				preKernelTime = curKernel;
				preUserTime = curUser;
				unsigned long long totalTime = deltaKernel + deltaUser;
				if (totalTime > 0) {
					unsigned long long busyTime = (totalTime > deltaIdle) ? totalTime - deltaIdle : 0;
					float rawCpu = (static_cast<float>(busyTime) / static_cast<float>(totalTime)) * 100.0f;
					if (rawCpu < 0.0f) rawCpu = 0.0f;
					else if (rawCpu > 100.0f) rawCpu = 100.0f;
					cpuUsage = rawCpu * 0.3f + cpuUsage * 0.7f;
				}
			}
		}
	}

	static bool isTrackedTypingKey(int vk) {
		if ((vk >= 0x30 && vk <= 0x39) || (vk >= 0x41 && vk <= 0x5A)) {
			return true;
		}
		if (vk == VK_SPACE || vk == VK_RETURN || vk == VK_BACK || vk == VK_TAB) {
			return true;
		}
		if (vk >= VK_OEM_1 && vk <= VK_OEM_7) {
			return true;
		}
		return false;
	}

	void SystemMonitor::updateKeyPressMetrics(float dt) {
		constexpr double KPM_WINDOW_SECONDS = 1.0;
		constexpr size_t KPM_MAX_SAMPLES = 15;
		constexpr double KPM_MAX_VALUE = 300.0;
		constexpr float KPM_FOLLOW_ALPHA = 0.01f;
		constexpr float KPM_DECAY_RATE = 0.01f;

		static auto startTime = std::chrono::steady_clock::now();
		auto now = std::chrono::steady_clock::now();
		elapsedSeconds = std::chrono::duration<double>(now - startTime).count();

		bool pressedThisTick = false;

		for (int vk = 0; vk < 256; vk++) {
			if (!isTrackedTypingKey(vk)) {
				continue;
			}
			bool isDownNow = (GetAsyncKeyState(vk) & 0x8000) != 0;
			bool wasDownBefore = (prevKeyStates[vk] != 0);
			if (isDownNow && !wasDownBefore) {
				keyPressTimeStamp.push_back(elapsedSeconds);
				lastKeyPressTime = elapsedSeconds;
				pressedThisTick = true;

				while (keyPressTimeStamp.size() > KPM_MAX_SAMPLES) {
					keyPressTimeStamp.pop_front();
				}
			}
			prevKeyStates[vk] = isDownNow ? 1 : 0;
		}

		while (!keyPressTimeStamp.empty() &&
			(elapsedSeconds - keyPressTimeStamp.front() > KPM_WINDOW_SECONDS)) {
			keyPressTimeStamp.pop_front();
		}
		double windowKpm = static_cast<double>(keyPressTimeStamp.size()) * (60.0 / KPM_WINDOW_SECONDS);

		double instantKpm = 0.0;
		if (keyPressTimeStamp.size() >= 2) {
			size_t n = keyPressTimeStamp.size();
			double interval = keyPressTimeStamp[n - 1] - keyPressTimeStamp[n - 2];
			if (interval > 0.05) {
				instantKpm = 60.0 / interval;
			}
		}

		double rawKpm = 0.65 * windowKpm + 0.35 * instantKpm;
		if (rawKpm > KPM_MAX_VALUE) {
			rawKpm = KPM_MAX_VALUE;
		}

		double idleSeconds = elapsedSeconds - lastKeyPressTime;
		if (pressedThisTick || idleSeconds < 0.35) {
			float targetKpm = static_cast<float>(rawKpm);
			kpm = (1.0f - KPM_FOLLOW_ALPHA) * kpm + KPM_FOLLOW_ALPHA * targetKpm;
		}
		else {
			float safeDt = (dt > 0.0f && dt < 0.5f) ? dt : 0.033f;
			kpm *= std::exp(-KPM_DECAY_RATE * safeDt);
			if (static_cast<float>(rawKpm) < kpm) {
				kpm = kpm * 0.85f + static_cast<float>(rawKpm) * 0.15f;
			}
		}

		if (kpm < 0.2f && keyPressTimeStamp.empty()) {
			kpm = 0.0f;
		}
	}

	float SystemMonitor::getCpuUsage() const { return cpuUsage; }
	float SystemMonitor::getRamUsage() const { return ramUsage; }
	WindowRectData SystemMonitor::getActiveWindow() const { return activeWindow; }
	int SystemMonitor::getBatteryPercent() const { return batteryPercent; }
	bool SystemMonitor::getHasBattery() const { return hasBattery; }
	bool SystemMonitor::getIsCharging() const { return isCharging; }
	SystemTimeData SystemMonitor::getCurrentTime() const { return currentTime; }
	float SystemMonitor::getKpm() const { return kpm; }

} // namespace DesktopPetCore