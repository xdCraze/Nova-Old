#pragma once

#include <Unity/IL2CPP.hpp>
#include "Hooks.hpp"

namespace Cache
{
	// Use 'inline' to allow the function's body to exist in the header file.
	inline size_t hash_pair(const std::pair<std::string, std::string>& p)
	{
		auto h1 = std::hash<std::string>{}(p.first);
		auto h2 = std::hash<std::string>{}(p.second);
		return h1 ^ (h2 << 1);
	}

	// Use 'inline' on global variables (C++17+) to allow them to be defined in the header.
	inline std::unordered_map<std::string, IL2CPP::Image*> assemblies;
	inline std::unordered_map<std::pair<std::string, std::string>, IL2CPP::Class*, decltype(&hash_pair)> classes{ 0, hash_pair };

	// Use 'inline' for the function definition in the header.
	inline IL2CPP::Class* GetClass(const std::string& className, const std::string& assembly = "Assembly-CSharp.dll")
	{
		const auto key = std::make_pair(assembly, className);

		if (auto it = classes.find(key); it != classes.end())
		{
			return it->second;
		}

		auto& assemblyPtr = assemblies.try_emplace(assembly, IL2CPP::Domain().OpenAssembly(assembly)).first->second;
		auto klass = assemblyPtr->GetClass(className);

		classes[key] = klass;
		return klass;
	}
	inline IL2CPP::Class* GetMappedClass(const std::string& mappedClassName)
	{
		return IL2CPP::ClassMapping::GetClass(mappedClassName.c_str());
	}
}
enum class OfferItemType
{
	None = 0,
	Weapon = 10,
	Armor = 20,
	Mask = 30,
	Hat = 40,
	Boots = 50,
	Cape = 60,
	Skin = 65,
	Gadget = 70,
	Pet = 80,
	Egg = 83,
	LobbyItem = 85,
	FortItem = 90,
	Gems = 1000,
	Coins = 1010,
	Leprechaun = 1020,
	WeaponUpgrade = 1030,
	GachaFreeSpin = 1040,
	EventCurrency = 1050,
	VIP = 1060,
	Parts = 1070,
	Royale = 1080,
	BattlePassLevel = 1090,
	BattlePassExp = 1100,
	BattlePassCurrency = 1110,
	GoldenSkin = 1120,
	EventChest = 1130,
	CraftCurrency = 1140,
	Module = 1150,
	ModulePoint = 1155,
	ModuleChest = 1160,
	WeaponSkin = 1170,
	ClanCurrency = 1180,
	Coupons = 1190,
	Currency = 1200,
	Character = 1210,
	ClanShields = 1220,
	ClanLootBox = 1230,
	ClanPlaceable = 1240,
	ClanPlaceablePoint = 1250,
	Detail = 1300,
	WeaponLevelUpgrade = 1310,
	PlayerBuff = 1320,
	ClanBuff = 1330,
	WeaponQualityUpgrade = 1340,
	ArmorSkin = 1350,
	ClanBuilding = 1360,
	ClanBuildingPoint = 1370,
	FreeUpgrade = 1380,
	Chest = 1390,
	Exp = 1400,
	Stats = 1410,
	ModeSlots = 1420,
	Executable = 1430,
	Tank = 1440,
	VIP20 = 1450,
	LootBox = 1460,
	Graffiti = 1470,
	PixelPassExp = 1490,
	ClanRankExperience = 1500,
	WearSkin = 1510,
	Applicable = 1520,
	CraftSet = 1530,
	FeatureExp = 1540,
	PackagedItem = 1550,
	Achievement = 1560,
	ExpirySimple = 1570,
	Static = 1580,
	GemsHarvester = 1590,
	TreasureMap = 1600
};

static const std::map<std::string, int> offerItemType = {
			 {"None", 0},
			 {"Weapon", 10},
			 {"Armor", 20},
			 {"Mask", 30},
			 {"Hat", 40},
			 {"Boots", 50},
			 {"Cape", 60},
			 {"Skin", 65},
			 {"Gadget", 70},
			 {"Pet", 80},
			 {"Egg", 83},
			 {"LobbyItem", 85},
			 {"FortItem", 90},
			 {"Gems", 1000},
			 {"Coins", 1010},
			 {"Leprechaun", 1020},
			 {"WeaponUpgrade", 1030},
			 {"GachaFreeSpin", 1040},
			 {"EventCurrency", 1050},
			 {"VIP", 1060},
			 {"Parts", 1070},
			 {"Royale", 1080},
			 {"BattlePassLevel", 1090},
			 {"BattlePassExp", 1100},
			 {"BattlePassCurrency", 1110},
			 {"GoldenSkin", 1120},
			 {"EventChest", 1130},
			 {"CraftCurrency", 1140},
			 {"Module", 1150},
			 {"ModulePoint", 1155},
			 {"ModuleChest", 1160},
			 {"WeaponSkin", 1170},
			 {"ClanCurrency", 1180},
			 {"Coupons", 1190},
			 {"Currency", 1200},
			 {"Character", 1210},
			 {"ClanShields", 1220},
			 {"ClanLootBox", 1230},
			 {"ClanPlaceable", 1240},
			 {"ClanPlaceablePoint", 1250},
			 {"Detail", 1300},
			 {"WeaponLevelUpgrade", 1310},
			 {"PlayerBuff", 1320},
			 {"ClanBuff", 1330},
			 {"WeaponQualityUpgrade", 1340},
			 {"ArmorSkin", 1350},
			 {"ClanBuilding", 1360},
			 {"ClanBuildingPoint", 1370},
			 {"FreeUpgrade", 1380},
			 {"Chest", 1390},
			 {"Exp", 1400},
			 {"Stats", 1410},
			 {"ModeSlots", 1420},
			 {"Executable", 1430},
			 {"Tank", 1440},
			 {"VIP20", 1450},
			 {"LootBox", 1460},
			 {"Graffiti", 1470},
			 {"PixelPassExp", 1490},
			 {"ClanRankExperience", 1500},
			 {"WearSkin", 1510},
			 {"Applicable", 1520},
			 {"CraftSet", 1530},
			 {"FeatureExp", 1540},
			 {"PackagedItem", 1550},
			 {"Achievement", 1560},
			 {"ExpirySimple", 1570},
			 {"Static", 1580},
			 {"GemsHarvester", 1590},
			 {"TreasureMap", 1600}
};

