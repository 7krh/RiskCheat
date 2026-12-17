#pragma once
#include <string>
#include <unordered_set>
#include <algorithm>
#include <mutex>
#include <vector>
#include "sdk.h"
#include "il2cpp_exports.h"
#include "sdk_accessors.h"
#include <imgui/imgui.h>

namespace Functions
{

#pragma region Hooks

    int32_t Encrypt(int32_t value, int32_t key, MethodInfo* method);
    Player_o* GetPlayer(int32_t index, MethodInfo* method);

    inline std::string il2cppStringToStdString(System_String_o* str) {
        return sdk::string_to_std(str);
    }

    inline ImVec4 GetColorFromColorID(System_String_o* colorStr) {
        if (!colorStr) return ImVec4(0.5f, 0.5f, 0.5f, 1.0f);

        std::string color = sdk::string_to_std(colorStr);
        std::transform(color.begin(), color.end(), color.begin(), ::tolower);

        if (color == "color_red")       return ImVec4(0.75f, 0.05f, 0.05f, 1.0f);
        if (color == "color_blue")      return ImVec4(0.0f, 0.45f, 0.80f, 1.0f);
        if (color == "color_green")     return ImVec4(0.35f, 0.70f, 0.30f, 1.0f);
        if (color == "color_yellow")    return ImVec4(0.95f, 0.85f, 0.25f, 1.0f);
        if (color == "color_royale")    return ImVec4(0.50f, 0.25f, 0.80f, 1.0f);
        if (color == "color_pink")      return ImVec4(0.90f, 0.50f, 0.70f, 1.0f);
        if (color == "color_orange")    return ImVec4(0.90f, 0.45f, 0.15f, 1.0f);
        if (color == "color_gray")      return ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
        if (color == "color_white")     return ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
        if (color == "color_black")     return ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
        if (color == "color_brown")     return ImVec4(0.4f, 0.2f, 0.1f, 1.0f);
        if (color == "color_lime")      return ImVec4(0.6f, 0.8f, 0.2f, 1.0f);
        if (color == "color_turquoise") return ImVec4(0.2f, 0.8f, 0.8f, 1.0f);
        if (color == "color_azure")     return ImVec4(0.3f, 0.6f, 1.0f, 1.0f);

        return ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
    }

    inline std::unordered_set<Territory_o*> g_Territories;
    // IsVisible is called on game threads while the menu renders on the Present thread,
    // so every access to g_Territories has to go through this mutex.
    inline std::mutex g_TerritoriesMutex;

    inline std::vector<Territory_o*> SnapshotTerritories() {
        std::lock_guard<std::mutex> lock(g_TerritoriesMutex);
        return std::vector<Territory_o*>(g_Territories.begin(), g_Territories.end());
    }

    inline bool(__fastcall* Territory__IsVisible)(Territory_o*, MethodInfo*);
    inline bool Territory__IsVisible_hk(Territory_o* __this, MethodInfo* method) {
        HookScope hook_scope;
        if (GetPlayer(0, vars::method)) {
            if (__this) {
                std::lock_guard<std::mutex> lock(g_TerritoriesMutex);
                g_Territories.insert(__this);
            }
        } else {
            std::lock_guard<std::mutex> lock(g_TerritoriesMutex);
            g_Territories.clear();
        }
        return Territory__IsVisible(__this, method);
    }

