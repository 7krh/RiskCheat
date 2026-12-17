#include "includes.h"
#include "sdk.h"
#include "Menu.h"
#include "Functions.h"
#include "kiero/minhook/include/MinHook.h"
#include "il2cpp_resolver.hpp"
#include "il2cpp_exports.h"

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

Present oPresent;
HWND window = NULL;
WNDPROC oWndProc;
ID3D11Device* pDevice = NULL;
ID3D11DeviceContext* pContext = NULL;
ID3D11RenderTargetView* mainRenderTargetView;
HMODULE g_module = nullptr;

void CreateConsole() {
	AllocConsole();
	AttachConsole(GetCurrentProcessId());
	SetConsoleTitle("IL2CPP");
	FILE* f;
	freopen_s(&f, "CONOUT$", "w", stdout);
}

bool initvars() {
	if (!IL2CPP::Initialize(true)) {
		printf("[ DEBUG ] Il2Cpp initialize failed; hooks will not be installed\n");
		return false;
	}
	printf("[ DEBUG ] Il2Cpp initialized\n");

	if (!il2cpp_exp::init()) {
		printf("[ DEBUG ] il2cpp exports bind FAILED; hooks will not be installed\n");
		return false;
	}
	printf("[ DEBUG ] il2cpp exports bound\n");
	return true;
}

bool find_sigs() {
	auto* RiskInventory = IL2CPP::Class::Find("RiskInventory");
	auto* Territory    = IL2CPP::Class::Find("Territory");
	auto* Network      = IL2CPP::Class::Find("Network");
	auto* ObscuredInt  = IL2CPP::Class::Find("CodeStage.AntiCheat.ObscuredTypes.ObscuredInt");

	Offsets::HasItem      = (uintptr_t)IL2CPP::Class::Utils::GetMethodPointer(RiskInventory, "HasItem");
	Offsets::IsVisible    = (uintptr_t)IL2CPP::Class::Utils::GetMethodPointer(Territory, "IsVisible");
	Offsets::GetPlayer    = (uintptr_t)IL2CPP::Class::Utils::GetMethodPointer(Network, "GetPlayer");
	Offsets::Encrypt      = (uintptr_t)IL2CPP::Class::Utils::GetMethodPointer(ObscuredInt, "Encrypt");
	Offsets::GetDecrypted = (uintptr_t)IL2CPP::Class::Utils::GetMethodPointer(ObscuredInt, "GetDecrypted");

	Offsets::Server_StartAttemptCall = (uintptr_t)il2cpp_exp::find_method(
		"Server", "StartAttemptCall", 3, "parameters", 1);
	Offsets::GameControl_ExecuteAttack = (uintptr_t)il2cpp_exp::find_method(
		"GameControl", "ExecuteAttack", 6);
	Offsets::GameControl_ExecuteBlitz = (uintptr_t)il2cpp_exp::find_method(
		"GameControl", "ExecuteBlitz", 6);
	Offsets::GameControl_OnAttack = (uintptr_t)il2cpp_exp::find_method(
		"GameControl", "OnAttack", 5);
	Offsets::Player_GetisDevice = (uintptr_t)il2cpp_exp::find_method(
		"Player", "get_isDevice", 0);

	if (void* gameControlClass = il2cpp_exp::find_class("GameControl")) {
		Offsets::GameControl_Player = il2cpp_exp::find_field_offset(gameControlClass, "_player");
	}

	if (void* simulatorClass = il2cpp_exp::find_class("Simulator", "SMG.Dice")) {
		if (void* roundConfigClass = il2cpp_exp::find_class("RoundConfig", "SMG.Dice")) {
			const int holder = il2cpp_exp::find_field_offset(simulatorClass, "_roundConfig");
			const int field = il2cpp_exp::find_field_offset(roundConfigClass, "_attackDiceCount");
			if (holder >= 0 && field >= 0)
				Offsets::Sim_AttackDiceCount = holder + field;
		}

		if (void* battleConfigClass = il2cpp_exp::find_class("BattleConfig", "SMG.Dice")) {
			const int holder = il2cpp_exp::find_field_offset(simulatorClass, "_battleConfig");
			const int attackField = il2cpp_exp::find_field_offset(battleConfigClass, "_attackUnitCount");
			const int defendField = il2cpp_exp::find_field_offset(battleConfigClass, "_defendUnitCount");
			if (holder >= 0 && attackField >= 0)
				Offsets::Sim_AttackUnitCount = holder + attackField;
			if (holder >= 0 && defendField >= 0)
				Offsets::Sim_DefendUnitCount = holder + defendField;
		}

		Offsets::Sim_RemainingAttack = il2cpp_exp::find_field_offset(simulatorClass, "_remainingAttackCount");
		Offsets::Sim_RemainingDefend = il2cpp_exp::find_field_offset(simulatorClass, "_remainingDefendCount");
		Offsets::Sim_LastAttackLoss = il2cpp_exp::find_field_offset(simulatorClass, "_lastAttackLossCount");
		Offsets::Sim_LastDefendLoss = il2cpp_exp::find_field_offset(simulatorClass, "_lastDefendLossCount");
		Offsets::Sim_LastAttackDiceRolls = il2cpp_exp::find_field_offset(simulatorClass, "_lastAttackDiceRolls");
		Offsets::Sim_LastDefendDiceRolls = il2cpp_exp::find_field_offset(simulatorClass, "_lastDefendDiceRolls");
	}

	if (void* gmClass = il2cpp_exp::find_class("GameManager")) {
		il2cpp_exp::runtime_class_init(gmClass);
		Offsets::isFogOfWar_Field = il2cpp_exp::find_field(gmClass, "isFogOfWar");
	}

	sdk::resolve_game_offsets();
	return true;
}





