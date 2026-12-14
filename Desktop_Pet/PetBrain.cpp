#include "pch.h"
#include <windows.h>
#include <shellapi.h>
#include <string>
#include <algorithm>
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#include "PetBrain.h"

namespace DesktopPetCore {

	PetBrain::PetBrain() :
		currentState(PetState::IDLE),
		stateTimer(0.0f),
		minHoldTime(0.40f),
		pettedTimer(0.0f),
		eatingTimer(0.0f),
		chargeCelebrationTimer(0.0f),
		prevCharging(false),
		hasInitCharging(false),
		overheatActive(false),
		overloadActive(false),
		netLagActive(false),
		exp(0.0f),
		stage(EvolutionStage::CHARMANDER),
		petExpCooldown(0.0f),
		evolveFlashTimer(0.0f),
		megaForm(MegaForm::NONE),
		megaTimer(0.0f),
		megaBurstTimer(0.0f) {
	}

	void PetBrain::syncStageFromExp(bool allowFlash) {
		EvolutionStage newStage = EvolutionStage::CHARMANDER;
		if (exp >= EXP_TO_CHARIZARD) newStage = EvolutionStage::CHARIZARD;
		else if (exp >= EXP_TO_CHARMELEON) newStage = EvolutionStage::CHARMELEON;

		if (newStage != stage) {
			if (allowFlash && static_cast<int>(newStage) > static_cast<int>(stage)) {
				evolveFlashTimer = 3.0f;
			}
			stage = newStage;
			if (stage != EvolutionStage::CHARIZARD) {
				cancelMega();
			}
		}
	}

	void PetBrain::addExp(float amount) {
		if (amount <= 0.0f) return;
		float mult = (megaForm == MegaForm::MEGA_X) ? 3.0f : 1.0f;
		exp += amount * mult;
		if (exp > EXP_MAX) exp = EXP_MAX;
		syncStageFromExp(true);
	}

	void PetBrain::setExp(float newExp) {
		if (newExp < 0.0f) newExp = 0.0f;
		if (newExp > EXP_MAX) newExp = EXP_MAX;
		exp = newExp;
		syncStageFromExp(true);
	}

	float PetBrain::getExp() const { return exp; }
	EvolutionStage PetBrain::getStage() const { return stage; }

	const char* PetBrain::getStageName() const {
		if (megaForm == MegaForm::MEGA_X) return "Mega Charizard X";
		if (megaForm == MegaForm::MEGA_Y) return "Mega Charizard Y";
		switch (stage) {
		case EvolutionStage::CHARMANDER: return "Charmander (Lv.1)";
		case EvolutionStage::CHARMELEON: return "Charmeleon (Lv.2)";
		default:                         return "Charizard (Lv.3 MAX)";
		}
	}

	bool PetBrain::canFly() const {
		return (stage == EvolutionStage::CHARIZARD || megaForm != MegaForm::NONE);
	}

	bool PetBrain::isJustEvolved() const {
		return (evolveFlashTimer > 0.0f);
	}

	bool PetBrain::canMegaEvolve() const {
		return (megaForm == MegaForm::NONE &&
			stage == EvolutionStage::CHARIZARD &&
			exp >= EXP_MEGA_MIN_REQ);
	}

	bool PetBrain::activateMega(MegaForm form) {
		if (form == MegaForm::NONE) return false;
		if (!canMegaEvolve()) return false;

		exp -= EXP_MEGA_COST;
		megaForm = form;
		megaTimer = MEGA_DURATION;
		megaBurstTimer = 1.4f;
		evolveFlashTimer = 2.5f;
		currentState = (form == MegaForm::MEGA_X) ? PetState::MEGA_X_ACTIVE : PetState::MEGA_Y_ACTIVE;
		stateTimer = 0.0f;
		return true;
	}

	void PetBrain::cancelMega() {
		megaForm = MegaForm::NONE;
		megaTimer = 0.0f;
		megaBurstTimer = 0.0f;
	}

	MegaForm PetBrain::getMegaForm() const { return megaForm; }
	float PetBrain::getMegaRemaining() const { return megaTimer; }

	bool PetBrain::isMegaBursting() const {
		return (megaForm != MegaForm::NONE && megaBurstTimer > 0.0f);
	}

	void PetBrain::triggerPetted() {
		if (megaForm != MegaForm::NONE) {
			megaBurstTimer = 1.35f;
			currentState = PetState::MEGA_BURST;
			stateTimer = 0.0f;
			if (petExpCooldown <= 0.0f) {
				addExp(3.0f);
				petExpCooldown = 6.0f;
			}
			return;
		}

		pettedTimer = 1.5f;
		currentState = PetState::PETTED;
		stateTimer = 0.0f;
		if (petExpCooldown <= 0.0f) {
			addExp(2.0f);
			petExpCooldown = 15.0f;
		}
	}

	void PetBrain::triggerEating() {
		eatingTimer = 1.8f;
		if (megaForm == MegaForm::NONE) {
			currentState = PetState::EATING;
		}
		else {
			megaBurstTimer = 1.2f;
		}
		stateTimer = 0.0f;
		addExp(15.0f);
	}

