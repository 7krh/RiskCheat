#pragma once
#include <atomic>
#include "sdk_types.h"
#include "sdk_accessors.h"

bool show_menu = true;

// Set from the menu / hotkey; hkPresent performs the actual unload.
inline std::atomic<bool> g_unload_requested{ false };
// Number of hook/WndProc calls currently executing in this DLL. The unload
// thread waits for this to reach zero before freeing the module.
inline std::atomic<int> g_active_hooks{ 0 };

struct HookScope
{
	HookScope() { g_active_hooks.fetch_add(1, std::memory_order_relaxed); }
	~HookScope() { g_active_hooks.fetch_sub(1, std::memory_order_relaxed); }
};

inline constexpr const char* g_keybind_names[] = {
	"INSERT", "DELETE", "END", "HOME", "PAGE UP", "PAGE DOWN",
	"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"
};

inline constexpr int g_keybind_values[] = {
	VK_INSERT, VK_DELETE, VK_END, VK_HOME, VK_PRIOR, VK_NEXT,
	VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F10, VK_F11, VK_F12
};

inline int g_hide_menu_key_index = 0; // INSERT
inline int g_unload_key_index = 2;    // END

namespace Offsets
{
	uintptr_t HasItem = 0x0;
	uintptr_t IsVisible = 0x0;
	uintptr_t GetPlayer = 0x0;
	uintptr_t Encrypt = 0x0;
	uintptr_t GetDecrypted = 0x0;
	uintptr_t Server_StartAttemptCall = 0x0;
	uintptr_t GameControl_ExecuteAttack = 0x0;
	uintptr_t GameControl_ExecuteBlitz = 0x0;
	uintptr_t GameControl_OnAttack = 0x0;
	uintptr_t Player_GetisDevice = 0x0;
	// Field offsets resolved through IL2CPP at runtime.
	int Sim_AttackDiceCount = -1;
	int Sim_AttackUnitCount = -1;
	int Sim_DefendUnitCount = -1;
	int Sim_RemainingAttack = -1;
	int Sim_RemainingDefend = -1;
	int Sim_LastAttackLoss = -1;
	int Sim_LastDefendLoss = -1;
	int Sim_LastAttackDiceRolls = -1;
	int Sim_LastDefendDiceRolls = -1;
	int GameControl_Player = -1;
	void*     isFogOfWar_Field = nullptr;
}

namespace vars
{
	MethodInfo* method = new MethodInfo();

	constexpr int MAX_PLAYERS = 6;
	constexpr int MAX_CARDS = 5;

	bool showTroopCount[MAX_PLAYERS] = { false };
	bool ChangeCardsType[MAX_PLAYERS] = { false };
	int troopCount[MAX_PLAYERS] = { 0 };
	int selectedCards[MAX_PLAYERS][MAX_CARDS] = { {0} };

	bool unlockall = false;
	bool FogOfWar = false;

	// Attack Loss: when enabled, the local player loses exactly this many
	// attacking troops in a battle.
	bool attackLossEnabled = false;
	int  attackLossValue = 0;

	// Manual dice outcome. The index is the number of attack dice the game is
	// using for the current attack (1-3).
	enum DiceOutcome : int
	{
		DICE_OUTCOME_GAME = 0,
		DICE_OUTCOME_ALL_WIN = 1,
		DICE_OUTCOME_SPLIT = 2,
		DICE_OUTCOME_ALL_LOSE = 3,
	};
	bool manualDiceEnabled = false;
	int  diceOutcome[4] = {
		DICE_OUTCOME_GAME, DICE_OUTCOME_GAME, DICE_OUTCOME_GAME, DICE_OUTCOME_GAME
	};

	// Win chance. 100% always forces a win. Blitz attacks only by default,
	// unless Blitz only is unchecked.
	int  winChance = 0;
	bool winChanceBlitzOnly = true;
}