    inline void ApplyUnlockAllSpoof(void* parameters) {
        if (!vars::unlockall || !parameters || !sdk::resolve_dict_entry_layout(parameters))
            return;

        void* entries = sdk::field_get<void*>(parameters, Offsets::Game.Dict_entries);
        if (!entries)
            return;

        const uint32_t n = sdk::array_length(entries);
        char* data = reinterpret_cast<char*>(sdk::array_data(entries));
        const int es = Offsets::Game.DictEntry_size;

        std::string typeVal;
        for (uint32_t i = 0; i < n; ++i) {
            char* entry = data + i * es;

            int hash = sdk::field_get<int>(entry, Offsets::Game.DictEntry_hashCode);
            if (hash < 0) continue;

            auto* keyStr = sdk::field_get<System_String_o*>(entry, Offsets::Game.DictEntry_key);
            void* v      = sdk::field_get<void*>(entry, Offsets::Game.DictEntry_value);
            if (!keyStr || !v) continue;

            int32_t klen = sdk::field_get<int32_t>(keyStr, Offsets::Game.String_length);
            if (klen < 2 || klen > 20) continue;

            const uint16_t* kch = reinterpret_cast<const uint16_t*>(
                reinterpret_cast<char*>(keyStr) + Offsets::Game.String_firstChar);

            auto eq = [&](const char* s, int len) {
                if (klen != len) return false;
                for (int i = 0; i < len; ++i) if (kch[i] != (uint16_t)s[i]) return false;
                return true;
            };

            const bool isType       = eq("type", 4);
            const bool isId         = eq("id", 2);
            const bool isGameConfig = eq("gameConfig", 10);
            const bool isFog        = eq("fogOfWar", 8);
            const bool isBlockers   = eq("blockers", 8);
            const bool isPortals    = eq("portalsMode", 11);
            if (!(isType || isId || isGameConfig || isFog || isBlockers || isPortals))
                continue;

            const char* tn = sdk::object_class_name(v);
            if (!tn) continue;
            const bool isStr = strcmp(tn, "String") == 0;
            const bool isI32 = strcmp(tn, "Int32") == 0;

            if (isType && isStr) {
                typeVal = sdk::string_to_std(reinterpret_cast<System_String_o*>(v));
            } else if (isId && isStr) {
                const char* spoofed = nullptr;
                if      (typeVal == "troop")  spoofed = "troop_classic_stance_idle";
                else if (typeVal == "dice")   spoofed = "dice_classicDefault_base_red";
                else if (typeVal == "colour") spoofed = "color_red";
                else if (typeVal == "frame")  spoofed = "frame_classic";
                else if (typeVal == "avatar") spoofed = "AVATAR 1-M-FR";
                if (spoofed)
                    sdk::field_set<void*>(entry, Offsets::Game.DictEntry_value, sdk::string_new(spoofed));
            } else if (isGameConfig && isStr) {
                sdk::field_set<void*>(entry, Offsets::Game.DictEntry_value, sdk::string_new("custom_classic"));
            } else if ((isFog || isBlockers || isPortals) && isI32) {
                const size_t header = sizeof(void*) * 2;
                *reinterpret_cast<int32_t*>(reinterpret_cast<char*>(v) + header) = 0;
            }
        }

    }

    // Both DServerApi.Call(OnLoadedCall, Dictionary) and the newer async Game
    // creation path (DServerApi.CallAsync) end up in this shared entry point.
    inline void(__fastcall* Server__StartAttemptCall__org)(DServerApi_o*, void*, void*, MethodInfo*);
    inline void __fastcall Server__StartAttemptCall__hk(DServerApi_o* call, void* parameters, void* onResultsRecieved, MethodInfo* method) {
        HookScope hook_scope;
        ApplyUnlockAllSpoof(parameters);
        Server__StartAttemptCall__org(call, parameters, onResultsRecieved, method);
    }

    // Set by the ExecuteAttack/ExecuteBlitz entry points. Blitz Win Chance only
    // applies when the Blitz coroutine created the current attack.
    inline bool g_attackIsBlitz = false;

    inline uint32_t NextCheatRand()
    {
        static thread_local uint64_t state = []() -> uint64_t {
            LARGE_INTEGER counter{};
            QueryPerformanceCounter(&counter);
            uint64_t seed = static_cast<uint64_t>(counter.QuadPart);
            seed ^= static_cast<uint64_t>(GetTickCount()) << 32;
            seed ^= 0x9E3779B97F4A7C15ull;
            return seed ? seed : 0x9E3779B97F4A7C15ull;
        }();

        state ^= state >> 12;
        state ^= state << 25;
        state ^= state >> 27;
        return static_cast<uint32_t>((state * 2685821657736338717ull) >> 32);
    }

    inline void SortDiceDescending(int* values, int count)
    {
        for (int i = 1; i < count; ++i) {
            const int value = values[i];
            int j = i - 1;
            while (j >= 0 && values[j] < value) {
                values[j + 1] = values[j];
                --j;
            }
            values[j + 1] = value;
        }
    }

