#pragma once
#include <windows.h>

namespace IL2CPP
{
	struct SData
	{
		HMODULE m_hGameAseembly = 0;

		struct SFunctions
		{
			void* m_pClassFromName = nullptr;
			void* m_pClassGetMethodFromName = nullptr;
			void* m_pDomainGet = nullptr;
			void* m_pDomainGetAssemblies = nullptr;
			void* m_pThreadAttach = nullptr;
			void* m_pThreadDetach = nullptr;
		};
		SFunctions Functions;
	};
	extern SData Data;
}
