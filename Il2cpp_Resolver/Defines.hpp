#pragma once

#ifndef IL2CPP_MAIN_MODULE
	#define IL2CPP_MAIN_MODULE "GameAssembly.dll"
#endif

#define IL2CPP_CLASS_FROM_NAME_EXPORT				"il2cpp_class_from_name"
#define IL2CPP_CLASS_GET_METHOD_FROM_NAME_EXPORT	"il2cpp_class_get_method_from_name"
#define IL2CPP_DOMAIN_GET_EXPORT					"il2cpp_domain_get"
#define IL2CPP_DOMAIN_GET_ASSEMBLIES_EXPORT			"il2cpp_domain_get_assemblies"
#define IL2CPP_THREAD_ATTACH_EXPORT					"il2cpp_thread_attach"
#define IL2CPP_THREAD_DETACH_EXPORT					"il2cpp_thread_detach"

// Calling Convention
#define IL2CPP_CALLING_CONVENTION __fastcall*