    // Creates dice values (0-5, the values the Simulator uses internally) whose
    // sorted comparisons give exactly attackerWins / defenderWins.
    inline bool GenerateLogicalDice(
        int attackDiceCount, int defendDiceCount, int comparisons,
        int attackerWins, int defenderWins, int* attackValues, int* defendValues)
    {
        if (!attackValues || !defendValues)
            return false;
        if (attackDiceCount <= 0 || defendDiceCount <= 0 ||
            attackDiceCount > 16 || defendDiceCount > 16)
            return false;

        const int maxComparisons = attackDiceCount < defendDiceCount ? attackDiceCount : defendDiceCount;
        if (comparisons < 0 || comparisons > maxComparisons)
            return false;
        if (attackerWins < 0 || defenderWins < 0 || attackerWins + defenderWins != comparisons)
            return false;

        for (int attempt = 0; attempt < 1024; ++attempt) {
            for (int i = 0; i < attackDiceCount; ++i)
                attackValues[i] = static_cast<int>(NextCheatRand() % 6);
            for (int i = 0; i < defendDiceCount; ++i)
                defendValues[i] = static_cast<int>(NextCheatRand() % 6);

            SortDiceDescending(attackValues, attackDiceCount);
            SortDiceDescending(defendValues, defendDiceCount);

            int wins = 0;
            int losses = 0;
            for (int i = 0; i < comparisons; ++i) {
                if (attackValues[i] > defendValues[i])
                    ++wins;
                else if (attackValues[i] < defendValues[i])
                    ++losses;
            }

            if (wins == attackerWins && losses == defenderWins)
                return true;
        }

        // Guaranteed fallback if the random search does not hit the pattern.
        for (int i = 0; i < attackDiceCount; ++i)
            attackValues[i] = (i < attackerWins) ? 5 : 0;
        for (int i = 0; i < defendDiceCount; ++i)
            defendValues[i] = (i < attackerWins) ? 4 : 3;
        SortDiceDescending(attackValues, attackDiceCount);
        SortDiceDescending(defendValues, defendDiceCount);
        return true;
    }

    inline bool ResolveListIntLayout(void* list, int& sizeOffset, int& itemsOffset)
    {
        static int cachedSizeOffset = -1;
        static int cachedItemsOffset = -1;

        if (cachedSizeOffset < 0 || cachedItemsOffset < 0) {
            if (!list || !il2cpp_exp::object_get_class)
                return false;

            void* listClass = il2cpp_exp::object_get_class(list);
            if (!listClass)
                return false;

            const int size = il2cpp_exp::find_field_offset(listClass, "_size");
            const int items = il2cpp_exp::find_field_offset(listClass, "_items");
            if (size < 0 || items < 0)
                return false;
            cachedSizeOffset = size;
            cachedItemsOffset = items;
        }

        sizeOffset = cachedSizeOffset;
        itemsOffset = cachedItemsOffset;
        return true;
    }

    inline bool GetListIntCount(void* list, int& count)
    {
        if (!list)
            return false;
        int sizeOffset = -1;
        int itemsOffset = -1;
        if (!ResolveListIntLayout(list, sizeOffset, itemsOffset))
            return false;
        count = *reinterpret_cast<int*>(reinterpret_cast<char*>(list) + sizeOffset);
        return true;
    }

    inline bool WriteListIntValues(void* list, const int* values, int count)
    {
        if (!list || !values)
            return false;

        int sizeOffset = -1;
        int itemsOffset = -1;
        if (!ResolveListIntLayout(list, sizeOffset, itemsOffset))
            return false;

        const int size = *reinterpret_cast<int*>(reinterpret_cast<char*>(list) + sizeOffset);
        if (size != count)
            return false;

        void* items = *reinterpret_cast<void**>(reinterpret_cast<char*>(list) + itemsOffset);
        if (!items || !il2cpp_exp::array_length || !il2cpp_exp::array_object_header_size)
            return false;
        if (il2cpp_exp::array_length(items) < static_cast<uint32_t>(count))
            return false;

        int* data = reinterpret_cast<int*>(
            reinterpret_cast<char*>(items) + il2cpp_exp::array_object_header_size());
        for (int i = 0; i < count; ++i)
            data[i] = values[i];
        return true;
    }

    inline int ReadSimulatorInt(char* sim, int offset)
    {
        return (sim && offset >= 0) ? *reinterpret_cast<int*>(sim + offset) : 0;
    }

    inline void WriteSimulatorInt(char* sim, int offset, int value)
    {
        if (sim && offset >= 0)
            *reinterpret_cast<int*>(sim + offset) = value;
    }

    inline void* ReadSimulatorPointer(char* sim, int offset)
    {
        return (sim && offset >= 0) ? *reinterpret_cast<void**>(sim + offset) : nullptr;
    }

