#pragma once
#include <Json.hpp>
#include <vector> 
#include <string> 
#include <fstream> 
#include <iterator>     
#include <Windows.h> 
#include <atomic>


namespace SimpleFilePicker {
	inline std::string result_path = "";
	inline std::atomic<bool> is_ready = false;
	inline void OpenDialogThread() {
		OPENFILENAMEA ofn;
		CHAR szFile[260] = { 0 };

		ZeroMemory(&ofn, sizeof(ofn));
		ofn.lStructSize = sizeof(ofn);
		ofn.hwndOwner = NULL;
		ofn.lpstrFile = szFile;
		ofn.nMaxFile = sizeof(szFile);
		ofn.lpstrFilter = "PNG Files\0*.png\0";
		ofn.nFilterIndex = 1;
		ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

		// This line waits, but it's on the other thread, so the game doesn't freeze.
		if (GetOpenFileNameA(&ofn) == TRUE) {
			result_path = ofn.lpstrFile;
		}
		else {
			result_path = ""; // User cancelled
		}

		// Flip the switch to "ON" to tell the main game thread we're done.
		is_ready = true;
	}
}

// UI-related constant lists for dropdowns.
inline const std::vector<const char*> WeaponRarities = { "Common", "Uncommon", "Rare", "Epic", "Legendary", "Mythical" };
inline const std::vector<const char*> WeaponActionType = { "Name", "Gallery Number", "Index" };

namespace Variables
{
	// --- Data structure for targeted ID spoofing ---
	struct FoundStringInstance {
		LPVOID address;
		std::string identifier;
	};
	inline std::vector<FoundStringInstance> foundInstances;

	inline bool RequestOpenFile = false;
	/* JSON */
	inline bool CheckSlots[3] = { false };
	inline nlohmann::ordered_json TutorialSlot;
	inline nlohmann::ordered_json ModuleSlot;

	/* TEXT BUFFERS & STRINGS */
	inline char ClanNameColor[100] = "sigma";
	inline char EventInput[100] = "update_progress";
	inline char EventInput1[100] = "update_progress";
	inline char EventInput2[100] = "create_gifts";
	inline char EventInput3[100] = "update_progress";
	inline char CommandInput[1000000] = "{}";
	inline char characterIdBuffer[15] = "";
	inline char StealSkinIDBuffer[15] = "";
	inline char CommandInput1[1000000] = "{}";
	inline char CommandInput2[1000000] = "{}";
	inline char CommandInput3[1000000] = "{}";
	inline char SpoofIDBuffer[20] = "0";
	inline char AccountNameBuffer[20] = "";
	inline char usernameEditBuffer[100] = "";
	inline char idChangeBuffer[20] = "";
	inline char targetPlayerIDBuffer[20] = "";
	inline char newPlayerIDBuffer[20] = "";
	inline char SkinNameBuffer[128] = ""; // Buffer for the ImGui input text
	inline std::string SelectedSkinFilePath;
	inline std::string SelectedSkinFileName;
	inline char SendChatInput[128] = "Nova >> discord.gg/pgcentral";
	inline char EmojiInput[128] = "Smile_1_1";
	inline char WeaponInput[128] = "weapon_ak_48";
	inline char customSlotsBuffer[1000000] = ""; // Increased size just in case
	inline char WeaponAddBuffer[128] = "";
	inline char WeaponRemoveBuffer[128] = "";
	inline char CraftableWeaponBuffer[128] = ""; // Buffer for the new searchable combo
	// Player & Game Info
	inline std::string GameVersion = "-", PlayerID = "-", PlayerUsername = "-", ClanID = "-", savedPlayerProgressJson = "", newPlayerID = "";
	inline std::string WebsocketStatus = "Inactive", CommandStatus = "-", DevCommandStatus = "-";
	inline int SandboxHeartCount;
	inline int SandboxWingsCount;
	inline int SandboxDiscoCount;
	inline int SandboxHeadCount;
	inline int SandboxBearCount;
	inline int MapIndex = 1001;
	inline int PlayerLimit = 0;
	inline int SpoofLimit = 1;
	inline std::string AUTH_PlayerToken = "";
	inline bool TokenLogin = false;         // The trigger from the "Login" button
	inline bool AUTH_LoginWithToken = false; // Internal flag for the hook
	inline bool OutputTokenTrigger = false;  // The trigger from "Output Token" button
	inline int KeyCount;
	inline bool SendFakeKill = false;
	inline char FakeKillKiller[256] = "test1";
	inline char FakeKillVictim[256] = "test2";