static void InstallHook(uintptr_t target, LPVOID detour, LPVOID* original) {
	if (!target) return;
	if (MH_CreateHook(reinterpret_cast<LPVOID*>(target), detour, original) == MH_OK)
		MH_EnableHook(reinterpret_cast<LPVOID*>(target));
}

void EnableHooks() {
	InstallHook(Offsets::HasItem,        &Functions::RiskInventory__HasItem_hk, (LPVOID*)&Functions::RiskInventory__HasItem_org);
	InstallHook(Offsets::IsVisible,      &Functions::Territory__IsVisible_hk,   (LPVOID*)&Functions::Territory__IsVisible);
	InstallHook(Offsets::Server_StartAttemptCall, &Functions::Server__StartAttemptCall__hk, (LPVOID*)&Functions::Server__StartAttemptCall__org);
	InstallHook(Offsets::GameControl_ExecuteAttack, &Functions::GameControl__ExecuteAttack_hk, (LPVOID*)&Functions::GameControl__ExecuteAttack_org);
	InstallHook(Offsets::GameControl_ExecuteBlitz, &Functions::GameControl__ExecuteBlitz_hk, (LPVOID*)&Functions::GameControl__ExecuteBlitz_org);
	InstallHook(Offsets::GameControl_OnAttack, &Functions::GameControl__OnAttack_hk, (LPVOID*)&Functions::GameControl__OnAttack_org);
}

void InitImGui()
{
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags = ImGuiConfigFlags_NoMouseCursorChange;
	ImGui_ImplWin32_Init(window);
	ImGui_ImplDX11_Init(pDevice, pContext);
}

LRESULT __stdcall WndProc(const HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	HookScope hook_scope;

	// Window messages can arrive before ImGui has been initialized.
	if (ImGui::GetCurrentContext() != nullptr)
	{
		// Let ImGui handle inputs first
		if (ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam))
			return true;

		// Allow clicking in-game EXCEPT when hovering the ImGui window
		if (uMsg >= WM_MOUSEFIRST && uMsg <= WM_MOUSELAST)
		{
			if (ImGui::IsAnyItemHovered() || ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow))
				return true; // eat mouse clicks ONLY when menu is hovered
		}
	}

	if (!oWndProc)
		return DefWindowProcW(hWnd, uMsg, wParam, lParam);

	return CallWindowProcW(oWndProc, hWnd, uMsg, wParam, lParam);
}

bool init = false;