    inline void ApplyDiceRollVisuals(
        void* simulation, bool forcedWin, int manualMode, bool validateTotal,
        int totalComparisons, int newAttackLoss, int newDefendLoss)
    {
        if (!simulation)
            return;
        if (Offsets::Sim_LastAttackDiceRolls < 0 || Offsets::Sim_LastDefendDiceRolls < 0)
            return;

        char* sim = reinterpret_cast<char*>(simulation);
        void* attackList = ReadSimulatorPointer(sim, Offsets::Sim_LastAttackDiceRolls);
        void* defendList = ReadSimulatorPointer(sim, Offsets::Sim_LastDefendDiceRolls);

        int attackDiceCount = 0;
        int defendDiceCount = 0;
        if (!GetListIntCount(attackList, attackDiceCount) || !GetListIntCount(defendList, defendDiceCount))
            return;
        if (attackDiceCount <= 0 || defendDiceCount <= 0 ||
            attackDiceCount > 16 || defendDiceCount > 16)
            return;

        const int comparisons = attackDiceCount < defendDiceCount ? attackDiceCount : defendDiceCount;
        int attackerWins = 0;
        int defenderWins = 0;

        if (forcedWin) {
            attackerWins = comparisons;
            defenderWins = 0;
        } else {
            if (manualMode == vars::DICE_OUTCOME_ALL_WIN) {
                attackerWins = comparisons;
                defenderWins = 0;
            } else if (manualMode == vars::DICE_OUTCOME_SPLIT) {
                attackerWins = (comparisons + 1) / 2;
                defenderWins = comparisons - attackerWins;
            } else if (manualMode == vars::DICE_OUTCOME_ALL_LOSE) {
                attackerWins = 0;
                defenderWins = comparisons;
            } else {
                return;
            }

            if (validateTotal &&
                (comparisons != totalComparisons ||
                 attackerWins != newDefendLoss ||
                 defenderWins != newAttackLoss)) {
                return;
            }
        }

        int attackValues[16] = {};
        int defendValues[16] = {};
        if (!GenerateLogicalDice(attackDiceCount, defendDiceCount, comparisons,
            attackerWins, defenderWins, attackValues, defendValues)) {
            return;
        }

        if (!WriteListIntValues(attackList, attackValues, attackDiceCount))
            return;
        if (!WriteListIntValues(defendList, defendValues, defendDiceCount))
            return;

        WriteSimulatorInt(sim, Offsets::Sim_LastAttackLoss, defenderWins);
        WriteSimulatorInt(sim, Offsets::Sim_LastDefendLoss, attackerWins);
    }