	void PetBrain::update(float dt, const PetSensorData& data) {
		stateTimer += dt;
		if (pettedTimer > 0.0f) pettedTimer -= dt;
		if (eatingTimer > 0.0f) eatingTimer -= dt;
		if (chargeCelebrationTimer > 0.0f) chargeCelebrationTimer -= dt;
		if (petExpCooldown > 0.0f) petExpCooldown -= dt;
		if (evolveFlashTimer > 0.0f) evolveFlashTimer -= dt;
		if (megaBurstTimer > 0.0f) megaBurstTimer -= dt;

		if (megaForm != MegaForm::NONE) {
			megaTimer -= dt;
			if (megaTimer <= 0.0f) {
				cancelMega();
			}
		}

		if (!data.isMockMode) {
			addExp(dt / 60.0f);
			if (data.kpm >= 60.0f) addExp(0.30f * dt);
			else if (data.kpm >= 20.0f) addExp(0.15f * dt);
		}

		if (!hasInitCharging) {
			prevCharging = data.isCharging;
			hasInitCharging = true;
		}
		else if (data.isCharging && !prevCharging) {
			chargeCelebrationTimer = 3.5f;
		}
		else if (!data.isCharging) {
			chargeCelebrationTimer = 0.0f;
		}
		prevCharging = data.isCharging;

		if (!overheatActive && data.cpu > 70.0f) overheatActive = true;
		else if (overheatActive && data.cpu < 60.0f) overheatActive = false;

		if (!overloadActive && data.ram > 75.0f) overloadActive = true;
		else if (overloadActive && data.ram < 65.0f) overloadActive = false;

		if (!netLagActive && data.pingMs >= 150) netLagActive = true;
		else if (netLagActive && (data.pingMs < 110 || data.pingMs < 0)) netLagActive = false;

		if (data.isDragging) {
			currentState = PetState::DRAGGED;
			stateTimer = 0.0f;
			return;
		}

		if (megaForm != MegaForm::NONE) {
			if (megaBurstTimer > 0.0f) {
				currentState = PetState::MEGA_BURST;
			}
			else {
				currentState = (megaForm == MegaForm::MEGA_X) ? PetState::MEGA_X_ACTIVE : PetState::MEGA_Y_ACTIVE;
			}
			stateTimer = 0.0f;
			return;
		}

		if (data.isFalling) {
			currentState = PetState::FALLING;
			stateTimer = 0.0f;
			return;
		}
		if (data.isFlyingToWindow && canFly()) {
			currentState = PetState::FLYING_TO_WINDOW;
			stateTimer = 0.0f;
			return;
		}
		if (eatingTimer > 0.0f) {
			currentState = PetState::EATING;
			return;
		}
		if (pettedTimer > 0.0f) {
			currentState = PetState::PETTED;
			return;
		}

		PetState nextState = PetState::IDLE;

		if (data.hour >= 22 || data.hour < 6) {
			nextState = PetState::SLEEP;
		}
		else if (chargeCelebrationTimer > 0.0f && data.isCharging) {
			nextState = PetState::CHARGING;
		}
		else if (data.hasBattery && data.battery < 20 && !data.isCharging) {
			nextState = PetState::BAT_CRITICAL;
		}
		else if (data.pingMs == -1) {
			nextState = PetState::NET_OFFLINE;
		}
		else if (overheatActive) {
			nextState = PetState::OVERHEAT;
		}
		else if (overloadActive) {
			nextState = PetState::OVERLOAD;
		}
		else if (netLagActive) {
			nextState = PetState::NET_LAG;
		}
		else if (data.kpm >= 100.0f) {
			nextState = PetState::TYPING_FEVER;
		}
		else if (data.kpm >= 50.0f) {
			nextState = PetState::TYPING_FAST;
		}
		else if (data.kpm >= 15.0f) {
			nextState = PetState::TYPING_SLOW;
		}
		else if (data.hasBattery && data.battery < 50 && !data.isCharging) {
			nextState = PetState::BAT_LOW;
		}
		else if (data.isPerching) {
			nextState = PetState::PERCH;
		}
		else if (data.hour >= 6 && data.hour < 9) {
			nextState = PetState::MORNING;
		}
		else if (data.hour >= 18 && data.hour < 22) {
			nextState = PetState::EVENING;
		}
		else if (data.isMoving) {
			nextState = PetState::WALK;
		}

		bool fromInstant = (
			currentState == PetState::DRAGGED ||
			currentState == PetState::FALLING ||
			currentState == PetState::FLYING_TO_WINDOW ||
			currentState == PetState::PETTED ||
			currentState == PetState::EATING ||
			currentState == PetState::CHARGING ||
			currentState == PetState::MEGA_X_ACTIVE ||
			currentState == PetState::MEGA_Y_ACTIVE ||
			currentState == PetState::MEGA_BURST
			);

		if (nextState != currentState && (fromInstant || stateTimer >= minHoldTime)) {
			currentState = nextState;
			stateTimer = 0.0f;
		}
	}

	PetState PetBrain::getState() const { return currentState; }
	bool PetBrain::isPluggedInBoost() const { return prevCharging; }