	// For Custom System Message
	inline bool SendCustomSystemMessage = false;
	inline char CustomSystemMessage[256] = "discord.gg/pgcentral";
	inline bool SetSandboxHeart = false;
	inline bool SetSandboxWings = false;
	inline bool SetSandboxDisco = false;
	inline bool SetSandboxHead = false;
	inline bool SetSandboxBear = false;
	inline bool forceFreeSteamPurchase = false;
	inline bool idatest = false;
	inline bool SetKeys = false;
	inline bool forceUnlockAllDlc = true;
	inline bool SpawnSingleOnMe = false;
	inline bool SpawnSingleOnAll = false;
	inline bool SpawnBonusCircle = false;
	inline bool SpawnBonusBox = false;
	// New variable for Paying User status
	inline bool SetPayingUser = false;
	// Gifting Data
	inline std::vector<std::string> currentGiftItems;
	inline char NiggerPrice[100] = "";


	/* UI STATE VALUES (int, float, etc.) */
	inline int ProfileAvatarType = 0;
	inline int ProfileBackgroundType = 0;
	inline int ProfileFrameType = 0;
	inline int WeaponAddStartIndex = 0;
	inline int WeaponAddEndIndex = 10;
	inline int WeaponRemoveStartIndex = 0;
	inline int WeaponRemoveEndIndex = 10;
	inline int WeaponAddLevel = 65;
	inline int WeaponAddRarity = 5;
	inline int WeaponAddType = 0;
	inline int WeaponRemoveType = 0;
	inline int selectedWeaponAddComboIndex = -1;
	inline int selectedWeaponRemoveComboIndex = -1;
	inline int selectedCraftableWeaponIndex = -1; // State for the craftable weapon combo
	inline int WeaponPartAmount = 250; // State for the parts slider
	inline int AdderLevel = 65;
	inline int CurrencyType, CurrencyAmount = 0;
	inline int ConsumableType, ConsumableAmount = 0;
	inline int GoblinDays = 0;
	inline int GameMode, WinsAmount = 0;
	inline int Kills, Deaths, HeadShots, KillStreak, WinStreak, MonthlyAmount = 0;
	inline int ClanRank = 11, RankPoints = 120000, ClanWarID = 0, ClanLevel = 2;
	inline int ModuleType, ModuleAmount, ModuleLevel = 9;
	inline int ValorAmount = 50, ValorRepeats = 50;
	inline int LogoType = 0;
	inline int SpoofID = 0;
	inline int capturedPlayerID = 0;
	inline int selectedSlotIndex = 2;
	inline int weaponEditLevel = 65;
	inline int weaponEditRarity = 5;
	inline int currencyEditCoins = 999999;
	inline int currencyEditGems = 999999;
	inline int selectedInstanceIndex = -1;
	inline int overrideCurrencyIndex = 0;
	inline int overridePrice = 0;
	inline float DimAmmount = 0.8f;
	inline int PlayerLevel = 1;
	inline int playerXP = 0;
	inline int SelectedBonusTypeIndex = 0;
	inline int WeaponStart = 0, WeaponEnd = 10;
	inline int ExpAmount = 10000;
	inline int ExpCause = 0;
	inline int CurrencyCause = 0;
	inline int manualIndexToCall = 0;
	inline int CrownsAmount = 1000;
	inline float SpawnerYHeight = 10.0f;
	inline int PassDayCount = 50;
	inline int MaxTierNumber = 69696969;

	/* ACTION FLAGS (booleans) */
	inline bool UseDefaultRarity = false;
	inline bool UploadCustomSkin = false;
	inline bool GiftTest = false;
	inline bool SetRank, AddUltimatumBR = false, CompleteTutorial, SetGoblinsPositive = false, SetGoblinsNegative = false, BugClanFort = false, UnBugClanFort = false;
	inline bool AddWin, MonthlyStats, MonthlyWins, MonthlyGames = false;
	inline bool AddBadge, RemoveBadge = false;
	inline bool SetClanFort, SetClanTank = false, PriceModifier = false;
	inline bool EditClanLogo, EditClanName = false;
	inline bool SpendCurrency, AddConsumable, AddModule, AddAllModules, UpgradeModule, UpgradeAllModules = false;
	inline bool AddValor, CompleteClanTasks = false;
	inline bool SendCommand1, SendCommand2, SendCommand3, BRGUNSPAWNER = false, BRGUNSPAWNER2 = false, ApplySlots = false, SafeMode = false, LocalProgress = false, ResetSlots = false, ApplyLocalProgress = false, GetPlayerProgress = false, ApplyPlayerProgress = false, applySlotChanges = false, applyIdChange = false;
	inline bool ApplyManualIDSpoof = false;
	inline bool forceRelogin = false;
	inline bool scanForId = false;
	inline bool LogMethods = false;
	inline bool Chams = false;
	inline bool DumpShadersOnce = false;
	inline bool Chams_ShowTeammates = false; // NEW