    inline void ApplyAttackDiceControl(void* simulation)
    {
        if (!simulation)
            return;
        if (Offsets::Sim_AttackUnitCount < 0 || Offsets::Sim_DefendUnitCount < 0 ||
            Offsets::Sim_RemainingAttack < 0 || Offsets::Sim_RemainingDefend < 0) {
            return;
        }

        char* sim = reinterpret_cast<char*>(simulation);
        const int initialAttack = ReadSimulatorInt(sim, Offsets::Sim_AttackUnitCount);
        const int initialDefend = ReadSimulatorInt(sim, Offsets::Sim_DefendUnitCount);

        int originalAttackLoss = initialAttack - ReadSimulatorInt(sim, Offsets::Sim_RemainingAttack);
        int originalDefendLoss = initialDefend - ReadSimulatorInt(sim, Offsets::Sim_RemainingDefend);
        if (originalAttackLoss < 0) originalAttackLoss = 0;
        if (originalDefendLoss < 0) originalDefendLoss = 0;

        const int attackDiceCount = ReadSimulatorInt(sim, Offsets::Sim_AttackDiceCount);
        const int totalComparisons = originalAttackLoss + originalDefendLoss;

        int newAttackLoss = originalAttackLoss;
        int newDefendLoss = originalDefendLoss;
        int manualMode = vars::DICE_OUTCOME_GAME;
        bool manualApplied = false;
        bool forcedWin = false;

        const bool winChanceApplies =
            vars::winChance > 0 && (g_attackIsBlitz || !vars::winChanceBlitzOnly);

        if (winChanceApplies) {
            int chance = vars::winChance;
            if (chance < 0) chance = 0;
            if (chance > 100) chance = 100;

            bool wonChance = false;
            if (chance >= 100)
                wonChance = true;
            else if (chance > 0)
                wonChance = static_cast<int>(NextCheatRand() % 100) < chance;

            if (wonChance) {
                forcedWin = true;
                newDefendLoss = initialDefend;
                newAttackLoss = (vars::attackLossEnabled && !vars::manualDiceEnabled)
                    ? vars::attackLossValue : 0;
            }
        }

        if (!forcedWin && vars::manualDiceEnabled &&
            attackDiceCount >= 1 && attackDiceCount <= 3) {
            manualMode = vars::diceOutcome[attackDiceCount];
            if (manualMode != vars::DICE_OUTCOME_GAME && totalComparisons > 0) {
                if (manualMode == vars::DICE_OUTCOME_ALL_WIN) {
                    newAttackLoss = 0;
                    newDefendLoss = totalComparisons;
                } else if (manualMode == vars::DICE_OUTCOME_SPLIT) {
                    newDefendLoss = (totalComparisons + 1) / 2;
                    newAttackLoss = totalComparisons - newDefendLoss;
                } else if (manualMode == vars::DICE_OUTCOME_ALL_LOSE) {
                    newAttackLoss = totalComparisons;
                    newDefendLoss = 0;
                }
                manualApplied = true;
            }
        }

        if (!forcedWin && !vars::manualDiceEnabled && vars::attackLossEnabled)
            newAttackLoss = vars::attackLossValue;

        if (newAttackLoss < 0) newAttackLoss = 0;
        if (newAttackLoss > initialAttack) newAttackLoss = initialAttack;
        if (newDefendLoss < 0) newDefendLoss = 0;
        if (newDefendLoss > initialDefend) newDefendLoss = initialDefend;

        WriteSimulatorInt(sim, Offsets::Sim_RemainingAttack, initialAttack - newAttackLoss);
        WriteSimulatorInt(sim, Offsets::Sim_RemainingDefend, initialDefend - newDefendLoss);

        if (forcedWin) {
            ApplyDiceRollVisuals(simulation, true, vars::DICE_OUTCOME_GAME, false,
                totalComparisons, newAttackLoss, newDefendLoss);
        } else if (manualApplied) {
            ApplyDiceRollVisuals(simulation, false, manualMode, !g_attackIsBlitz,
                totalComparisons, newAttackLoss, newDefendLoss);
        }
    }

    inline void*(__fastcall* GameControl__ExecuteAttack_org)(
        void*, Territory_o*, Territory_o*, int, void*, void*, void*, MethodInfo*);
    inline void* __fastcall GameControl__ExecuteAttack_hk(
        void* self, Territory_o* attackCountry, Territory_o* defendCountry, int attackDiceCount,
        void* onComplete, void* confirmUnitsOnWin, void* moveUnitsAI, MethodInfo* method)
    {
        HookScope hook_scope;
        g_attackIsBlitz = false;
        return GameControl__ExecuteAttack_org(self, attackCountry, defendCountry, attackDiceCount,
            onComplete, confirmUnitsOnWin, moveUnitsAI, method);
    }

    inline void*(__fastcall* GameControl__ExecuteBlitz_org)(
        void*, Territory_o*, Territory_o*, int, void*, void*, void*, MethodInfo*);
    inline void* __fastcall GameControl__ExecuteBlitz_hk(
        void* self, Territory_o* attackCountry, Territory_o* defendCountry, int stopUntil,
        void* onComplete, void* confirmUnitsOnWin, void* moveUnitsAI, MethodInfo* method)
    {
        HookScope hook_scope;
        g_attackIsBlitz = true;
        return GameControl__ExecuteBlitz_org(self, attackCountry, defendCountry, stopUntil,
            onComplete, confirmUnitsOnWin, moveUnitsAI, method);
    }

    inline bool(__fastcall* GameControl__OnAttack_org)(
        void*, Territory_o*, Territory_o*, void*, void*, void*, MethodInfo*);
    inline bool __fastcall GameControl__OnAttack_hk(
        void* self, Territory_o* attackCountry, Territory_o* defendCountry,
        void* simulation, void* confirmUnitsOnWin, void* moveUnitsAI, MethodInfo* method)
    {
        HookScope hook_scope;

        if (simulation && (vars::attackLossEnabled || vars::manualDiceEnabled || vars::winChance > 0)) {
            bool localAttacker = true;
            if (self && Offsets::GameControl_Player >= 0) {
                Player_o* attacker = *reinterpret_cast<Player_o**>(
                    reinterpret_cast<char*>(self) + Offsets::GameControl_Player);
                if (!attacker) {
                    localAttacker = false;
                } else if (Offsets::Player_GetisDevice) {
                    localAttacker = reinterpret_cast<bool(__fastcall*)(Player_o*, MethodInfo*)>(
                        Offsets::Player_GetisDevice)(attacker, vars::method);
                }
            }

            if (localAttacker)
                ApplyAttackDiceControl(simulation);
        }

        return GameControl__OnAttack_org(self, attackCountry, defendCountry, simulation,
            confirmUnitsOnWin, moveUnitsAI, method);
    }

