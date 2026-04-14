#pragma once
#include <vector>
#include <map>
#include <unordered_map>
#include <string>

#include <iostream>

namespace Lists2
{
    // Others
    const std::vector<const char*> List = { "Currency", "Consumables" };
    const std::vector<const char*> List2 = { "Single Gallery Number", "Multiple Gallery Numbers" };
    const std::vector<const char*> CampaignWorldList = { "Pixelated World", "Block world", "Crossed Worlds", "Virtual Worlds" };
    const std::vector<const char*> ConsumablesList = { "Novice Chest", "Fighter Chest", "Winner Chest", "25% Booster", "50% Booster", "100% Booster", "200% Booster", "Event Booster", "VIP", "War Hero Chest" };
    const std::vector<const char*> WeaponRarities = { "Common", "Uncommon", "Rare", "Epic", "Legendary", "Mythical" };
    const std::vector<const char*> GameModesList = { "Deathmatch", "Team Fight", "Duels", "Point Capture", "Free Play", "Battle Royale", "Team Strike", "Raids Easy", "Raids Medium", "Raids Hard", "Tournament" };
    const std::vector<const char*> ClanRanks = { "None", "Newbie", "Recruit", "Fighter", "Warrior", "Lieutenant", "Captain", "Major", "Lt. Colonel", "Colonel", "General", "Emperor" };
    const std::vector<const char*> EmojiList = { "Smile_1_1", "Smile_1_2", "Smile_1_3", "Smile_1_4", "Smile_1_5", "Smile_1_6", "Smile_1_7", "Smile_1_8", "Smile_1_9", "Smile_1_10", "Smile_1_11", "Smile_1_12", "Smile_1_13", "Smile_1_14", "Smile_1_15", "Smile_1_16", "Smile_1_17", "Smile_1_18", "Smile_1_19", "Smile_1_20", "Smile_2_2", "Smile_2_3", "Smile_2_4", "Smile_2_5", "Smile_2_6", "Smile_2_7", "Smile_2_8", "Smile_2_9", "Smile_2_10", "Smile_2_11", "Smile_2_12", "Smile_2_13", "Smile_2_14", "Smile_2_15", "Smile_2_16", "Smile_2_17", "Smile_2_18", "Smile_2_19", "Smile_2_20" };
    const std::vector<const char*> CurrencyList = { "GemsCurrency", "Coins", "ClanSilver", "ClanLootBoxPoints", "Coupons", "PixelPassCurrency", "RouletteAdsCurrency", "RouletteAdsSpin", "PixelBucks", "BattlePassCurrency", "CurrencyCompetitionTier1", "CurrencyCompetitionTier2" };

    // ImGui
   
    //
    // Strings
    inline std::vector<std::string> WeaponsList;
    inline std::vector<std::string> GadgetsList;
    inline std::vector<std::string> ModulesList;

    inline std::vector<std::string> ArmorsList;
    inline std::vector<std::string> HatsList;
    inline std::vector<std::string> BootsList;
    inline std::vector<std::string> MasksList;
    inline std::vector<std::string> CapesList;

    inline std::vector<std::string> PetsList;

    inline std::vector<std::string> AvatarsList;
    inline std::vector<std::string> ShovelsList;
    inline std::vector<std::string> GlidersList;
    inline std::vector<std::string> TrailsList;
    inline std::vector<std::string> VehiclesList;

    inline std::vector<std::string> LobbiesList;

    // Indexes
    inline std::vector<int> WeaponsIndex;
    inline std::vector<int> GadgetsIndex;
    inline std::vector<int> ModulesIndex;

    inline std::vector<int> ArmorsIndex;
    inline std::vector<int> HatsIndex;
    inline std::vector<int> BootsIndex;
    inline std::vector<int> MasksIndex;
    inline std::vector<int> CapesIndex;

    inline std::vector<int> PetsIndex;

    inline std::vector<int> AvatarsIndex;
    inline std::vector<int> ShovelsIndex;
    inline std::vector<int> GlidersIndex;
    inline std::vector<int> TrailsIndex;
    inline std::vector<int> VehiclesIndex;

    inline std::vector<int> LobbiesIndex;

    // ItemRecord stuff
    enum ItemRarity { Common, Uncommon, Rare, Epic, Legendary, Mythic, None = -1 };
    inline std::string rarityNameFromEnum(int rarity)
    {
        switch (rarity) {
        case ItemRarity::Common:
            return "Common";
            break;
        case ItemRarity::Uncommon:
            return "Uncommon";
            break;
        case ItemRarity::Rare:
            return "Rare";
            break;
        case ItemRarity::Epic:
            return "Epic";
            break;
        case ItemRarity::Legendary:
            return "Legendary";
            break;
        case ItemRarity::Mythic:
            return "Mythic";
            break;
        case ItemRarity::None:
        default:
            return "None";
            break;
        }
    }

    enum ItemCategory { PrimaryCategory, BackupCategory, MeleeCategory, SpecilCategory, SniperCategory, PremiumCategory, _None = -1 };
    inline std::string categoryNameFromEnum(int category)
    {
        switch (category) {
        case ItemCategory::PrimaryCategory:
            return "Primary";
            break;
        case ItemCategory::BackupCategory:
            return "Backup";
            break;
        case ItemCategory::MeleeCategory:
            return "Melee";
            break;
        case ItemCategory::SpecilCategory:
            return "Special";
            break;
        case ItemCategory::SniperCategory:
            return "Sniper";
            break;
        case ItemCategory::PremiumCategory:
            return "Heavy";
            break;
        case ItemCategory::_None:
        default:
            return "None";
            break;
        }
    }
}