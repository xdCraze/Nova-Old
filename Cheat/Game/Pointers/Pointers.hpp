#pragma once

namespace Pointers
{
	// Dummy Pointers
	IL2CPP::Object* SocketInstance = nullptr;

	// Assemblies
	constexpr const char* CoreModule = "UnityEngine.CoreModule.dll";

	// Pointer Wrapper
	namespace Json
	{
		IL2CPP::Wrapper::Method<IL2CPP::Object* (IL2CPP::String*)> Decode;
		IL2CPP::Wrapper::Method<IL2CPP::String* (IL2CPP::Object*)> Encode;
	}
	namespace Slots
	{
		void (*ApplySlots)(IL2CPP::Object* slots);
	}
	
	namespace Profile
	{
		IL2CPP::Wrapper::Method<IL2CPP::String* ()> GetVersion, GetID, GetUsername;
		IL2CPP::Wrapper::Method<int()> GetLevel;
	}

	// Initializate
	void Init()
	{
		// JSON methods
		{
			Json::Decode = GetMethodPointer("BestHTTP.JSON.Json", "Decode");
			Json::Encode = GetMethodPointer("BestHTTP.JSON.Json", "Encode");
		}

		// Profile methods
		{
			Profile::GetVersion = GetMethodPointer("UnityEngine.Application", "get_version", CoreModule);
			Profile::GetID = GetMappedPointer("ProfileClass", Indexes::GetID);
			Profile::GetUsername = GetMethodPointer("ProfileController", Indexes::GetUsername);
			Profile::GetLevel = GetMethodPointer("ExperienceController", Indexes::GetLevel);
		}
		// Content Register Method
		{
			//Pointers::ContentRegister::GetInstance = GetMappedPointer("ContentRegister", 0x47);
			//Pointers::ContentRegister::GetRegisterList = GetMappedPointer("ContentRegister", 0x54);
			//Pointers::ContentRegister::GetItemIndex = GetMappedPointer("ContentRegister", 0x4f);
		}

	}
}