    inline bool (__fastcall* RiskInventory__HasItem_org)(RiskInventory_o*, System_String_o*, MethodInfo*);
    inline bool RiskInventory__HasItem_hk(RiskInventory_o* __this, System_String_o* id, MethodInfo* method) {
        HookScope hook_scope;
        if (vars::unlockall) return true;
        return RiskInventory__HasItem_org(__this, id, method);
    }

#pragma endregion

#pragma region Game Functions

    inline Player_o* GetPlayer(int32_t index, MethodInfo* method) {
        if (!Offsets::GetPlayer) return nullptr;
        Player_o* (__fastcall* t)(int32_t, MethodInfo*);
        return reinterpret_cast<decltype(t)>(Offsets::GetPlayer)(index, method);
    }

    inline int32_t Encrypt(int32_t value, int32_t key, MethodInfo* method) {
        if (!Offsets::Encrypt) return value ^ key;
        int32_t(__fastcall* t)(int32_t, int32_t, MethodInfo*);
        return reinterpret_cast<decltype(t)>(Offsets::Encrypt)(value, key, method);
    }

    inline int32_t GetDecrypted(void* obscuredInt_ptr, MethodInfo* method) {
        if (!obscuredInt_ptr || !Offsets::GetDecrypted) return 0;
        int32_t(__fastcall* t)(void*, MethodInfo*);
        return reinterpret_cast<decltype(t)>(Offsets::GetDecrypted)(obscuredInt_ptr, method);
    }

    inline void ModifyFogOfWar(bool enable) {
        if (!Offsets::isFogOfWar_Field || !il2cpp_exp::field_static_set_value) return;
        uint8_t v = enable ? 1 : 0;
        il2cpp_exp::field_static_set_value(Offsets::isFogOfWar_Field, &v);
    }

    inline bool GetFogOfWar() {
        if (!Offsets::isFogOfWar_Field || !il2cpp_exp::field_static_get_value) return false;
        uint8_t v = 0;
        il2cpp_exp::field_static_get_value(Offsets::isFogOfWar_Field, &v);
        return v != 0;
    }

    inline void changePlayerTroops(int playerIndex, int amountOfTroops) {
        auto player = GetPlayer(playerIndex, vars::method);
        if (!player) return;
        int key = sdk::Player_currentCryptoKey(player);
        sdk::Player_set_hiddenValue(player, Encrypt(amountOfTroops, key, vars::method));
    }

    inline int getPlayerTroopAmount(int playerIndex) {
        auto player = GetPlayer(playerIndex, vars::method);
        if (!player || Offsets::Game.Player_units < 0 || !Offsets::GetDecrypted) return 0;
        void* unitsPtr = reinterpret_cast<char*>(player) + Offsets::Game.Player_units;
        return GetDecrypted(unitsPtr, vars::method);
    }

    inline const char* getplayername(int index) {
        static thread_local std::string buf;
        auto player = GetPlayer(index, vars::method);
        if (player) {
            buf = "Player " + std::to_string(index + 1) + " : " + sdk::string_to_std(sdk::Player_name(player));
        } else {
            buf = "Player " + std::to_string(index + 1) + " : ?????? ";
        }
        return buf.c_str();
    }

    inline void ChangePlayerCard(int PlayerIndex, int CardIndex, int CardType) {
        auto player = GetPlayer(PlayerIndex, vars::method);
        if (!player) return;
        auto card = sdk::Player_card_at(player, CardIndex);
        if (card) sdk::RiskCard_set_Type(card, CardType);
    }

    inline int ReturnPlayerCard(int PlayerIndex, int CardIndex) {
        auto player = GetPlayer(PlayerIndex, vars::method);
        if (!player) return 0;
        auto card = sdk::Player_card_at(player, CardIndex);
        return card ? sdk::RiskCard_Type(card) : 0;
    }

#pragma endregion

}
