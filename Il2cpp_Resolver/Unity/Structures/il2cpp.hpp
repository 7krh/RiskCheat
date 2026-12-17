#pragma once

namespace Unity
{
	struct il2cppImage
	{
		const char* m_pName;
		const char* m_pNameNoExt;
	};

	struct il2cppAssembly
	{
		il2cppImage* m_pImage;
	};

	struct il2cppMethodInfo
	{
		void* m_pMethodPointer;
	};

	struct il2cppClass;
}