	const char* PetBrain::getStateName() const {
		switch (currentState) {
		case PetState::MEGA_X_ACTIVE:    return "MEGA X: BLUE FLARE ESCORT!";
		case PetState::MEGA_Y_ACTIVE:    return "MEGA Y: DROUGHT SKY PATROL!";
		case PetState::MEGA_BURST:       return (megaForm == MegaForm::MEGA_X) ? "MEGA X: DRAGON FLARE BURST!" : "MEGA Y: SOLAR INFERNO!";
		case PetState::DRAGGED:          return "DRAGGED (Struggling!)";
		case PetState::FLYING_TO_WINDOW: return "FLYING UP TO WINDOW!";
		case PetState::FALLING:          return canFly() ? "FLYING / GLIDING" : "FALLING (Gravity!)";
		case PetState::PETTED:           return "PETTED (Happy!)";
		case PetState::EATING:           return "EATING (Recycled!)";
		case PetState::NET_OFFLINE:      return "NET: OFFLINE! (No Wi-Fi)";
		case PetState::NET_LAG:          return "NET: HIGH PING (Lagging)";
		case PetState::SLEEP:            return "TIME: SLEEP (Snoring)";
		case PetState::MORNING:          return "TIME: MORNING (06-08)";
		case PetState::EVENING:          return "TIME: EVENING (18-21)";
		case PetState::BAT_CRITICAL:     return "BAT: EXHAUSTED (<20%)";
		case PetState::BAT_LOW:          return "BAT: TIRED (20-49%)";
		case PetState::CHARGING:         return "BAT: POWERING UP!";
		case PetState::OVERHEAT:         return "CPU: OVERHEAT (>70%)";
		case PetState::OVERLOAD:         return "RAM: OVERLOAD (>75%)";
		case PetState::TYPING_SLOW:      return "KPM: SLOW (15-49)";
		case PetState::TYPING_FAST:      return "KPM: FAST (50-99)";
		case PetState::TYPING_FEVER:     return "KPM: FEVER (>=100!)";
		case PetState::PERCH:            return "PERCH (Window Top)";
		case PetState::WALK:             return "WALK";
		default:                         return "IDLE";
		}
	}

	float PetBrain::getMoveSpeed() const {
		if (megaForm == MegaForm::MEGA_X) return 260.0f;
		if (megaForm == MegaForm::MEGA_Y) return 195.0f;

		float speed = 85.0f;
		switch (currentState) {
		case PetState::DRAGGED:
		case PetState::FALLING:
		case PetState::FLYING_TO_WINDOW:
		case PetState::SLEEP:
		case PetState::PETTED:
		case PetState::EATING:
		case PetState::CHARGING:
		case PetState::BAT_CRITICAL:
		case PetState::NET_OFFLINE:
		case PetState::TYPING_SLOW:
		case PetState::TYPING_FAST:
		case PetState::TYPING_FEVER:
			return 0.0f;
		case PetState::OVERLOAD:     speed = 38.0f; break;
		case PetState::BAT_LOW:      speed = 46.0f; break;
		case PetState::NET_LAG:      speed = 50.0f; break;
		case PetState::EVENING:      speed = 55.0f; break;
		case PetState::MORNING:      speed = 110.0f; break;
		case PetState::OVERHEAT:     speed = 140.0f; break;
		default:                     speed = 85.0f; break;
		}
		if (prevCharging && speed > 0.0f) speed *= 1.15f;
		return speed;
	}

	float PetBrain::getAnimInterval() const {
		if (megaForm == MegaForm::MEGA_X) return 0.09f;
		if (megaForm == MegaForm::MEGA_Y) return 0.14f;
		switch (currentState) {
		case PetState::DRAGGED:          return 0.07f;
		case PetState::FLYING_TO_WINDOW: return 0.085f;
		case PetState::FALLING:          return canFly() ? 0.10f : 0.08f;
		case PetState::TYPING_FEVER:     return 0.06f;
		case PetState::TYPING_FAST:      return 0.11f;
		case PetState::TYPING_SLOW:      return 0.22f;
		case PetState::OVERHEAT:         return 0.10f;
		case PetState::OVERLOAD:         return 0.24f;
		case PetState::NET_OFFLINE:      return 0.35f;
		case PetState::NET_LAG:          return 0.28f;
		case PetState::BAT_CRITICAL:     return 0.30f;
		default:                         return 0.15f;
		}
	}

	bool RecycleFileSafe(const wchar_t* filePath) {
		if (filePath == nullptr || filePath[0] == L'\0') return false;

		std::wstring doubleNullPath(filePath);
		doubleNullPath.push_back(L'\0');

		SHFILEOPSTRUCTW fileOp{};
		fileOp.wFunc = FO_DELETE;
		fileOp.pFrom = doubleNullPath.c_str();
		fileOp.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;

		return (SHFileOperationW(&fileOp) == 0 && !fileOp.fAnyOperationsAborted);
	}

	void EnableDpiAwareness() {
		SetProcessDPIAware();
	}

} // namespace DesktopPetCore