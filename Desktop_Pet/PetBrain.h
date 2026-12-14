#pragma once

/**
 * @file PetBrain.h
 * @brief Priority-based Finite State Machine (FSM), evolution manager, and safe file recycling.
 */

namespace DesktopPetCore {

	/**
	 * @enum EvolutionStage
	 * @brief Three-stage progression unlocked via accumulated experience points (EXP).
	 */
	enum class EvolutionStage {
		CHARMANDER = 0, ///< Lv.1 (0-499 EXP): Grounded physics.
		CHARMELEON = 1, ///< Lv.2 (500-1499 EXP): Grounded physics.
		CHARIZARD = 2   ///< Lv.3 (1500+ EXP): Unlocks flight/gliding and Mega Evolution.
	};

	/**
	 * @enum MegaForm
	 * @brief Temporary awakened Mega Evolution forms for Lv.3 Charizard.
	 */
	enum class MegaForm {
		NONE = 0,   ///< Normal non-Mega state.
		MEGA_X = 1, ///< Blue Flare Domain: Cursor escort flight, EXP x3, negative-state immunity.
		MEGA_Y = 2  ///< Drought Sunlight Domain: Full-screen sky patrol, negative-state immunity.
	};

	/**
	 * @enum PetState
	 * @brief All behavioral states evaluated by the priority-ordered FSM.
	 */
	enum class PetState {
		IDLE,               ///< Standing still on taskbar or window.
		WALK,               ///< Routine horizontal patrol.
		PERCH,              ///< Perched on top of an active application window.
		FLYING_TO_WINDOW,   ///< Actively flying upward to perch on a window.
		FALLING,            ///< Gravity-driven falling or winged gliding.
		DRAGGED,            ///< Held and dragged by the user's mouse cursor.
		PETTED,             ///< Happy reaction after a mouse click.
		EATING,             ///< Eating reaction after a file is safely recycled.
		MEGA_X_ACTIVE,      ///< Mega Charizard X awakened state.
		MEGA_Y_ACTIVE,      ///< Mega Charizard Y awakened state.
		MEGA_BURST,         ///< Click-triggered flare burst during Mega Evolution.
		NET_OFFLINE,        ///< Network disconnected (Ping == -1).
		NET_LAG,            ///< High network latency (Ping >= 150ms).
		TYPING_SLOW,        ///< Moderate typing speed (15-49 KPM).
		TYPING_FAST,        ///< Fast typing speed (50-99 KPM).
		TYPING_FEVER,       ///< Intense typing burst (>= 100 KPM).
		OVERHEAT,           ///< High CPU utilization (> 70% with hysteresis).
		OVERLOAD,           ///< High RAM utilization (> 75% with hysteresis).
		CHARGING,           ///< 3.5-second celebration upon connecting AC power.
		BAT_LOW,            ///< Low battery (20-49%, unplugged).
		BAT_CRITICAL,       ///< Critical battery (< 20%, unplugged).
		MORNING,            ///< Early morning period (06:00-08:59).
		EVENING,            ///< Evening period (18:00-21:59).
		SLEEP               ///< Late-night sleep period (22:00-05:59).
	};

	/**
	 * @struct PetSensorData
	 * @brief Aggregated snapshot of OS telemetry, network ping, and physical flags fed into PetBrain.
	 */
	struct PetSensorData {
		float cpu;              ///< CPU usage percentage (0-100).
		float ram;              ///< RAM usage percentage (0-100).
		float kpm;              ///< Typing frequency in keystrokes per minute.
		int battery;            ///< Remaining battery percentage.
		bool hasBattery;        ///< True if battery is present.
		bool isCharging;        ///< True if AC power is connected.
		int hour;               ///< Current local hour (0-23).
		int pingMs;             ///< Network ping in ms (-1 offline, -2 init).
		bool isDragging;        ///< True if dragged by mouse.
		bool isFalling;         ///< True if airborne and falling.
		bool isFlyingToWindow;  ///< True if flying toward a window top edge.
		bool isPerching;        ///< True if perched on a window or UI widget.
		bool isMoving;          ///< True if moving horizontally.
		bool isMockMode;        ///< True when HUD simulator overrides live telemetry.
	};

	/**
	 * @class PetBrain
	 * @brief Governs FSM transitions, hysteresis thresholds, EXP progression, and Mega Evolution.
	 */
	class PetBrain {
	private:
		PetState currentState;
		float stateTimer;
		float minHoldTime;

