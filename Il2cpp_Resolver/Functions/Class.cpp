#include "../Includes.hpp"

namespace IL2CPP
{
	namespace Class
	{
		Unity::il2cppClass* Find(const char* m_pName)
		{
			if (!m_pName) return nullptr;

			size_t m_sAssembliesCount = 0U;
			Unity::il2cppAssembly** m_pAssemblies = Domain::GetAssemblies(&m_sAssembliesCount);
			if (!m_pAssemblies || m_sAssembliesCount == 0U) return nullptr;

			std::string m_sNamespace;
			const char* m_pNamespace = "";
			const char* m_pNameSpaceEnd = strrchr(m_pName, '.');
			if (m_pNameSpaceEnd)
			{
				m_sNamespace.assign(m_pName, static_cast<size_t>(m_pNameSpaceEnd - m_pName));
				m_pNamespace = m_sNamespace.c_str();
				m_pName = m_pNameSpaceEnd + 1;
			}

			Unity::il2cppClass* m_pClassReturn = nullptr;
			for (size_t i = 0U; m_sAssembliesCount > i; ++i)
			{
				Unity::il2cppAssembly* m_pAssembly = m_pAssemblies[i];
				if (!m_pAssembly || !m_pAssembly->m_pImage) continue;

				m_pClassReturn = reinterpret_cast<Unity::il2cppClass*(IL2CPP_CALLING_CONVENTION)(void*, const char*, const char*)>(Data.Functions.m_pClassFromName)(m_pAssembly->m_pImage, m_pNamespace, m_pName);
				if (m_pClassReturn) break;
			}

			return m_pClassReturn;
		}

		namespace Utils
		{
			void* GetMethodPointer(Unity::il2cppClass* m_pClass, const char* m_pMethodName, int m_iArgs)
			{
				if (!m_pClass || !m_pMethodName || !Data.Functions.m_pClassGetMethodFromName)
					return nullptr;

				Unity::il2cppMethodInfo* pMethod = reinterpret_cast<Unity::il2cppMethodInfo*(IL2CPP_CALLING_CONVENTION)(void*, const char*, int)>(Data.Functions.m_pClassGetMethodFromName)(m_pClass, m_pMethodName, m_iArgs);
				if (!pMethod) return nullptr;

				return pMethod->m_pMethodPointer;
			}
		}
	}
}