	// This is a "firewall". If the buffer above overflows, it will write into this
	// useless padding instead of corrupting the important index below.
	inline char _chams_padding_[256] = { 0 };

	
	inline float Chams_OccludedColor_Enemy[4] = { 1.f, 0.f, 0.2f, 0.8f };   // Default Red for enemies
	inline float Chams_OccludedColor_Team[4] = { 1.f, 0.f, 1.f, 0.8f };     // Default Pink for teammates

	// This is the color for when a player is visible (not through a wall).
	// Note: You must set Z-Test to "Visible Only" or "Always" to see this color.
	inline float Chams_VisibleColor[4] = { 0.f, 1.f, 0.5f, 0.8f };

	// Extra effect colors
	inline float Chams_WireframeColor[4] = { 0.f, 1.f, 1.f, 1.f };
	inline float Chams_OutlineColor[4] = { 0.f, 0.5f, 1.f, 1.f };
	inline float Chams_FresnelColor[4] = { 0.f, 1.f, 1.f, 1.f };

	// Sliders for shader effects
	inline float Chams_FresnelPower = 3.0f;
	inline float Chams_FresnelIntensity = 1.5f;
	inline float Chams_OutlineWidth = 0.03f;
	inline float Chams_OutlineGlow = 0.5f;
	inline float Chams_WireframeThickness = 0.85f;
	inline float Chams_WireframeGlow = 1.2f;
	inline float Chams_ScanlineSpeed = 2.0f;
	inline float Chams_ScanlineScale = 20.0f;
	inline float Chams_ScanlineIntensity = 0.3f;
	inline float Chams_PulseSpeed = 1.5f;
	inline float Chams_PulseIntensity = 0.4f;
	inline float Chams_Brightness = 1.2f;

	// Dropdown for rendering mode
	// 8 = Always, 4 = Less or Equal (Visible only), 2 = Greater (Occluded/Wallhack only)
	inline int Chams_ZTest = 8;
	inline bool EnableUnlimitedBonuses = false;
	inline bool SpawnBonusTrigger = false;
	inline bool SpawnGunPrefab = false;
	inline bool BonusTrap = false;
	inline bool SmallBonusTrap = false;
	inline int  BonusToSpawnType = 0; // Will correspond to the enum
	inline bool LoadCustomShaderTrigger = false;
	inline bool RescanAllShadersTrigger = false;
	inline bool FreePurchases_Enabled = true;
	inline float glow_range = 70.0f;
	inline float glow_intensity = 0.60f;
	inline std::vector<std::string> ShaderList;
	inline std::vector<const char*> ShaderListItems;
	inline int  SelectedShaderIndex = -1;
	inline char SelectedShaderName[256] = "Custom/NovaChams";
	inline bool Chams_UseSelectedShaderOnly = true;
	inline bool Chams_EnableEmission = true;
	inline bool LogPhotonEvents = true;
	inline bool LogPhotonPackets = true;
	    // Enable/disable the packet logger
	inline bool SendCustomPhotonPacket = false; // A trigger button for your menu

