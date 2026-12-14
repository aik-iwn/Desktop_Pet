#pragma once

/**
 * @mainpage Desktop Pet: System-Aware Interactive Companion
 *
 * @section overview Project Overview
 * **Desktop Pet** is a lightweight, system-aware desktop companion application written in C/C++.
 * It uses a two-tier decoupled architecture separating native Win32/C++ core logic from a
 * transparent C++/CLI Windows Forms presentation overlay.
 *
 * @section namespaces Namespace Architecture
 * - **DesktopPetCore**: Pure native C++ modules (OOP entity hierarchy, Win32 OS telemetry,
 *   asynchronous ICMP network monitor, and priority-based Finite State Machine).
 * - **CppCLRWinFormsProject**: Managed C++/CLI presentation tier (transparent pet overlay,
 *   full-screen click-through Mega aura effects, interactive level widget, and mock-mode HUD).
 *
 * @section features Key Features
 * - Real-time OS telemetry (CPU, RAM, battery/AC, local time, KPM, foreground window bounds).
 * - Asynchronous background ICMP ping monitor using Pimpl + `std::thread` + `std::atomic`.
 * - Priority-ordered Finite State Machine (FSM) with hysteresis and multi-stage evolution
 *   (Charmander -> Charmeleon -> Charizard -> Mega Charizard X / Y).
 * - Safe drag-and-drop file feeding to the Windows Recycle Bin (`SHFileOperationW`).
 *
 * @author Shao-Kai Huang (Student ID: 114502574, CSIE, National Central University)
 */

 /**
  * @file DesktopEntity.h
  * @brief Abstract base class for all interactive desktop entities.
  */

  /**
   * @namespace DesktopPetCore
   * @brief Pure native C++ core layer isolating OS telemetry, physics, and FSM logic from C++/CLI.
   */
namespace DesktopPetCore {

	/**
	 * @class DesktopEntity
	 * @brief Abstract base class defining spatial state and polymorphic update interface.
	 */
	class DesktopEntity {
	protected:
		float x;      ///< Horizontal screen position in pixels.
		float y;      ///< Vertical screen position in pixels.
		float vx;     ///< Horizontal velocity in pixels per second.
		float vy;     ///< Vertical velocity in pixels per second.
		float size;   ///< Entity bounding box size in pixels.
		bool active;  ///< Flag indicating whether the entity is active.

	public:
		/**
		 * @brief Constructs a DesktopEntity with initial position and velocity.
		 * @param startx Initial X coordinate.
		 * @param starty Initial Y coordinate.
		 * @param Vx Initial horizontal velocity.
		 * @param Vy Initial vertical velocity.
		 */
		DesktopEntity(float startx, float starty, float Vx, float Vy)
			: x(startx), y(starty), vx(Vx), vy(Vy), size(100), active(true) {
		}

		/**
		 * @brief Virtual destructor ensuring safe polymorphic cleanup.
		 */
		virtual ~DesktopEntity() = default;

		/**
		 * @brief Pure virtual per-frame update interface.
		 * @param dt Delta time elapsed since last frame (in seconds).
		 */
		virtual void update(float dt) = 0;

		/** @brief Gets the current X coordinate. @return X position in pixels. */
		float getx() const { return x; }

		/** @brief Gets the current Y coordinate. @return Y position in pixels. */
		float gety() const { return y; }

		/** @brief Gets the entity size. @return Size in pixels. */
		float getsize() const { return size; }

		/** @brief Checks if the entity is currently active. @return True if active. */
		bool isactive() const { return active; }
	};

} // namespace DesktopPetCore