#include "il2cpp_resolver.hpp"

namespace IL2CPP
{
	bool Initialize(bool m_bWaitForModule)
	{
		if (m_bWaitForModule)
		{
			while (!Data.m_hGameAseembly)
			{
				Data.m_hGameAseembly = GetModuleHandleA(IL2CPP_MAIN_MODULE);
				Sleep(1000); // Prevent high CPU usage!
			}
		}
		else
		{
			Data.m_hGameAseembly = GetModuleHandleA(IL2CPP_MAIN_MODULE);
			if (!Data.m_hGameAseembly) return false;
		}

		auto m_pResolve = [](const char* m_pName) -> void*
		{
			return reinterpret_cast<void*>(GetProcAddress(Data.m_hGameAseembly, m_pName));
		};

		Data.Functions.m_pClassFromName				= m_pResolve(IL2CPP_CLASS_FROM_NAME_EXPORT);
		Data.Functions.m_pClassGetMethodFromName	= m_pResolve(IL2CPP_CLASS_GET_METHOD_FROM_NAME_EXPORT);
		Data.Functions.m_pDomainGet					= m_pResolve(IL2CPP_DOMAIN_GET_EXPORT);
		Data.Functions.m_pDomainGetAssemblies		= m_pResolve(IL2CPP_DOMAIN_GET_ASSEMBLIES_EXPORT);
		Data.Functions.m_pThreadAttach				= m_pResolve(IL2CPP_THREAD_ATTACH_EXPORT);
		Data.Functions.m_pThreadDetach				= m_pResolve(IL2CPP_THREAD_DETACH_EXPORT);

		return Data.Functions.m_pClassFromName &&
			   Data.Functions.m_pClassGetMethodFromName &&
			   Data.Functions.m_pDomainGet &&
			   Data.Functions.m_pDomainGetAssemblies &&
			   Data.Functions.m_pThreadAttach &&
			   Data.Functions.m_pThreadDetach;
	}
}
