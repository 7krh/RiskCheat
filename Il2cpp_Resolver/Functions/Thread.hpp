#pragma once
#include <Defines.hpp>
#include <Data.hpp>

namespace IL2CPP
{
	namespace Thread
	{
		static void* Attach(void* m_pDomain)
		{
			if (!Data.Functions.m_pThreadAttach)
				return nullptr;

			return reinterpret_cast<void*(IL2CPP_CALLING_CONVENTION)(void*)>(Data.Functions.m_pThreadAttach)(m_pDomain);
		}

		static void Detach(void* m_pThread)
		{
			if (!m_pThread || !Data.Functions.m_pThreadDetach)
				return;

			reinterpret_cast<void(IL2CPP_CALLING_CONVENTION)(void*)>(Data.Functions.m_pThreadDetach)(m_pThread);
		}
	}
}
