#pragma once

/**
 * @file SystemMonitor.h
 * @brief Native Win32 OS telemetry sampler for CPU, RAM, battery, time, KPM, and foreground window.
 */

#include <deque>

namespace DesktopPetCore {

	/**
	 * @struct WindowRectData
	 * @brief Bounding rectangle of the current foreground application window.
	 */
	struct WindowRectData {
		int left;    ///< Left edge in screen pixels.
		int right;   ///< Right edge in screen pixels.
		int top;     ///< Top edge in screen pixels.
		int bottom;  ///< Bottom edge in screen pixels.
		bool valid;  ///< True if a valid foreground window rectangle was retrieved.
	};

	/**
	 * @struct SystemTimeData
	 * @brief Local wall-clock time components.
	 */
	struct SystemTimeData {
		int hour;    ///< Hour in 24-hour format (0-23).
		int minute;  ///< Minute (0-59).
		int second;  ///< Second (0-59).
	};

	/**
	 * @class SystemMonitor
	 * @brief Encapsulates Win32 API calls to sample host OS metrics without leaking windows.h.
	 */
	class SystemMonitor {
	private:
		double monitorSampleTimer;              ///< Accumulator controlling 0.5s telemetry polling.
		unsigned long long preIdelTime;         ///< Previous idle tick count for differential CPU%.
		unsigned long long preKernelTime;       ///< Previous kernel tick count for differential CPU%.
		unsigned long long preUserTime;         ///< Previous user tick count for differential CPU%.
		bool hasCpuSample;                      ///< True after the first CPU baseline sample is captured.
		float cpuUsage;                         ///< Exponentially smoothed CPU utilization (0-100%).

		float ramUsage;                         ///< Current physical memory load percentage (0-100%).
		WindowRectData activeWindow;            ///< Geometry of the active foreground window.

		int batteryPercent;                     ///< Remaining battery percentage (0-100, or -1 if absent).
		bool isCharging;                        ///< True if AC power adapter is connected.
		bool hasBattery;                        ///< True if the host machine has a system battery.

		SystemTimeData currentTime;             ///< Cached local system time.

		float kpm;                              ///< Smoothed typing speed in keystrokes per minute.
		std::deque<double> keyPressTimeStamp;   ///< Sliding-window timestamps of recent keystrokes.
		double elapsedSeconds;                  ///< Monotonic elapsed time since monitor startup.
		unsigned char prevKeyStates[256] = { 0 }; ///< Previous frame key-down states for edge detection.
		double lastKeyPressTime = -100;         ///< Timestamp of the most recent key press.

	public:
		/** @brief Constructs and initializes the system telemetry monitor. */
		SystemMonitor();

		/**
		 * @brief Updates KPM every frame and polls OS resource metrics every 0.5 seconds.
		 * @param dt Delta time elapsed since last frame (in seconds).
		 */
		void update(float dt);

		/** @brief Gets smoothed CPU utilization percentage. @return CPU load (0.0-100.0). */
		float getCpuUsage() const;

		/** @brief Gets current physical RAM utilization percentage. @return RAM load (0.0-100.0). */
		float getRamUsage() const;

		/** @brief Gets the bounding rectangle of the foreground window. @return WindowRectData struct. */
		WindowRectData getActiveWindow() const;

		/** @brief Gets remaining battery percentage. @return 0-100, or -1 if no battery. */
		int getBatteryPercent() const;

		/** @brief Checks whether the host system has a battery. @return True if battery exists. */
		bool getHasBattery() const;

		/** @brief Checks whether the host system is plugged into AC power. @return True if charging. */
		bool getIsCharging() const;

		/** @brief Gets cached local time of day. @return SystemTimeData struct. */
		SystemTimeData getCurrentTime() const;

		/** @brief Gets smoothed keyboard typing speed. @return Keystrokes per minute (KPM). */
		float getKpm() const;

		/**
		 * @brief Polls tracked virtual keys to update the sliding-window KPM metric.
		 * @param dt Delta time in seconds.
		 */
		void updateKeyPressMetrics(float dt);
	};

} // namespace DesktopPetCore