		float pettedTimer;
		float eatingTimer;
		float chargeCelebrationTimer;
		bool prevCharging;
		bool hasInitCharging;

		bool overheatActive;
		bool overloadActive;
		bool netLagActive;

		float exp;
		EvolutionStage stage;
		float petExpCooldown;
		float evolveFlashTimer;

		MegaForm megaForm;
		float megaTimer;
		float megaBurstTimer;

		/** @brief Synchronizes EvolutionStage with current EXP and triggers evolution flash. */
		void syncStageFromExp(bool allowFlash);

	public:
		static constexpr float EXP_TO_CHARMELEON = 500.0f;  ///< EXP threshold for Lv.2 Charmeleon.
		static constexpr float EXP_TO_CHARIZARD = 1500.0f;  ///< EXP threshold for Lv.3 Charizard.
		static constexpr float EXP_MEGA_COST = 100.0f;      ///< EXP consumed per Mega activation.
		static constexpr float EXP_MEGA_MIN_REQ = 1600.0f;  ///< Minimum EXP required to Mega Evolve.
		static constexpr float EXP_MAX = 2000.0f;           ///< Maximum EXP cap.
		static constexpr float MEGA_DURATION = 30.0f;       ///< Duration of Mega Evolution in seconds.

		/** @brief Initializes FSM state, timers, and Lv.1 Charmander stage. */
		PetBrain();

		/**
		 * @brief Evaluates sensor inputs and updates FSM state, timers, and passive EXP gain.
		 * @param dt Delta time in seconds.
		 * @param data Current telemetry and physics snapshot.
		 */
		void update(float dt, const PetSensorData& data);

		/** @brief Triggers click-petted feedback or Mega flare burst. */
		void triggerPetted();

		/** @brief Triggers file-eating animation and awards +15 EXP. */
		void triggerEating();

		/** @brief Adds experience points (tripled during Mega X). @param amount Base EXP to add. */
		void addExp(float amount);

		/** @brief Directly sets EXP (used by HUD backdoor slider). @param newExp Target EXP value. */
		void setExp(float newExp);

		/** @brief Gets current EXP value. @return Current EXP (0-2000). */
		float getExp() const;

		/** @brief Gets current evolution stage. @return EvolutionStage enum. */
		EvolutionStage getStage() const;

		/** @brief Gets human-readable stage or Mega form name. @return C-string name. */
		const char* getStageName() const;

		/** @brief Checks if the current form can fly or glide. @return True for Charizard or Mega forms. */
		bool canFly() const;

		/** @brief Checks if the evolution flash banner should be displayed. @return True while active. */
		bool isJustEvolved() const;

		/** @brief Checks whether Mega Evolution requirements are met. @return True if eligible. */
		bool canMegaEvolve() const;

		/**
		 * @brief Activates Mega Charizard X or Y by consuming EXP_MEGA_COST.
		 * @param form Desired MegaForm (MEGA_X or MEGA_Y).
		 * @return True if activation succeeded.
		 */
		bool activateMega(MegaForm form);

		/** @brief Immediately cancels any active Mega Evolution state. */
		void cancelMega();

		/** @brief Gets the currently active Mega form. @return MegaForm enum. */
		MegaForm getMegaForm() const;

		/** @brief Gets remaining duration of the active Mega form. @return Seconds remaining. */
		float getMegaRemaining() const;

		/** @brief Checks if a Mega flare burst animation is currently playing. @return True if bursting. */
		bool isMegaBursting() const;

		/** @brief Gets the active FSM behavioral state. @return PetState enum. */
		PetState getState() const;

		/** @brief Gets descriptive label for the current FSM state. @return C-string status label. */
		const char* getStateName() const;

		/** @brief Gets target movement speed for the active state. @return Speed in pixels/second. */
		float getMoveSpeed() const;

		/** @brief Gets sprite frame interval for the active state. @return Interval in seconds. */
		float getAnimInterval() const;

		/** @brief Checks if AC power speed boost is active. @return True if plugged in. */
		bool isPluggedInBoost() const;
	};

	/**
	 * @brief Safely moves a dropped file to the Windows Recycle Bin using SHFileOperationW.
	 * @param filePath Wide-character absolute path to the target file.
	 * @return True if the file was successfully recycled without user abort.
	 */
	bool RecycleFileSafe(const wchar_t* filePath);

	/**
	 * @brief Enables Win32 DPI awareness so window coordinates match physical screen pixels.
	 */
	void EnableDpiAwareness();

} // namespace DesktopPetCore