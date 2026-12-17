#pragma once
#include "Includes.hpp"

namespace IL2CPP
{
	// Resolves the GameAssembly exports that the remaining resolver code uses.
	// bWaitForModule waits until GameAssembly.dll has been loaded.
	bool Initialize(bool m_bWaitForModule = false);
}
