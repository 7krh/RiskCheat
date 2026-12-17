#pragma once

namespace IL2CPP
{
	namespace Class
	{
		Unity::il2cppClass* Find(const char* m_pName);

		namespace Utils
		{
			void* GetMethodPointer(Unity::il2cppClass* m_pClass, const char* m_pMethodName, int m_iArgs = -1);
		}
	}
}
