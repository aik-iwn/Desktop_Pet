#include "pch.h"
#include <algorithm>
#include "CompanionPet.h"
#include "DesktopEntity.h"

namespace DesktopPetCore {

	void CompanionPet::update(float dt) {
		if (isDragging) {
			return;
		}
		x = x + vx * dt;
		if (x > maxx) {
			x = maxx;
			facingRight = false;
			vx = -vx;
		}
		else if (x < minx) {
			x = minx;
			facingRight = true;
			vx = -vx;
		}
	}

	void CompanionPet::setDragging(bool dragging) {
		isDragging = dragging;
	}

	void CompanionPet::setPosition(float nx, float ny) {
		x = nx;
		y = ny;
		x = std::max(minx, x);
		x = std::min(maxx, x);
		y = std::max(miny, y);
		y = std::min(maxy, y);
	}

	bool CompanionPet::getIsDragging() {
		return isDragging;
	}

	bool CompanionPet::getFacingRight() {
		return facingRight;
	}

	void CompanionPet::setGroundY(float gy) {
		groundY = gy;
		y = groundY - size;
	}

	float CompanionPet::getGroundY() {
		return groundY;
	}

} // namespace DesktopPetCore