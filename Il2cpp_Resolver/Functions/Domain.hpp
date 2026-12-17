#pragma once

namespace IL2CPP
{
	namespace Domain
	{
		static void* Get()
		{
			if (!Data.Functions.m_pDomainGet)
				return nullptr;

			return reinterpret_cast<void*(IL2CPP_CALLING_CONVENTION)()>(Data.Functions.m_pDomainGet)();
		}

		static Unity::il2cppAssembly** GetAssemblies(size_t* m_pSize)
		{
			if (!Data.Functions.m_pDomainGetAssemblies || !m_pSize)
				return nullptr;

			void* m_pDomain = Get();
			if (!m_pDomain)
				return nullptr;

			return reinterpret_cast<Unity::il2cppAssembly**(IL2CPP_CALLING_CONVENTION)(void*, size_t*)>(Data.Functions.m_pDomainGetAssemblies)(m_pDomain, m_pSize);
		}
	}
}
