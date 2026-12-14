#pragma once

/**
 * @file NetworkMonitor.h
 * @brief Asynchronous ICMP network latency monitor using Pimpl isolation.
 */

namespace DesktopPetCore {

	/**
	 * @class NetworkMonitor
	 * @brief Runs background ICMP echo pings on a worker thread without blocking the GUI.
	 * @details Uses the Pimpl idiom so `<thread>`, `<atomic>`, and `<windows.h>` never leak into C++/CLI.
	 */
	class NetworkMonitor {
	private:
		struct Impl;  ///< Opaque Pimpl structure holding thread and atomic latency state.
		Impl* impl;   ///< Pointer to private implementation.

	public:
		/** @brief Allocates the internal worker implementation. */
		NetworkMonitor();

		/** @brief Stops the worker thread cleanly and releases resources. */
		~NetworkMonitor();

		NetworkMonitor(const NetworkMonitor&) = delete;
		NetworkMonitor& operator=(const NetworkMonitor&) = delete;

		/** @brief Starts the background ICMP ping loop thread. */
		void start();

		/** @brief Signals the background thread to stop and joins it safely. */
		void stop();

		/**
		 * @brief Reads the latest measured ICMP round-trip latency atomically.
		 * @return Latency in ms (>= 0), -1 if offline/timed out, or -2 while initializing.
		 */
		int getPingMs() const;

		/**
		 * @brief Checks if the host currently has network connectivity.
		 * @return True if online or initializing; false if offline.
		 */
		bool isOnline() const;
	};

} // namespace DesktopPetCore