DWORD WINAPI UnloadThread(LPVOID)
{
	// Let in-flight hook calls leave the DLL, then release MinHook.
	Sleep(100);
	while (g_active_hooks.load() > 0)
		Sleep(10);

	MH_Uninitialize();
	FreeLibraryAndExitThread(g_module, 0);
	return 0;
}

void PrepareUnload()
{
	// Restore the game's window procedure first so no new WndProc calls enter
	// this DLL. In-flight calls are tracked by HookScope.
	if (window && oWndProc)
		SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)oWndProc);

	// Disable every MinHook hook (Present and the game-method hooks). The
	// trampolines are intentionally left alive until UnloadThread runs.
	kiero::shutdown();

	// Drop the extra D3D references this DLL owns. ImGui's backend context is
	// left allocated; it is no longer reachable once the module is unloaded.
	if (mainRenderTargetView) { mainRenderTargetView->Release(); mainRenderTargetView = nullptr; }
	if (pContext) { pContext->Release(); pContext = nullptr; }
	if (pDevice) { pDevice->Release(); pDevice = nullptr; }

	HANDLE hUnload = CreateThread(nullptr, 0, UnloadThread, nullptr, 0, nullptr);
	if (hUnload)
		CloseHandle(hUnload);
}



HRESULT __stdcall hkPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags)
{
	HookScope hook_scope;
	void* m_pThisThread = IL2CPP::Thread::Attach(IL2CPP::Domain::Get());

	if (!init)
	{
		if (SUCCEEDED(pSwapChain->GetDevice(__uuidof(ID3D11Device), (void**)&pDevice)))
		{
			pDevice->GetImmediateContext(&pContext);
			DXGI_SWAP_CHAIN_DESC sd;
			pSwapChain->GetDesc(&sd);
			window = sd.OutputWindow;
			ID3D11Texture2D* pBackBuffer = nullptr;
			pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer);
			if (pBackBuffer)
			{
				pDevice->CreateRenderTargetView(pBackBuffer, NULL, &mainRenderTargetView);
				pBackBuffer->Release();
			}
			InitImGui();
			ImGui::GetIO().Fonts->AddFontDefault();
			// Subclass the window only after ImGui has a context.
			oWndProc = (WNDPROC)SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)WndProc);
			// Grab A shader Here If You want
			init = true;
		}

		else
		{
			if (m_pThisThread)
				IL2CPP::Thread::Detach(m_pThisThread);
			return oPresent(pSwapChain, SyncInterval, Flags);
		}
	}

	auto begin_scene = [&]() {
		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();
	};

	auto end_scene = [&]() {
		ImGui::Render();
	};

	ImGui::GetIO().MouseDrawCursor = show_menu;
	begin_scene();

	if (show_menu)
		DrawMenu();

	end_scene();

	if (GetAsyncKeyState(g_keybind_values[g_unload_key_index]) & 1)
		g_unload_requested.store(true);
	else if (GetAsyncKeyState(g_keybind_values[g_hide_menu_key_index]) & 1)
		show_menu = !show_menu;

	pContext->OMSetRenderTargets(1, &mainRenderTargetView, NULL);
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

	IL2CPP::Thread::Detach(m_pThisThread);

	HRESULT result = oPresent(pSwapChain, SyncInterval, Flags);
	if (g_unload_requested.load())
		PrepareUnload();
	return result;
}

void initchair()
{
	if (!initvars())
		return;
	find_sigs();
	EnableHooks();
	if (kiero::bind(8, (void**)&oPresent, hkPresent) != kiero::Status::Success)
		printf("[ DEBUG ] failed to bind IDXGISwapChain::Present\n");
}

DWORD WINAPI MainThread(LPVOID lpReserved)
{
	bool init_hook = false;
	do
	{
		if (kiero::init(kiero::RenderType::D3D11) == kiero::Status::Success)
		{
			initchair();
			init_hook = true;
		}
		else
		{
			Sleep(100);
		}
	} while (!init_hook);
	return TRUE;
}

BOOL WINAPI DllMain(HMODULE mod, DWORD reason, LPVOID lpReserved)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		g_module = mod;
		DisableThreadLibraryCalls(mod);
		CreateThread(nullptr, 0, MainThread, mod, 0, nullptr);
	}
	return TRUE;
}
