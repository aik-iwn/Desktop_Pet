#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <icmpapi.h>

#include <thread>
#include <atomic>
#include <chrono>

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")

#include "NetworkMonitor.h"

namespace DesktopPetCore {

	struct NetworkMonitor::Impl {
		std::thread worker;
		std::atomic<bool> running{ false };
		std::atomic<int> pingMs{ -2 };

		void loop() {
			HANDLE hIcmp = IcmpCreateFile();
			if (hIcmp == INVALID_HANDLE_VALUE) {
				pingMs.store(-1, std::memory_order_relaxed);
				return;
			}

			IN_ADDR ipAddr{};
			inet_pton(AF_INET, "8.8.8.8", &ipAddr);

			char sendData[32] = "DesktopPetPingCheck";
			constexpr DWORD replySize = sizeof(ICMP_ECHO_REPLY) + sizeof(sendData) + 16;
			char replyBuffer[replySize]{};

			while (running.load(std::memory_order_relaxed)) {
				DWORD ret = IcmpSendEcho(
					hIcmp,
					ipAddr.S_un.S_addr,
					sendData,
					static_cast<WORD>(sizeof(sendData)),
					nullptr,
					replyBuffer,
					replySize,
					1000
				);

				if (ret != 0) {
					auto* echoReply = reinterpret_cast<PICMP_ECHO_REPLY>(replyBuffer);
					if (echoReply->Status == IP_SUCCESS) {
						pingMs.store(static_cast<int>(echoReply->RoundTripTime), std::memory_order_relaxed);
					}
					else {
						pingMs.store(-1, std::memory_order_relaxed);
					}
				}
				else {
					pingMs.store(-1, std::memory_order_relaxed);
				}

				for (int i = 0; i < 20 && running.load(std::memory_order_relaxed); ++i) {
					std::this_thread::sleep_for(std::chrono::milliseconds(100));
				}
			}

			IcmpCloseHandle(hIcmp);
		}
	};

	NetworkMonitor::NetworkMonitor() : impl(new Impl()) {}

	NetworkMonitor::~NetworkMonitor() {
		stop();
		delete impl;
		impl = nullptr;
	}

	void NetworkMonitor::start() {
		if (impl == nullptr) return;
		bool expected = false;
		if (impl->running.compare_exchange_strong(expected, true)) {
			impl->worker = std::thread(&Impl::loop, impl);
		}
	}

	void NetworkMonitor::stop() {
		if (impl == nullptr) return;
		if (impl->running.exchange(false)) {
			if (impl->worker.joinable()) {
				impl->worker.join();
			}
		}
	}

	int NetworkMonitor::getPingMs() const {
		if (impl == nullptr) return -1;
		return impl->pingMs.load(std::memory_order_relaxed);
	}

	bool NetworkMonitor::isOnline() const {
		int ms = getPingMs();
		return (ms >= 0 || ms == -2);
	}

} // namespace DesktopPetCore