// Method Helpers
template<typename T>
LPVOID GetMethodPointer(const std::string& className, const T& methodIdentifier, const std::string& assembly = "Assembly-CSharp.dll")
{
	if (auto targetClass = Cache::GetClass(className, assembly))
	{
		if constexpr (std::is_integral_v<T>)
		{
			if (auto method = targetClass->GetMethod(methodIdentifier))
			{
				return method->GetPointer();
			}
		}
		else if constexpr (std::is_pointer_v<T>)
		{
			if (auto method = targetClass->GetMethodByPattern(*methodIdentifier))
			{
				return method->GetPointer();
			}
		}
		else if constexpr (std::is_convertible_v<T, std::string>)
		{
			if (auto method = targetClass->GetMethod(methodIdentifier))
			{
				return method->GetPointer();
			}
		}
	}
	throw std::runtime_error("Failed to get method pointer");
}

LPVOID GetMappedPointer(std::string_view className, std::string_view methodName)
{
	if (auto klass = IL2CPP::ClassMapping::GetClass(className.data()))
	{
		if (auto method = klass->GetMethod(methodName.data()))
		{
			return method->GetPointer();
		}
	}
	throw std::runtime_error("Mapped class method not found");
}

LPVOID GetMappedPointer(std::string_view className, uint64_t index)
{
	if (auto klass = IL2CPP::ClassMapping::GetClass(className.data()))
	{
		if (auto method = klass->GetMethod(index))
		{
			return method->GetPointer();
		}
	}
	throw std::runtime_error("Mapped class method not found");
}

LPVOID GetMappedPointer(std::string_view className, IL2CPP::SignaturePattern* pattern)
{
	if (auto klass = IL2CPP::ClassMapping::GetClass(className.data()))
	{
		if (auto method = klass->GetMethodByPattern(*pattern))
		{
			return method->GetPointer();
		}
	}
	throw std::runtime_error("Mapped class method not found");
}

// Hook Helpers
template<typename Identifier>
void HookMethod(const std::string& className, const Identifier& methodIdentifier, LPVOID detour, LPVOID* original, const std::string& assembly = "Assembly-CSharp.dll")
{
	auto address = GetMethodPointer(className, methodIdentifier, assembly);
	AttachHook(address, detour, original);
}

template<typename Identifier>
void HookMappedMethod(std::string_view className, const Identifier& methodIdentifier, LPVOID detour, LPVOID* original)
{
	if (auto klass = IL2CPP::ClassMapping::GetClass(className.data()))
	{
		if constexpr (std::is_convertible_v<Identifier, std::string_view>)
		{
			if (auto method = klass->GetMethod(methodIdentifier))
			{
				AttachHook(method->GetPointer(), detour, original);
				return;
			}
		}
		else if constexpr (std::is_integral_v<Identifier>)
		{
			if (auto method = klass->GetMethod(methodIdentifier))
			{
				AttachHook(method->GetPointer(), detour, original);
				return;
			}
		}
		else if constexpr (std::is_pointer_v<Identifier>)
		{
			if (auto method = klass->GetMethodByPattern(*methodIdentifier))
			{
				AttachHook(method->GetPointer(), detour, original);
				return;
			}
		}
		throw std::runtime_error("Method not found in mapped class");
	}
	throw std::runtime_error("Mapped class not found");
}

void HookMethodOffset(uint64_t offset, LPVOID detour, LPVOID* original)
{
	static const auto moduleBase = reinterpret_cast<uint64_t>(GetModuleHandleA("GameAssembly.dll"));
	AttachHook(reinterpret_cast<LPVOID>(moduleBase + offset), detour, original);
}

// Field Helpers
template<typename T>
void SetField(IL2CPP::Object* instance, std::string_view fieldName, T value)
{
	if (!instance) throw std::invalid_argument("Null object instance");
	auto& field = instance->GetFieldRef<T>(fieldName.data());
	field = value;
}