	// --- For the custom packet sender ---
	inline int CustomPacket_EventCode = 0;
	inline char CustomPacket_ContentBuffer[1024] = "{\"252\": 1}"; // Example content (Hashtable key-value)
	inline int CustomPacket_ReceiverGroup = 0; // 0=Others, 1=All, 2=MasterClient
	inline bool CustomPacket_SendReliable = true;
	inline float Chams_EmissionStrength = 1.5f;
	inline float Chams_Glossiness = 5.0f;
	inline float Chams_RimPower = 5.0f;
	inline bool forceFullRelogin = false;
	inline bool callManualIndex = false;
	inline std::string Chams_ShaderName = "Custom/NovaChams"; // The name of thi wou currently active shader
	inline bool replaceSelectedId = false;
	inline bool Snowflakes = true, Background = true;
	inline bool FreeShop = false;
	inline bool triggerObjectScan = false;
	inline std::vector<std::string> discoveredObjects;
	inline int Chams_TargetIndex = 0;
	inline bool Chams_ApplyToTarget = false;
	inline bool Test = false;
	inline bool AddAllAvatars = false;
	inline bool AddIndividualAvatar = false;
	inline bool LoadoutFixer = false;
	inline bool AddAllFrames = false;
	inline bool priceSpoofer = false;
	inline bool AddIndividualFrame = false;
	inline bool AddAllBackgrounds = false;
	inline bool AddIndividualBackground = false;
	inline bool spoofCharacterLogin = false;
	inline bool AddCurrency = false;
	inline bool forceTest1 = false, forceTest2 = false, forceTest3 = false, forceTest4 = false;
	inline bool characterlog = false;
	inline bool SetCurrency = false;
	inline bool ChangeAccountName = false;
	inline bool CreationDate = false;
	inline bool SetLevel = false;
	inline bool SendCommand = false;
	inline bool AutoReload = true;
	inline bool ReloadSocket = false;
	inline bool StreamProof = false;
	inline bool LogWebsocket = true;
	inline bool KillAll = false;
	
	inline bool InfiniteAmmo = false;
	inline bool MassKill = false;
	inline bool SendChat = false;
	inline bool ChatLoop = false;
	inline bool SendChatNova = false;

	inline bool Godmode = false;
	inline bool isHooked = false;
	inline bool EnableSocket = false;
	inline bool AutoSpawnItems = false;
	inline bool AfkAdder = false;
	inline bool AddWeapon = false;
	inline bool RemoveWeapon = false;
	inline bool AddSelectedWeapons = false;
	inline bool RemoveSelectedWeapons = false;
	inline bool AddAllWeapons = false;
	inline bool RemoveAllWeapons = false;
	inline bool AddDlcWeapons = false;         // NEW FLAG
	inline bool AddWeaponParts = false;        // NEW FLAG
	inline bool AddAllWeaponParts = false;
	inline bool EventWeapon = true;
	inline bool AutoUpgrade = true;
	inline bool AddWeapons = false;
	inline bool PixelPass = false;
	inline bool AddExp = false;
	inline bool wsAllWeapons = false;
	inline bool wsAllArmor = false;
	inline bool wsAddCurrency = false;
	inline bool wsSpendCurrency = false;
	inline bool SetLevelFix = false;
	inline bool AddCrowns = false;
	inline bool DumpGame = false;
	inline bool DumpOfferItemTypes = false;
	inline bool DumpItemRecord = false;
	inline bool XPSpoofer = false;
	inline bool StealPlayerSkins = false;
	inline bool CustomBattlepassSender = false;
	inline bool GiftingPassSender = false; // <-- NEW Gifting Flag
	inline bool GiftTester = false; // <-- NEW Gifting Flag

