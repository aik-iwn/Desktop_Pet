#pragma once

/**
 * @file CompanionPet.h
 * @brief Concrete companion pet entity derived from DesktopEntity.
 */

#include "DesktopEntity.h"

namespace DesktopPetCore {

	/**
	 * @class CompanionPet
	 * @brief Derived desktop entity representing the interactive companion pet.
	 */
	class CompanionPet : public DesktopEntity {
	private:
		float minx, maxx;  ///< Horizontal patrol boundaries.
		float miny, maxy;  ///< Vertical movement boundaries.
		float groundY;     ///< Current ground or window top surface Y coordinate.
		bool facingRight;  ///< True if the pet is facing right.
		bool isDragging;   ///< True while the user is dragging the pet with the mouse.

	public:
		/**
		 * @brief Default constructor initializing patrol bounds and entity state.
		 */
		CompanionPet()
			: DesktopEntity(0, 0, 100, 100),
			minx(0), maxx(800), miny(0), maxy(800),
			groundY(0), facingRight(true), isDragging(false) {
		}

		/**
		 * @brief Updates pet horizontal patrol position and boundary rebound.
		 * @param dt Delta time in seconds.
		 */
		void update(float dt) override;

		/**
		 * @brief Sets whether the pet is currently being dragged by the mouse.
		 * @param dragging Dragging state flag.
		 */
		void setDragging(bool dragging);

		/**
		 * @brief Clamps and updates the pet position during manual dragging.
		 * @param nx New X coordinate.
		 * @param ny New Y coordinate.
		 */
		void setPosition(float nx, float ny);

		/** @brief Checks if the pet is currently being dragged. @return True if dragged. */
		bool getIsDragging();

		/** @brief Checks the horizontal facing direction. @return True if facing right. */
		bool getFacingRight();

		/**
		 * @brief Sets the ground surface Y coordinate and aligns the pet above it.
		 * @param gy Ground Y coordinate in screen pixels.
		 */
		void setGroundY(float gy);

		/** @brief Gets the current ground surface Y coordinate. @return Ground Y in pixels. */
		float getGroundY();
	};

} // namespace DesktopPetCore