	//esp
	inline bool ESP_Enabled = false;
	inline bool ESP_OnlyInMatch = false;
	inline bool ESP_Box = false;
	inline int  ESP_BoxType = 1; // 0 = Full, 1 = Corner
	inline bool ESP_Snaplines = false;
	inline int  ESP_SnaplinePos = 0; // 0 = Bottom, 1 = Center, 2 = Top
	inline bool ESP_Healthbar = false;
	inline bool ESP_Names = false;
	inline bool ESP_ShowAimPoints = false;
	inline bool ESP_Teammates = false;
	inline bool Xray_Enabled = false;
	inline bool SpawnWeaponTest = false;
	inline bool Triggerbot_Enabled = false;
	inline bool TestSystemMessage2 = false;
	inline bool TestSystemMessage1 = false;
	inline bool SpawnItem = false;
	inline int spawner_selected_type_index = 2;
	inline char spawner_prefab_buffer[256] = "Weapon834";
	inline int spawner_ammo_in_clip = 10;
	inline int spawner_max_ammo = 10;
	inline std::string KeyLotteryCause = "68";
	inline bool spawner_on_everyone = false;
	inline bool spawner_circle_mode = false;
	inline bool PlayerDown = false;
	inline bool DownTeam = false;
	// For "Spawn All"
	inline bool trigger_spawn_all = false;
	inline std::atomic<bool> is_spawning_all = false;
	inline int spawn_all_current_weapon_id = 0;
	inline std::chrono::steady_clock::time_point spawn_all_last_tick;
	inline long long spawn_all_delay_ms = 0;
	// Add these globals
	inline IL2CPP::Object* gMyPlayerMoveC = nullptr;  // NEW
	// For "Tornado"
	inline float Aimbot_HeadOffset = 0.50f;
	inline float Aimbot_BodyOffset = 0.20f;
	inline bool Aimbot_Enabled = false;  // NEW
	inline bool ESP_DrawFovCircle = false;  // NEW
	inline float Aimbot_FOV = 200.0f;  // NEW
	inline float Aimbot_Smoothing = 0.5f;  // NEW (0-1, lower = smoother)
	inline bool Aimbot_AimHead = true;  // NEW
	inline bool Aimbot_VisibleOnly = true;  // NEW
	inline bool trigger_spawn_tornado = false;
	inline std::atomic<bool> is_spawning_tornado = false;
	inline int tornado_current_weapon_id = 0;
	inline float tornado_current_angle = 0.0f;
	inline float tornado_current_height = 0.0f;
	inline float tornado_current_radius = 15.0f; // Start wide
	inline std::chrono::steady_clock::time_point tornado_last_tick;
	inline bool SpawnItemTeammate = false;
	inline bool SpawnItemAll = false;
	inline bool SpawnItemCircle = false;
	inline bool SpawnItemKit = false;
	inline bool SpawnRandomGuns = false;
	inline bool NovaKitSpamActive = false;
	inline bool NovaKitSpamActive2 = false;
	inline bool NovaSpamCrash = false;
	inline std::chrono::steady_clock::time_point NovaKitSpamStartTime;
	inline bool EnableFly = false;
	inline float FlySpeed = 0.2f;
	inline float FlyGravityOverride = 0.0f; // 0 = no gravity while flying
	inline bool FlyNoclip = false; // Pass through walls
	// Kit Maker
	inline bool KitMaker = false;

	struct KitItem {
		int type = 0; // 0=Weapon, 1=Gadget, 2=Consumable
		char nameBuffer[256] = "";
		int selectedIndex = -1;
	};

	inline std::vector<KitItem> KitItems; // Dynamic size
inline int CurrentKitSlots = 6; // Current number of slots (1-15)
	inline bool SpawnKitOnSelf = true;
	inline bool SpawnKitOnTeammates = false;
	inline bool SpawnKitOnEveryone = false;
	/* UTILITY FUNCTIONS */
	inline static const std::string base64_chars =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"abcdefghijklmnopqrstuvwxyz"
		"0123456789+/";

	inline std::string Base64Encode(unsigned char const* bytes_to_encode, unsigned int in_len) {
		std::string ret;
		int i = 0;
		int j = 0;
		unsigned char char_array_3[3];
		unsigned char char_array_4[4];

		while (in_len--) {
			char_array_3[i++] = *(bytes_to_encode++);
			if (i == 3) {
				char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
				char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
				char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
				char_array_4[3] = char_array_3[2] & 0x3f;

				for (i = 0; (i < 4); i++)
					ret += base64_chars[char_array_4[i]];
				i = 0;
			}
		}

		if (i) {
			for (j = i; j < 3; j++)
				char_array_3[j] = '\0';

			char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
			char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
			char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);

			for (j = 0; (j < i + 1); j++)
				ret += base64_chars[char_array_4[j]];

			while ((i++ < 3))
				ret += '=';
		}
		return ret;
	}

	// --- File Reading Function ---
	inline std::vector<unsigned char> ReadFileBytes(const std::string& filepath) {
		std::ifstream file(filepath, std::ios::binary);
		if (!file) {
			return {}; // Return empty vector on failure
		}
		// Read the file into a buffer
		return std::vector<unsigned char>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	}

	// --- Random String Generators ---
	inline std::string GenerateRandomDigits(int length) {
		std::string result;
		for (int i = 0; i < length; ++i) {
			result += std::to_string(rand() % 10);
		}
		return result;
	}

	inline std::string GenerateRandomHex(int length) {
		const char hex_chars[] = "0123456789abcdef";
		std::string result;
		for (int i = 0; i < length; ++i) {
			result += hex_chars[rand() % 16];
		}
		return result;
	}
}