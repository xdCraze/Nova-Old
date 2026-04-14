#pragma once

#include "Commands.hpp"

#include <Obfusheader.hpp>
#include <Windows.h>
#include "WeaponData.h" 
#include <psapi.h>
#include <algorithm>
#include <iostream> 
#include <string>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <random>

// Manually define the operators for ImVec2 to solve the compiler errors.
static inline ImVec2 operator+(const ImVec2& lhs, const ImVec2& rhs) { return ImVec2(lhs.x + rhs.x, lhs.y + rhs.y); }
static inline ImVec2 operator-(const ImVec2& lhs, const ImVec2& rhs) { return ImVec2(lhs.x - rhs.x, lhs.y - rhs.y); }

using json = nlohmann::ordered_json;

namespace PixelTime { class Player; }

// Enum for the item spawner
enum class PickUpObjectType : int
{
    None = 0,
    Gadget = 1,
    Weapon = 2,
    Consumable = 3,
    Bonus = 4,
    GadgetFromChest = 5,
    WeaponFromChest = 6,
    ConsumableFromChest = 7,
    BonusFromChest = 8,
    Portalium = 9
};

namespace Pointers
{
    namespace Websocket
    {
        inline void (*ApplySlots)(IL2CPP::Object* slots) = nullptr;
    }
    namespace Time {
        inline float (*DeltaTime)() = nullptr;  // NEW
    }

    namespace Screen {
        inline int (*GetWidth)() = nullptr;  // NEW
        inline int (*GetHeight)() = nullptr;  // NEW
    }

    namespace Physics {
        inline bool (*Raycast)(Ray ray, RaycastHit* hitInfo, float maxDistance) = nullptr;  // NEW
    }

    namespace GameObject {
        inline int (*GetInstanceID)(IL2CPP::Object* obj) = nullptr;  // NEW
    }
    namespace AssetBundle // NEW: For loading your custom shader
    {
        inline IL2CPP::Object* (*LoadFromFile)(IL2CPP::String* path) = nullptr;
        inline IL2CPP::Object* (*LoadAsset)(IL2CPP::Object* instance, IL2CPP::String* name, IL2CPP::Object* type) = nullptr;
    }
    
    namespace Component { inline IL2CPP::Object* (*GetTransform)(void*) = nullptr; }
    namespace Transform {
        inline Vector3(*GetPosition)(IL2CPP::Object*) = nullptr;
        inline Vector3(*GetForward)(IL2CPP::Object*) = nullptr;
        inline void(*SetPosition)(IL2CPP::Object*, Vector3) = nullptr; // ADD THIS
        inline Quaternion(*GetRotation)(IL2CPP::Object* transform) = nullptr;  // NEW
        inline void (*SetRotation)(IL2CPP::Object* transform, Quaternion rotation) = nullptr;  // NEW
        inline void (*LookAt)(IL2CPP::Object* transform, Vector3 worldPosition) = nullptr;  // NEW
    }
    namespace Camera
    {
        inline IL2CPP::Object* (*GetMain)() = nullptr;
        inline Vector3(*WorldToScreenPoint)(void*, Vector3) = nullptr;
        inline void* (*GetCameraFromBase)(void*) = nullptr;
    }
    namespace NetworkStartTableHooks
    {
        // Helper to log skin data to console/file
        void LogSkinAction(const std::string& actionName, const std::string& details) {
            std::string logMsg = "[SkinLogger] " + actionName + ": " + details;
            printf("%s\n", logMsg.c_str());

            // Optional: Write to a log file if you want
            std::ofstream logFile("skin_log.txt", std::ios_base::app);
            if (logFile.is_open()) {
                auto now = std::chrono::system_clock::now();
                auto in_time_t = std::chrono::system_clock::to_time_t(now);
                logFile << std::put_time(std::localtime(&in_time_t), "[%X] ") << logMsg << std::endl;
            }
        }

        // 1. SetMySkin(byte[] _skinByte) - Index 0xba
        // This is the main one for custom skins
        void (*SetMySkin_o)(IL2CPP::Object*, IL2CPP::Array<uint8_t>*);
        void SetMySkin_hk(IL2CPP::Object* instance, IL2CPP::Array<uint8_t>* skinBytes)
        {
            if (skinBytes) {
                int len = skinBytes->GetLength();
                std::stringstream ss;
                ss << "Received Byte Array. Length: " << len << " bytes. ";

                // Preview first 5 bytes to verify data
                ss << "Preview: ";
                for (int i = 0; i < (len > 5 ? 5 : len); i++) {
                    // CHANGED: At(i) -> Get(i)
                    ss << std::hex << std::setw(2) << std::setfill('0') << (int)skinBytes->Get(i) << " ";
                }
                LogSkinAction("SetMySkin (Bytes)", ss.str());
            }
            else {
                LogSkinAction("SetMySkin (Bytes)", "Called with NULL bytes");
            }

            return SetMySkin_o(instance, skinBytes);
        }

        // 2. SetMySkinFromName(string _skinName) - Index 0xbb
        // Used for equipping existing/purchased skins
        void (*SetMySkinFromName_o)(IL2CPP::Object*, IL2CPP::String*);
        void SetMySkinFromName_hk(IL2CPP::Object* instance, IL2CPP::String* skinName)
        {
            std::string name = skinName ? skinName->ToString() : "null";
            LogSkinAction("SetMySkinFromName", "Name: " + name);

            return SetMySkinFromName_o(instance, skinName);
        }

        // 3. SetMySkinLocal(string str1, string str2) - Index 0xbc
        // Usually used for UI previews or local updates
        void (*SetMySkinLocal_o)(IL2CPP::Object*, IL2CPP::String*, IL2CPP::String*);
        void SetMySkinLocal_hk(IL2CPP::Object* instance, IL2CPP::String* str1, IL2CPP::String* str2)
        {
            std::string s1 = str1 ? str1->ToString() : "null";
            std::string s2 = str2 ? str2->ToString() : "null";
            LogSkinAction("SetMySkinLocal", "Arg1: " + s1 + ", Arg2: " + s2);

            return SetMySkinLocal_o(instance, str1, str2);
        }

        // 4. sendMySkin() - Index 0xbf
        // The network sync function
        void (*SendMySkin_o)(IL2CPP::Object*);
        void SendMySkin_hk(IL2CPP::Object* instance)
        {
            LogSkinAction("sendMySkin", "Sync function called!");

            // Note: You can call SetMySkin_o here with custom bytes if you want to force a skin override 
            // right before it sends to the server.

            return SendMySkin_o(instance);
        }
    }
    namespace AuthDC
    {
        // Instance (void* I)
        inline void* (*GetInstance)() = nullptr; // 0x19

        // GetToken (gT)
        // Source: Pointer<monoString* (void*)>gT;
        // We define it returning String*, taking void* (Instance)
        inline IL2CPP::String* (*GetToken)(void* instance) = nullptr;

        // Dictionary Hook Target (0x64)
        inline IL2CPP::Object* (*GetTokenDictionary)(IL2CPP::Object* instance, IL2CPP::Array<uint8_t>* byteArr) = nullptr;

        // Reset/Trigger Methods (Void methods)
        inline void (*ForceInit)(IL2CPP::Object*) = nullptr;       // 0x13
        inline void (*ForceDisconnect)(IL2CPP::Object*) = nullptr; // 0x53
    }
    namespace PlayerDamageable
    {
        inline bool (*IsEnemyTo)(IL2CPP::Object*, void*) = nullptr;
        inline bool (*IsDead)(IL2CPP::Object*) = nullptr;
    }
    namespace ItemPrice
    {
        // Pointer for the get_Price method
        inline int (*get_Price)(IL2CPP::Object* instance) = nullptr;
        inline void (*ctor_price_currency)(IL2CPP::Object* instance, int price, IL2CPP::String* currency) = nullptr;
    }
    namespace PlayerMoveC
    {
          inline void* (*GetBaseCamera)(void*) = nullptr;
        inline float (*GetHealth)(void*) = nullptr;
        inline float (*GetMaxHealth)(void*) = nullptr;
        inline void (*SetHealth)(IL2CPP::Object* instance, float health) = nullptr;
        inline void (*SetXrayShader)(IL2CPP::Object* instance, bool active) = nullptr;
        inline void (*ShotPressed)(IL2CPP::Object* instance, bool pressed) = nullptr;
        inline void (*SendChat)(IL2CPP::Object* instance, IL2CPP::String* text, bool clanMode, IL2CPP::String* iconName) = nullptr;
        inline void (*SystemMessageFunc)(IL2CPP::Object*, IL2CPP::String*, int, IL2CPP::String*, IL2CPP::String*, int, Color, IL2CPP::String*) = nullptr;
    }
    
    namespace PickupObjectController
    {
        inline IL2CPP::FieldInfo* s_Instance = nullptr;
        inline void (*AddPickUpObject)(IL2CPP::Object* instance, int type, IL2CPP::Array<IL2CPP::Object*>* args) = nullptr;
    }
    namespace TextMesh { inline IL2CPP::String* (*GetText)(IL2CPP::Object*) = nullptr; }
    namespace InAppBonusesController { inline bool (*IsInMatch)() = nullptr; }

    // --- Pointers for Chams ---
    namespace Shader {
        inline IL2CPP::Object* (*Find)(IL2CPP::String* name) = nullptr;
    }
    namespace Material {
        inline void (*ctor)(IL2CPP::Object* instance, IL2CPP::Object* shader) = nullptr;
        inline void (*SetInt)(IL2CPP::Object* instance, IL2CPP::String* name, int value) = nullptr;
        inline void (*SetFloat)(IL2CPP::Object* instance, IL2CPP::String* name, float value) = nullptr; // ADD THIS LINE
        inline void (*SetColor)(IL2CPP::Object* instance, IL2CPP::String* name, Color color) = nullptr;
        inline void (*set_Shader)(IL2CPP::Object* instance, IL2CPP::Object* shader) = nullptr;
        inline IL2CPP::Object* (*get_Shader)(IL2CPP::Object* instance) = nullptr;
    }
    namespace Resources {
        inline IL2CPP::Array<IL2CPP::Object*>* (*FindObjectsOfTypeAll)(IL2CPP::Object* type) = nullptr; // UnityEngine.Resources.FindObjectsOfTypeAll(Type)
    }
    namespace Object {
        inline IL2CPP::String* (*get_name)(IL2CPP::Object*) = nullptr; // UnityEngine.Object.get_name
    }
    namespace Renderer {
        inline IL2CPP::Array<IL2CPP::Object*>* (*get_materials)(IL2CPP::Object* instance) = nullptr;
        inline void (*set_materials)(IL2CPP::Object* instance, IL2CPP::Array<IL2CPP::Object*>* materials) = nullptr;
        inline IL2CPP::Object* (*GetMaterial)(IL2CPP::Object* instance) = nullptr;
    }
    // --- End Chams Pointers ---
}
int (*ItemPrice_get_Price_o)(IL2CPP::Object* instance);

// Our hook function for standard items
int ItemPrice_get_Price_hk(IL2CPP::Object* instance)
{
    if (Variables::FreePurchases_Enabled)
    {
        return 0; // Return 0 for standard price checks
    }
    return ItemPrice_get_Price_o(instance);
}

// Original function pointer for Offer.get_Price()
IL2CPP::Object* (*Offer_get_Price_o)(IL2CPP::Object* instance);

// Our hook function for special offers/bundles
IL2CPP::Object* Offer_get_Price_hk(IL2CPP::Object* instance)
{
    if (Variables::FreePurchases_Enabled && Pointers::ItemPrice::ctor_price_currency)
    {
        // Get the ItemPrice class using its mapped name
        auto itemPriceClass = Cache::GetMappedClass("ItemPriceClass");
        if (itemPriceClass)
        {
            // ============================ THE FIX ============================
            // Use the guaranteed low-level IL2CPP function to create a new object instance
            IL2CPP::Object* fakeFreePrice = reinterpret_cast<IL2CPP::Object*>(
                IL2CPP::IMPORT::il2cpp_object_new(
                    reinterpret_cast<IL2CPP::IMPORT::Il2CppClass*>(itemPriceClass)
                )
                );
            // ===============================================================

            if (fakeFreePrice)
            {
                // Call the original constructor on our new instance to initialize it
                Pointers::ItemPrice::ctor_price_currency(
                    fakeFreePrice,
                    0,
                    IL2CPP::String::Create("G")
                );

                // Return our new fake "free" object
                return fakeFreePrice;
            }
        }
    }

    // If disabled or something failed, call the original function
    return Offer_get_Price_o(instance);
}
namespace ShaderScanner {

    // Helper: build a System.Type from a namespace + class name by scanning loaded IL2CPP assemblies
    static IL2CPP::Object* GetSystemTypeByNsName(const char* namespc, const char* name) {
        // Domain
        IL2CPP::IMPORT::Il2CppDomain* domain = IL2CPP::IMPORT::il2cpp_domain_get();
        if (!domain) return nullptr;

        // Assemblies
        size_t asmCount = 0;
        const IL2CPP::IMPORT::Il2CppAssembly** assemblies =
            IL2CPP::IMPORT::il2cpp_domain_get_assemblies(domain, &asmCount);
        if (!assemblies || asmCount == 0) return nullptr;

        for (size_t i = 0; i < asmCount; ++i) {
            const IL2CPP::IMPORT::Il2CppAssembly* asmb = assemblies[i];
            if (!asmb) continue;

            const IL2CPP::IMPORT::Il2CppImage* image = IL2CPP::IMPORT::il2cpp_assembly_get_image(asmb);
            if (!image) continue;

            // Try to find class in this image
            IL2CPP::IMPORT::Il2CppClass* klass =
                IL2CPP::IMPORT::il2cpp_class_from_name(image, namespc, name);
            if (!klass) continue;

            // Convert Class -> Type -> System.Type (Il2CppReflectionType)
            const IL2CPP::IMPORT::Il2CppType* il2cppType =
                IL2CPP::IMPORT::il2cpp_class_get_type(klass); // returns const Il2CppType*
            if (!il2cppType) continue;

            IL2CPP::Object* typeObj =
                (IL2CPP::Object*)IL2CPP::IMPORT::il2cpp_type_get_object(il2cppType);
            if (typeObj) return typeObj;
        }
        return nullptr;
    }

    // Convenience: parse "UnityEngine.Shader" into namespace + name
    static IL2CPP::Object* GetSystemTypeFull(const char* fullClassName) {
        if (!fullClassName) return nullptr;

        // Find the last dot to split namespace and class name
        const char* lastDot = strrchr(fullClassName, '.');
        const char* nsPart = "";
        const char* namePart = fullClassName;

        if (lastDot && *(lastDot + 1)) {
            static char nsBuf[128];
            size_t nsLen = (size_t)(lastDot - fullClassName);
            if (nsLen >= sizeof(nsBuf)) nsLen = sizeof(nsBuf) - 1;
            memcpy(nsBuf, fullClassName, nsLen);
            nsBuf[nsLen] = '\0';
            nsPart = nsBuf;
            namePart = lastDot + 1;
        }

        return GetSystemTypeByNsName(nsPart, namePart);
    }

    static void GatherLoadedShaders(std::set<std::string>& out) {
        if (!Pointers::Resources::FindObjectsOfTypeAll || !Pointers::Object::get_name) return;

        // 1) Direct Shader assets currently loaded
        IL2CPP::Object* shaderType = GetSystemTypeFull("UnityEngine.Shader");
        if (shaderType != nullptr) {
            IL2CPP::Array<IL2CPP::Object*>* arr =
                Pointers::Resources::FindObjectsOfTypeAll(shaderType);
            if (arr != nullptr) {
                const size_t len = arr->GetLength();
                for (size_t i = 0; i < len; ++i) {
                    IL2CPP::Object* obj = arr->Get(i);
                    if (!obj) continue;
                    IL2CPP::String* name = Pointers::Object::get_name(obj);
                    if (name) out.insert(name->ToString());
                }
            }
        }

        // 2) Shaders referenced by loaded Renderers -> Materials
        IL2CPP::Object* rendererType = GetSystemTypeFull("UnityEngine.Renderer");
        if (rendererType != nullptr) {
            IL2CPP::Array<IL2CPP::Object*>* arr =
                Pointers::Resources::FindObjectsOfTypeAll(rendererType);
            if (arr != nullptr) {
                const size_t rlen = arr->GetLength();
                for (size_t i = 0; i < rlen; ++i) {
                    IL2CPP::Object* renderer = arr->Get(i);
                    if (!renderer || !Pointers::Renderer::get_materials) continue;

                    IL2CPP::Array<IL2CPP::Object*>* mats =
                        Pointers::Renderer::get_materials(renderer);
                    if (!mats) continue;

                    const size_t mlen = mats->GetLength();
                    for (size_t m = 0; m < mlen; ++m) {
                        IL2CPP::Object* mat = mats->Get(m);
                        if (!mat || !Pointers::Material::get_Shader) continue;

                        IL2CPP::Object* sh = Pointers::Material::get_Shader(mat);
                        if (!sh) continue;

                        IL2CPP::String* name = Pointers::Object::get_name(sh);
                        if (name) out.insert(name->ToString());
                    }
                }
            }
        }
    }
    
    static void ProbeCommonShaderNames(std::set<std::string>& out) {
        if (!Pointers::Shader::Find) return;

        static const char* candidates[] = {
            // Wireframe hopes
            "Hidden/Internal-Wireframe", "FX/Wireframe", "Wireframe",

            // Built-in dependable
            "Hidden/Internal-Colored", "Sprites/Default", "UI/Default",
            "Unlit/Color", "Unlit/Transparent", "Unlit/Texture",

            // Legacy particle looks
            "Legacy Shaders/Particles/Additive",
            "Legacy Shaders/Particles/Alpha Blended",
            "Legacy Shaders/Particles/Multiply",
            "Legacy Shaders/Particles/VertexLit Blended",

            // Legacy transparent
            "Legacy Shaders/Transparent/Diffuse",
            "Legacy Shaders/Transparent/Cutout/Diffuse",

            // Skyboxes
            "Skybox/6 Sided", "Skybox/Cubemap", "Skybox/Procedural",

            // Mobile
            "Mobile/Diffuse",
            "Mobile/Unlit (Supports Lightmap)",
            "Mobile/Particles/Additive",
            "Mobile/Particles/Alpha Blended",

            // URP
            "Universal Render Pipeline/Unlit",
            "Universal Render Pipeline/Lit",
            "Hidden/Universal Render Pipeline/FallbackError",
            "Hidden/Universal Render Pipeline/Blit",
            "Hidden/Universal Render Pipeline/DepthCopy",
            "Hidden/Universal Render Pipeline/ColorCopy",

            // HDRP
            "HDRP/Unlit",
            "Hidden/HDRP/Blit",
            "Hidden/HDRP/Clear",
        };

        const size_t N = sizeof(candidates) / sizeof(candidates[0]);
        for (size_t i = 0; i < N; ++i) {
            const char* name = candidates[i];
            IL2CPP::Object* s = Pointers::Shader::Find(IL2CPP::String::Create(name));
            if (s) out.insert(name);
        }
    }

    static void DumpAll(bool alsoProbeCommonNames = true) {
        std::set<std::string> names;
        GatherLoadedShaders(names);
        if (alsoProbeCommonNames) ProbeCommonShaderNames(names);

        if (names.empty()) {
            printf("[ShaderScanner] No shaders found (consider loading more scenes or bundles first).\n");
            return;
        }
        printf("[ShaderScanner] ---- %zu shader(s) ----\n", names.size());
        for (std::set<std::string>::const_iterator it = names.begin(); it != names.end(); ++it) {
            printf("  %s\n", it->c_str());
        }
        printf("[ShaderScanner] ------------------------\n");
    }
}
void Dictionary_SetItem(IL2CPP::Object* dictInstance, std::string key, std::string value)
{
    if (!dictInstance) return;
    IL2CPP::IMPORT::Il2CppClass* klass = IL2CPP::IMPORT::il2cpp_object_get_class(reinterpret_cast<IL2CPP::IMPORT::Il2CppObject*>(dictInstance));
    const IL2CPP::IMPORT::MethodInfo* method = IL2CPP::IMPORT::il2cpp_class_get_method_from_name(klass, "set_Item", 2);
    if (method) {
        void* args[] = { (void*)IL2CPP::String::Create(key.c_str()), (void*)IL2CPP::String::Create(value.c_str()) };
        IL2CPP::IMPORT::il2cpp_runtime_invoke(method, dictInstance, args, nullptr);
    }
}
void TriggerAuthReset()
{
    if (!Pointers::AuthDC::GetInstance) return;
    IL2CPP::Object* instance = (IL2CPP::Object*)Pointers::AuthDC::GetInstance();
    if (!instance) return;
    if (Pointers::AuthDC::ForceDisconnect) Pointers::AuthDC::ForceDisconnect(instance);
    if (Pointers::AuthDC::ForceInit) Pointers::AuthDC::ForceInit(instance);
}

// The Hook Definition
IL2CPP::Object* (*GetTokenDictionary_o)(IL2CPP::Object* instance, IL2CPP::Array<uint8_t>* byteArr);

IL2CPP::Object* GetTokenDictionary_hk(IL2CPP::Object* instance, IL2CPP::Array<uint8_t>* byteArr)
{
    // 1. Call original
    IL2CPP::Object* dict = GetTokenDictionary_o(instance, byteArr);

    // 2. Check flag
    if (Variables::AUTH_LoginWithToken)
    {
        if (dict)
        {
            ImGui::InsertNotification({ ImGuiToastType::Info, 2000, OBF("Injecting Token...") });

            // 3. Inject using our helper
            Dictionary_SetItem(dict, "token", Variables::AUTH_PlayerToken);

            ImGui::InsertNotification({ ImGuiToastType::Success, 2000, OBF("Login attempt sent!") });
            Variables::AUTH_LoginWithToken = false;
        }
    }

    return dict;
}

namespace PixelTime
{
#define getByte(s) (s[0] >= 'A' ? ((s[0] & (~0x20)) - 'A' + 0xA) : (s[0] - '0')) << 4 | (s[1] >= 'A' ? ((s[1] & (~0x20)) - 'A' + 0xA) : (s[1] - '0'))
    uintptr_t PatternScan(const char* module, const char* signature) {
        MODULEINFO moduleInfo;
        GetModuleInformation(GetCurrentProcess(), GetModuleHandleA(module), &moduleInfo, sizeof(MODULEINFO));
        uintptr_t startAddress = (uintptr_t)moduleInfo.lpBaseOfDll;
        uintptr_t endAddress = startAddress + moduleInfo.SizeOfImage;

        const char* pat = signature;
        uintptr_t firstMatch = 0;
        for (uintptr_t pCur = startAddress; pCur < endAddress; pCur++) {
            if (!*pat) return firstMatch;
            if (*(PBYTE)pat == '\?' || *(BYTE*)pCur == getByte(pat)) {
                if (!firstMatch) firstMatch = pCur;
                if (!pat[2]) return firstMatch;
                if (*(PWORD)pat == '\?\?' || *(PBYTE)pat != '\?') pat += 3;
                else pat += 2;
            }
            else {
                pat = signature;
                firstMatch = 0;
            }
        }
        return 0;
    }

    void MemoryPatch(uintptr_t address, const std::vector<BYTE>& newBytes) {
        if (address == 0) return;
        DWORD oldProtect;
        VirtualProtect((LPVOID)address, newBytes.size(), PAGE_EXECUTE_READWRITE, &oldProtect);
        memcpy((LPVOID)address, newBytes.data(), newBytes.size());
        VirtualProtect((LPVOID)address, newBytes.size(), oldProtect, &oldProtect);
    }

    static std::map<LPVOID, unsigned char> originalBytesStorage;

    void PatchToRet(LPVOID address)
    {
        if (!address) return;
        if (originalBytesStorage.find(address) == originalBytesStorage.end())
        {
            originalBytesStorage[address] = *(unsigned char*)address;
        }
        DWORD oldProtect;
        if (VirtualProtect(address, 1, PAGE_EXECUTE_READWRITE, &oldProtect))
        {
            *(unsigned char*)address = 0xC3;
            VirtualProtect(address, 1, oldProtect, &oldProtect);
        }
    }

    void RestoreMemory(LPVOID address)
    {
        if (!address || originalBytesStorage.find(address) == originalBytesStorage.end()) return;
        DWORD oldProtect;
        if (VirtualProtect(address, 1, PAGE_EXECUTE_READWRITE, &oldProtect))
        {
            *(unsigned char*)address = originalBytesStorage.at(address);
            VirtualProtect(address, 1, oldProtect, &oldProtect);
        }
    }
    IL2CPP::Object* (*GetFullLocalProgress_ptr)() = nullptr;
    static std::string savedLocalProgressJson = "";

    namespace Websocket
    {
        void UpdateData(const std::string& data)
        {
            if (Pointers::Websocket::ApplySlots && Pointers::Json::Decode)
            {
                IL2CPP::Object* decodedObject = Pointers::Json::Decode(IL2CPP::String::Create(data.c_str()));
                if (decodedObject)
                {
                    Pointers::Websocket::ApplySlots(decodedObject);
                }
            }
        }
    }
    enum class FatalDamageType : int {
        None = 0,
        Health = 1,
        Injured = 2,
        Mech = 3
    };

    enum class DamageType : int {
        None = 0,
        Health = 1,
        Armor = 2,
        Injured = 3,
        Mech = 4
    };

    enum class TypeKills : int {
        none = 0,
        himself = 1,
        headshot = 2,
        explosion = 3,
        zoomingshot = 4,
        flag = 5,
        grenade = 6,
        grenade_hell = 7,
        turret = 8,
        killTurret = 9,
        mech = 10,
        like = 11,
        poison = 12,
        reflector = 13,
        burning = 14,
        pet = 15,
        mob = 16,
        bleeding = 17,
        critical = 18,
        explosionBarrel = 19,
        fortObject = 20,
        headshotCritical = 21,
        zoneHit = 22,
        vehicle = 23,
        weapon = 24
    };
    void LoadCustomChamsBundle()
    {
        const char* bundlePath = "C:\\Users\\leminare\\Downloads\\chams";
        const char* shaderAssetName = "Assets/NovaChams.shader";

        printf("[CUSTOM SHADER] Attempting to load bundle: %s\n", bundlePath);

        if (!Pointers::AssetBundle::LoadFromFile || !Pointers::AssetBundle::LoadAsset) {
            printf("[CUSTOM SHADER] Error: AssetBundle pointers are not resolved!\n");
            return;
        }

        IL2CPP::Object* myBundle = Pointers::AssetBundle::LoadFromFile(IL2CPP::String::Create(bundlePath));
        if (myBundle == nullptr) {
            printf("[CUSTOM SHADER] Failed to load asset bundle. Check path and Unity version.\n");
            ImGui::InsertNotification({ ImGuiToastType::Error, 5000, OBF("Failed to load chams bundle!") });
            return;
        }
        printf("[CUSTOM SHADER] Bundle loaded. Attempting to load asset: %s\n", shaderAssetName);
        IL2CPP::Object* shaderType = ShaderScanner::GetSystemTypeFull("UnityEngine.Shader");
        if (shaderType == nullptr) {
            printf("[CUSTOM SHADER] Error: Could not get System.Type for UnityEngine.Shader.\n");
            ImGui::InsertNotification({ ImGuiToastType::Error, 5000, OBF("IL2CPP Type Error for Shader!") });
            return;
        }
        IL2CPP::Object* shaderAsset = Pointers::AssetBundle::LoadAsset(myBundle, IL2CPP::String::Create(shaderAssetName), shaderType);

        if (shaderAsset != nullptr) {
            printf("[CUSTOM SHADER] Success! Shader '%s' is now in memory.\n", shaderAssetName);
            ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Custom chams shader loaded!") });

          
        }
        else {
            printf("[CUSTOM SHADER] Failed to load asset from bundle. Is the asset name correct?\n");
            ImGui::InsertNotification({ ImGuiToastType::Error, 5000, OBF("Shader not found in bundle!") });
        }
    }

    void RebuildShaderList()
    {
        printf("[SHADERS] Rebuilding shader list...\n");
        std::set<std::string> names;
        ShaderScanner::GatherLoadedShaders(names);
        ShaderScanner::ProbeCommonShaderNames(names);

        Variables::ShaderList.assign(names.begin(), names.end());
        Variables::ShaderListItems.clear();
        Variables::ShaderListItems.reserve(Variables::ShaderList.size());
        for (const auto& name : Variables::ShaderList) {
            Variables::ShaderListItems.push_back(name.c_str());
        }

        // After rebuilding, check if the currently selected shader is still valid.
        bool found = false;
        if (Variables::SelectedShaderIndex != -1) {
            for (size_t i = 0; i < Variables::ShaderList.size(); ++i) {
                if (Variables::ShaderList[i] == Variables::SelectedShaderName) {
                    Variables::SelectedShaderIndex = i;
                    found = true;
                    break;
                }
            }
        }
        if (!found) { // Reset if the old selection is gone
            Variables::SelectedShaderIndex = -1;
            Variables::SelectedShaderName[0] = '\0';
        }

        printf("[SHADERS] Found %zu total unique shaders.\n", Variables::ShaderList.size());

        // ✅ Print all shader names to the console
        printf("[SHADERS] Listing all shader names:\n");
        for (const auto& shaderName : Variables::ShaderList) {
            printf("    %s\n", shaderName.c_str());
        }

        ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Shader list updated!") });
    }
    namespace ContentRegister
    {
        IL2CPP::Object* (*GetInstance)();
        IL2CPP::List<IL2CPP::String*>* (*GetRegisterList)(IL2CPP::Object* instance, int type);
        int (*GetItemIndex)(IL2CPP::Object* instance, int type, IL2CPP::String* key);

        void IterateKeyRegister(int type, std::function<void(IL2CPP::String* x, int index)> callback)
        {
            if (!GetInstance || !GetRegisterList || !GetItemIndex) return;
            auto instance = GetInstance();
            if (!instance) return;
            auto list = GetRegisterList(instance, type);
            if (!list) return;
            list->ForEach([&](IL2CPP::String* x) {
                callback(x, GetItemIndex(instance, type, x));
                });
        }
    }
    namespace OfferItem
    {
        IL2CPP::Object* (*GetItemByString)(IL2CPP::String* id) = nullptr;           // 0x0
        IL2CPP::Object* (*GetItemTyped)(int type, IL2CPP::String* id, int count) = nullptr; // 0x2
        IL2CPP::String* (*GetName)(IL2CPP::Object* instance) = nullptr;             // 0x23
        IL2CPP::String* (*GetNameDefault)(IL2CPP::Object* instance) = nullptr;      // 0x24
        IL2CPP::String* (*GetDescription)(IL2CPP::Object* instance) = nullptr;      // 0x25
        IL2CPP::Object* (*GetCategory)(IL2CPP::Object* instance) = nullptr;         // 0x18
        IL2CPP::Object* (*GetRarity)(IL2CPP::Object* instance) = nullptr;           // 0x19

       

        // --- HELPER: Rarity ID -> String ---
        std::string GetRarityStr(int r) {
            switch (r) {
            case 0: return "Common";
            case 1: return "Uncommon";
            case 2: return "Rare";
            case 3: return "Epic";
            case 4: return "Legendary";
            case 5: return "Mythic";
            default: return "None";
            }
        }

        // --- HELPER: Category ID -> String ---
        std::string GetCategoryStr(int c) {
            // Mapped from your CategoryNames enum
            static const std::map<int, std::string> cats = {
                {0, "Primary"}, {1, "Backup"}, {2, "Melee"}, {3, "Special"}, {4, "Sniper"}, {5, "Heavy"},
                {6, "Hats"}, {7, "Armor"}, {8, "Skins"}, {9, "Capes"}, {10, "Boots"}, {11, "Gear"}, {12, "Mask"},
                {25000, "Pets"}, {30000, "Eggs"}, {220000, "Module"}, {260000, "ArmorSkin"}, {270000, "WearSkin"}
            };
            if (cats.count(c)) return cats.at(c);
            return std::to_string(c);
        }
    }
    struct DumpEntry {
        std::string Category;
        int TypeID;
        int Index;
        IL2CPP::String* RawKey; // Keep the IL2CPP string pointer for lookup
    };

    namespace Math {
        // NEW - Vector3 Distance
        inline float Distance(Vector3 a, Vector3 b) {
            float dx = a.X - b.X;
            float dy = a.Y - b.Y;
            float dz = a.Z - b.Z;
            return sqrtf(dx * dx + dy * dy + dz * dz);
        }

        // NEW - Vector3 Normalize
        inline Vector3 Normalize(Vector3 v) {
            float mag = sqrtf(v.X * v.X + v.Y * v.Y + v.Z * v.Z);
            if (mag > 0.00001f) {
                return { v.X / mag, v.Y / mag, v.Z / mag };
            }
            return { 0, 0, 0 };
        }

        // NEW - Vector3 Slerp
        inline Vector3 Slerp(Vector3 a, Vector3 b, float t) {
            return {
                a.X + (b.X - a.X) * t,
                a.Y + (b.Y - a.Y) * t,
                a.Z + (b.Z - a.Z) * t
            };
        }

        // NEW - Quaternion to Euler
        inline Vector3 QuaternionToEuler(Quaternion q) {
            Vector3 angles;

            // Roll (x-axis)
            float sinr_cosp = 2 * (q.W * q.X + q.Y * q.Z);
            float cosr_cosp = 1 - 2 * (q.X * q.X + q.Y * q.Y);
            angles.X = atan2f(sinr_cosp, cosr_cosp);

            // Pitch (y-axis)
            float sinp = 2 * (q.W * q.Y - q.Z * q.X);
            if (fabsf(sinp) >= 1)
                angles.Y = copysignf(3.14159265f / 2, sinp);
            else
                angles.Y = asinf(sinp);

            // Yaw (z-axis)
            float siny_cosp = 2 * (q.W * q.Z + q.X * q.Y);
            float cosy_cosp = 1 - 2 * (q.Y * q.Y + q.Z * q.Z);
            angles.Z = atan2f(siny_cosp, cosy_cosp);

            // Convert to degrees
            angles.X *= 57.2957795f;
            angles.Y *= 57.2957795f;
            angles.Z *= 57.2957795f;

            return angles;
        }
        inline Quaternion Slerp(Quaternion q1, Quaternion q2, float t) {
            // Ensure t is clamped between 0 and 1
            if (t <= 0.0f) return q1;
            if (t >= 1.0f) return q2;

            // Calculate the dot product
            float dot = q1.X * q2.X + q1.Y * q2.Y + q1.Z * q2.Z + q1.W * q2.W;

            // If the dot product is negative, the quaternions are more than 90 degrees apart.
            // Inverting one of them will give the shorter path.
            if (dot < 0.0f) {
                q2.X = -q2.X; q2.Y = -q2.Y; q2.Z = -q2.Z; q2.W = -q2.W;
                dot = -dot;
            }

            // If the quaternions are very close, use linear interpolation to avoid division by zero
            if (dot > 0.9995f) {
                Quaternion result = {
                    q1.X + t * (q2.X - q1.X),
                    q1.Y + t * (q2.Y - q1.Y),
                    q1.Z + t * (q2.Z - q1.Z),
                    q1.W + t * (q2.W - q1.W)
                };
                // Normalize the result
                float mag = sqrtf(result.X * result.X + result.Y * result.Y + result.Z * result.Z + result.W * result.W);
                if (mag > 0.0001f) {
                    result.X /= mag; result.Y /= mag; result.Z /= mag; result.W /= mag;
                }
                return result;
            }

            // Standard Slerp calculation
            float theta_0 = acosf(dot);        // angle between quaternions
            float theta = theta_0 * t;         // angle for interpolation
            float sin_theta = sinf(theta);     // sine of interpolation angle
            float sin_theta_0 = sinf(theta_0); // sine of total angle

            float s1 = cosf(theta) - dot * sin_theta / sin_theta_0;
            float s2 = sin_theta / sin_theta_0;

            return {
                (s1 * q1.X) + (s2 * q2.X),
                (s1 * q1.Y) + (s2 * q2.Y),
                (s1 * q1.Z) + (s2 * q2.Z),
                (s1 * q1.W) + (s2 * q2.W)
            };
        }

        // NEW - Euler to Quaternion
        inline Quaternion EulerToQuaternion(Vector3 euler) {
            euler.X *= 0.0174532925f; // deg to rad
            euler.Y *= 0.0174532925f;
            euler.Z *= 0.0174532925f;

            float cy = cosf(euler.Z * 0.5f);
            float sy = sinf(euler.Z * 0.5f);
            float cp = cosf(euler.Y * 0.5f);
            float sp = sinf(euler.Y * 0.5f);
            float cr = cosf(euler.X * 0.5f);
            float sr = sinf(euler.X * 0.5f);

            Quaternion q;
            q.W = cr * cp * cy + sr * sp * sy;
            q.X = sr * cp * cy - cr * sp * sy;
            q.Y = cr * sp * cy + sr * cp * sy;
            q.Z = cr * cp * sy - sr * sp * cy;

            return q;
        }
    }
    struct PlayerRender
    {
        Vector3 worldPos, screenHead, screenFeet;
        Vector3 screenAimHead, screenAimBody;
        std::string nickname;
        bool isEnemy;
        IL2CPP::Object* instance;
    };

    class Player
    {
    private:
        IL2CPP::Object* m_Instance;
        struct CachedOffsets
        {
            // ADD myPlayerID_offset HERE
            size_t myPlayerTransform_offset = 0, playerDamageable_offset = 0, nickLabel_offset = 0, mySkinName_offset = 0, isMine_offset = 0, myPlayerID_offset = 0;
        };
        static inline CachedOffsets offsets;
        static inline bool offsets_cached = false;

    public:
        Player(IL2CPP::Object* instance = nullptr) : m_Instance(instance) {}

        static void Cache()
        {
            if (offsets_cached) return;
            auto playerMoveC_class = Cache::GetClass("Player_move_c");
            offsets.myPlayerTransform_offset = playerMoveC_class->GetField("myPlayerTransform")->GetOffset();
            offsets.nickLabel_offset = playerMoveC_class->GetField("nickLabel")->GetOffset();
            offsets.mySkinName_offset = playerMoveC_class->GetField("mySkinName")->GetOffset();


            auto skinName_class = Cache::GetClass("SkinName");
            offsets.isMine_offset = skinName_class->GetField("isMine")->GetOffset();

            offsets.playerDamageable_offset = playerMoveC_class->GetField(0x11c)->GetOffset();

            offsets_cached = true;
        }

        IL2CPP::Object* GetInstance() const { return m_Instance; }
        bool IsValid() const { return m_Instance != nullptr; }

        // ... (Your other existing functions like GetTransform, GetPosition, etc. go here) ...
        IL2CPP::Object* GetTransformComponent() const {
            if (!IsValid()) return nullptr;
            return *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(m_Instance) + offsets.myPlayerTransform_offset);
        }
        IL2CPP::Object* GetTransform() const {
            auto pTransform = GetTransformComponent();
            return (pTransform && Pointers::Component::GetTransform) ? Pointers::Component::GetTransform(pTransform) : nullptr;
        }
        Vector3 GetPosition() const {
            auto transform = GetTransform();
            return (transform && Pointers::Transform::GetPosition) ? Pointers::Transform::GetPosition(transform) : Vector3::Zero();
        }
        IL2CPP::Object* GetPlayerDamageable() const {
            if (!IsValid() || offsets.playerDamageable_offset == 0) return nullptr;
            return *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(m_Instance) + offsets.playerDamageable_offset);
        }
        bool IsMine() const {
            if (!IsValid()) return false;
            void* skinName = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_Instance) + offsets.mySkinName_offset);
            if (!skinName) return false;
            return *reinterpret_cast<bool*>(reinterpret_cast<uintptr_t>(skinName) + offsets.isMine_offset);
        }
        bool IsDead() const {
            auto damageable = GetPlayerDamageable();
            if (!damageable || !Pointers::PlayerDamageable::IsDead) return true;
            return Pointers::PlayerDamageable::IsDead(damageable);
        }
        bool IsEnemyTo(const Player& other) const {
            auto myDamageable = GetPlayerDamageable();
            if (!myDamageable || !other.IsValid() || !Pointers::PlayerDamageable::IsEnemyTo) return false;
            return Pointers::PlayerDamageable::IsEnemyTo(myDamageable, other.GetInstance());
        }
        std::string GetNickname() const {
            if (!IsValid()) return "";
            IL2CPP::Object* nickLabel = *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(m_Instance) + offsets.nickLabel_offset);
            return (nickLabel && Pointers::TextMesh::GetText) ? Pointers::TextMesh::GetText(nickLabel)->ToString() : "Unknown";
        }
        void* GetCamera() const {
            if (!IsValid() || !Pointers::PlayerMoveC::GetBaseCamera || !Pointers::Camera::GetCameraFromBase) return nullptr;
            void* baseCam = Pointers::PlayerMoveC::GetBaseCamera(m_Instance);
            return baseCam ? Pointers::Camera::GetCameraFromBase(baseCam) : nullptr;
        }
        float GetHealth() const {
            return (IsValid() && Pointers::PlayerMoveC::GetHealth) ? Pointers::PlayerMoveC::GetHealth(m_Instance) : 0.0f;
        }
        float GetMaxHealth() const {
            return (IsValid() && Pointers::PlayerMoveC::GetMaxHealth) ? Pointers::PlayerMoveC::GetMaxHealth(m_Instance) : 100.0f;
        }

        // ADD THIS NEW GETTER FUNCTION
        int GetMyPlayerID() const {
            if (!IsValid() || offsets.myPlayerID_offset == 0) return 0;
            return *reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(m_Instance) + offsets.myPlayerID_offset);
        }

        bool operator==(const Player& other) const { return m_Instance == other.m_Instance; }
    };
    struct GiftModel {
        IL2CPP::Object obj;
        IL2CPP::List<IL2CPP::String*>* contents;       // 0x10
        IL2CPP::String* uniqueId;                      // 0x18
        IL2CPP::String* fromUser;                      // 0x20
        IL2CPP::String* forUser;                       // 0x28
        IL2CPP::String* clanId;                        // 0x30
        IL2CPP::String* publicMsg;                     // 0x38
        IL2CPP::String* privateMsg;                    // 0x40
        bool isDev;                                    // 0x48
        bool isOpened;                                 // 0x49
        IL2CPP::String* returnParentId;                // 0x50
        IL2CPP::String* returnChildId;                 // 0x58
        int32_t version;                               // 0x60
        int64_t createTime;                            // 0x68
        IL2CPP::String* promoId;                       // 0x70
        IL2CPP::String* promoPlace;                    // 0x78
        bool isHidden;                                 // 0x80
        bool hideSender;                               // 0x81
    };

    namespace GiftingHooks {

        // --- TOGGLE FOR SPOOFING ---
        static bool g_EnableSpoofing = false;  // Set to true to enable gift replacement

        // --- GAME ALLOCATOR SETUP ---
        // We use the game's own string creation function to prevent crashes in the network thread
        typedef IL2CPP::String* (*il2cpp_string_new_t)(const char* str);
        static il2cpp_string_new_t game_string_new = nullptr;

        IL2CPP::String* SafeString(const char* txt) {
            if (!game_string_new) {
                HMODULE hMod = GetModuleHandle("GameAssembly.dll");
                if (hMod) game_string_new = (il2cpp_string_new_t)GetProcAddress(hMod, "il2cpp_string_new");
            }
            // Use game allocator if available, else fallback to internal create
            return game_string_new ? game_string_new(txt) : IL2CPP::String::Create(txt);
        }

        // --- LOGGING HELPER ---
        std::string GetStrSafe(IL2CPP::String* s) {
            // Safety check to prevent crashing if a string pointer is null
            if (!s) return "null";
            // Ensure your SDK's ToString() also has null checks! 
            return s->ToString();
        }

        void LogGiftState(GiftModel* gift, std::string stateLabel) {
            if (!gift) return;

            json j;
            j["State"] = stateLabel;

            // IDs & Strings
            j["PromoID"] = GetStrSafe(gift->promoId);
            j["PromoPlace"] = GetStrSafe(gift->promoPlace);
            j["From"] = GetStrSafe(gift->fromUser);
            j["To"] = GetStrSafe(gift->forUser);
            j["ClanID"] = GetStrSafe(gift->clanId);
            j["IsDev"] = gift->isDev;

            // Contents (The items inside)
            std::vector<std::string> items;
            if (gift->contents) {
                gift->contents->ForEach([&](IL2CPP::String* s) {
                    if (s) items.push_back(GetStrSafe(s));
                    });
            }
            j["Contents"] = items;

            std::string dump = j.dump(4);
            printf("%s\n", dump.c_str());

            // Save to file
            std::ofstream log("Gift_Trace_Log.json", std::ios_base::app);
            if (log.is_open()) log << dump << "," << std::endl;
        }

        // --- SPOOFING LOGIC ---
        void ProcessGift(GiftModel* gift) {
            if (!gift) return;

            // Always log the original gift state
            LogGiftState(gift, "ORIGINAL");

            // Only spoof if enabled
            if (!g_EnableSpoofing) return;

            // 1.  PREPARE DATA (Pixel Pass Ticket)
            IL2CPP::String* s_Promo = SafeString("pixel-pass-1_1672531577");
            IL2CPP::String* s_Place = SafeString("PixelPassStore");
            IL2CPP::String* s_Item = SafeString("17018:1");

            // 2.  APPLY SPOOF
            gift->isDev = false;
            if (s_Promo) gift->promoId = s_Promo;
            if (s_Place) gift->promoPlace = s_Place;

            if (gift->contents && s_Item) {
                uintptr_t listAddr = reinterpret_cast<uintptr_t>(gift->contents);
                // IL2CPP List structure: _items array is at offset 0x10
                uintptr_t itemsArrayAddr = *reinterpret_cast<uintptr_t*>(listAddr + 0x10);

                if (itemsArrayAddr) {
                    // IL2CPP Array structure: capacity is at offset 0x18
                    int32_t capacity = *reinterpret_cast<int32_t*>(itemsArrayAddr + 0x18);

                    if (capacity > 0) {
                        // Data starts at 0x20. Overwrite the first element.
                        IL2CPP::String** firstItemPtr = reinterpret_cast<IL2CPP::String**>(itemsArrayAddr + 0x20);
                        *firstItemPtr = s_Item;

                        // Force the list count to 1
                        *reinterpret_cast<int32_t*>(listAddr + 0x18) = 1;
                    }
                }
            }

            // 3. LOG AFTER modification (only if we actually spoofed)
            LogGiftState(gift, "AFTER_SPOOF");
        }

        // --- HOOKS ---
        void (*O_0x16)(IL2CPP::Object*, IL2CPP::List<GiftModel*>*);
        void HK_0x16(IL2CPP::Object* instance, IL2CPP::List<GiftModel*>* list) {
            if (list) list->ForEach([](GiftModel* g) { ProcessGift(g); });
            O_0x16(instance, list);
        }

        void (*O_0x0F)(IL2CPP::Object*, IL2CPP::List<GiftModel*>*, void*);
        void HK_0x0F(IL2CPP::Object* instance, IL2CPP::List<GiftModel*>* list, void* unk) {
            if (list) list->ForEach([](GiftModel* g) { ProcessGift(g); });
            O_0x0F(instance, list, unk);
        }
    }
    static Player localPlayer;
    static std::vector<Player> playerList;
    static IL2CPP::Object* ResolveSelectedShader() {
        if (!Pointers::Shader::Find) return nullptr;

        // Prefer the user’s selection
        if (Variables::SelectedShaderName[0] != '\0' && Variables::Chams_UseSelectedShaderOnly) {
            IL2CPP::Object* s = Pointers::Shader::Find(IL2CPP::String::Create(Variables::SelectedShaderName));
            if (s) return s;
            // If not found, we fall through
        }
        // Fallback that’s almost always present
        return Pointers::Shader::Find(IL2CPP::String::Create("Custom/NovaChams"));
    }
    namespace PickupObjectController {
        static int global_pickup_id = 1; // Start counter at 1

        IL2CPP::Object* GetInstance() {
            auto pickupClass = IL2CPP::ClassMapping::GetClass("PickUpObjectController");
            if (!pickupClass) return nullptr;

            return pickupClass->GetField(0x0)->GetValue<IL2CPP::Object*>(nullptr);
        }

        void SpawnPickup(PickUpObjectType type, const std::string& prefab, Vector3 position, int ammoInClip, int maxAmmo) {
            auto instance = GetInstance();
            if (!instance || !Pointers::PickupObjectController::AddPickUpObject) return;

            auto args = (IL2CPP::Array<IL2CPP::Object*>*)IL2CPP::IMPORT::il2cpp_array_new((IL2CPP::IMPORT::Il2CppClass*)IL2CPP::DefaultTypeClass::Object, 5);
            if (!args) return;

            if (!IL2CPP::DefaultTypeClass::Vector3) return;

            args->Set(0, (IL2CPP::Object*)IL2CPP::String::Create(prefab.c_str()));
            args->Set(1, IL2CPP::Object::BoxValue(IL2CPP::DefaultTypeClass::Vector3, position));
            args->Set(2, IL2CPP::Object::BoxValue(IL2CPP::DefaultTypeClass::Int32, ammoInClip));
            args->Set(3, IL2CPP::Object::BoxValue(IL2CPP::DefaultTypeClass::Int32, maxAmmo));
            args->Set(4, IL2CPP::Object::BoxValue(IL2CPP::DefaultTypeClass::Int32, global_pickup_id++));

            Pointers::PickupObjectController::AddPickUpObject(instance, static_cast<int>(type), args);
        }
    }

    namespace Features::Chams {
        static IL2CPP::Object* chamsShader = nullptr;
        static IL2CPP::Object* novaChamsShader = nullptr; // ADD THIS LINE
        static std::map<IL2CPP::Object*, IL2CPP::Object*> originalShaders;
        struct ChamsPair {
            IL2CPP::Object* hidden = nullptr;  // through-walls pass
            IL2CPP::Object* visible = nullptr;  // visible-only pass
        };

        // Original materials snapshot per Renderer
        static std::unordered_map<IL2CPP::Object*, IL2CPP::Array<IL2CPP::Object*>*> s_originalMaterials;

        // Our active chams materials per Renderer
        static std::unordered_map<IL2CPP::Object*, ChamsPair> s_activeChamsMaterials;
        void ApplyChamsToPlayer(Player p) {
            if (!p.IsValid() || !chamsShader) return;
            // Ensure all required function pointers are valid
            if (!Pointers::Renderer::GetMaterial || !Pointers::Material::set_Shader ||
                !Pointers::Material::SetColor || !Pointers::Material::SetFloat ||
                !Pointers::Material::SetInt || !Pointers::Material::get_Shader) return;

            // --- 1. COLOR SELECTION LOGIC ---
            // Determine which color to use for the main body based on team.
            bool isEnemy = p.IsEnemyTo(localPlayer);
            float* mainBodyColorFloats = isEnemy ? Variables::Chams_OccludedColor_Enemy : Variables::Chams_OccludedColor_Team;
            Color occludedBodyColor(mainBodyColorFloats[0], mainBodyColorFloats[1], mainBodyColorFloats[2], mainBodyColorFloats[3]);

            // Define all other colors from the menu variables
            Color visibleColor(Variables::Chams_VisibleColor[0], Variables::Chams_VisibleColor[1], Variables::Chams_VisibleColor[2], Variables::Chams_VisibleColor[3]);
            Color wireframeColor(Variables::Chams_WireframeColor[0], Variables::Chams_WireframeColor[1], Variables::Chams_WireframeColor[2], Variables::Chams_WireframeColor[3]);
            Color outlineColor(Variables::Chams_OutlineColor[0], Variables::Chams_OutlineColor[1], Variables::Chams_OutlineColor[2], Variables::Chams_OutlineColor[3]);
            Color fresnelColor(Variables::Chams_FresnelColor[0], Variables::Chams_FresnelColor[1], Variables::Chams_FresnelColor[2], Variables::Chams_FresnelColor[3]);

            // Get all player renderers
            IL2CPP::Object* renderers[] = {
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0x458),
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0x460),
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0x468),
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0x470),
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0xC0)

            };

            for (auto renderer : renderers) {
                if (renderer) {
                    auto material = Pointers::Renderer::GetMaterial(renderer);
                    if (material) {
                        // Snapshot original shader if we haven't already
                        if (originalShaders.find(material) == originalShaders.end()) {
                            originalShaders[material] = Pointers::Material::get_Shader(material);
                        }

                        // Apply our custom chams shader
                        Pointers::Material::set_Shader(material, chamsShader);

                        // --- 2. APPLY ALL SHADER PROPERTIES FROM MENU ---

                        // A. Set all Colors
                        // This fixes your main issue: we now set the correct property (_OccludedColor)
                        Pointers::Material::SetColor(material, IL2CPP::String::Create("_OccludedColor"), occludedBodyColor);
                        Pointers::Material::SetColor(material, IL2CPP::String::Create("_VisibleColor"), visibleColor);
                        Pointers::Material::SetColor(material, IL2CPP::String::Create("_WireframeColor"), wireframeColor);
                        Pointers::Material::SetColor(material, IL2CPP::String::Create("_OutlineColor"), outlineColor);
                        Pointers::Material::SetColor(material, IL2CPP::String::Create("_FresnelColor"), fresnelColor);

                        // B. Set all Floats (from sliders)
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_FresnelPower"), Variables::Chams_FresnelPower);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_FresnelIntensity"), Variables::Chams_FresnelIntensity);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_OutlineWidth"), Variables::Chams_OutlineWidth);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_OutlineGlow"), Variables::Chams_OutlineGlow);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_WireframeThickness"), Variables::Chams_WireframeThickness);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_WireframeGlow"), Variables::Chams_WireframeGlow);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_ScanlineSpeed"), Variables::Chams_ScanlineSpeed);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_ScanlineScale"), Variables::Chams_ScanlineScale);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_ScanlineIntensity"), Variables::Chams_ScanlineIntensity);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_PulseSpeed"), Variables::Chams_PulseSpeed);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_PulseIntensity"), Variables::Chams_PulseIntensity);
                        Pointers::Material::SetFloat(material, IL2CPP::String::Create("_Brightness"), Variables::Chams_Brightness);

                        // C. Set all Integers (from dropdowns)
                        Pointers::Material::SetInt(material, IL2CPP::String::Create("_ZTest"), Variables::Chams_ZTest);
                    }
                }
            }
        }

        void RemoveChamsFromPlayer(Player p) {
            if (!p.IsValid() || originalShaders.empty()) return;
            if (!Pointers::Renderer::GetMaterial || !Pointers::Material::set_Shader) return;

            IL2CPP::Object* renderers[] = {
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0x458),
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0x460),
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0x468),
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0x470),
                *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(p.GetInstance()) + 0xC0)
                
            };

            for (auto renderer : renderers) {
                if (renderer) {
                    auto material = Pointers::Renderer::GetMaterial(renderer);
                    if (material) {
                        auto it = originalShaders.find(material);
                        if (it != originalShaders.end()) {
                            Pointers::Material::set_Shader(material, it->second);
                            originalShaders.erase(it);
                        }
                    }
                }
            }
        }
        void Cleanup(IL2CPP::Object* playerInstance) {
            Player p(playerInstance);
            if (p.IsValid()) {
                RemoveChamsFromPlayer(p);
            }
        }
        void Update() {
            static bool wasChamsEnabled = false;
            // A flag to prevent trying to load the bundle over and over if it fails once.
            static bool hasAttemptedLoading = false;

            // --- NEW AUTO-LOADING LOGIC ---
            // If chams are turned on AND we haven't successfully loaded the shader yet
            // AND we haven't already failed the loading attempt...
            if (Variables::Chams && novaChamsShader == nullptr && !hasAttemptedLoading) {
                // Mark that we are now attempting to load it.
                hasAttemptedLoading = true;
                printf("[CHAMS] Auto-loading custom shader on first enable...\n");

                const char* bundlePath = "C:\\Users\\leminare\\Downloads\\chams";
                const char* shaderAssetName = "Assets/NovaChams.shader";

                if (!Pointers::AssetBundle::LoadFromFile || !Pointers::AssetBundle::LoadAsset) {
                    printf("[CHAMS] ERROR: AssetBundle pointers are not resolved!\n");
                }
                else {
                    IL2CPP::Object* myBundle = Pointers::AssetBundle::LoadFromFile(IL2CPP::String::Create(bundlePath));
                    if (myBundle == nullptr) {
                        printf("[CHAMS] ERROR: Failed to load asset bundle from '%s'.\n", bundlePath);
                        ImGui::InsertNotification({ ImGuiToastType::Error, 5000, OBF("Failed to load chams bundle!") });
                    }
                    else {
                        printf("[CHAMS] Bundle loaded. Attempting to load asset: %s\n", shaderAssetName);
                        IL2CPP::Object* shaderType = ShaderScanner::GetSystemTypeFull("UnityEngine.Shader");
                        if (shaderType == nullptr) {
                            printf("[CHAMS] ERROR: Could not get System.Type for UnityEngine.Shader.\n");
                        }
                        else {
                            IL2CPP::Object* shaderAsset = Pointers::AssetBundle::LoadAsset(myBundle, IL2CPP::String::Create(shaderAssetName), shaderType);

                            if (shaderAsset != nullptr) {
                                printf("[CHAMS] SUCCESS! Custom shader '%s' is now in memory.\n", shaderAssetName);
                                ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Custom chams shader loaded!") });
                                // Success! Store the pointer so we never have to load it again.
                                novaChamsShader = shaderAsset;
                            }
                            else {
                                printf("[CHAMS] ERROR: Failed to load shader asset from bundle. Name may be wrong.\n");
                                ImGui::InsertNotification({ ImGuiToastType::Error, 5000, OBF("Shader not found in bundle!") });
                            }
                        }
                    }
                }
            }

            // --- SHADER SELECTION LOGIC ---
            // Use our custom shader if it has been loaded successfully.
            if (novaChamsShader != nullptr) {
                chamsShader = novaChamsShader;
            }
            else {
                // Otherwise, fall back to a default built-in shader.
                chamsShader = Pointers::Shader::Find(IL2CPP::String::Create("Hidden/Internal-Colored"));
            }

            // If chams are enabled in the menu but we still have no valid shader, print an error and exit.
            if (Variables::Chams && !chamsShader) {
                if (!wasChamsEnabled) { // Print error only once
                    printf("[CHAMS] ERROR: Chams enabled, but no valid shader is available!\n");
                }
                wasChamsEnabled = Variables::Chams;
                return;
            }

            // --- APPLY/REMOVE LOGIC (Unchanged) ---
            if (Variables::Chams) {
                for (const auto& player : playerList) {
                    if (!player.IsValid() || player.IsMine()) continue;

                    bool isEnemy = player.IsEnemyTo(localPlayer);
                    if (isEnemy || Variables::Chams_ShowTeammates) {
                        ApplyChamsToPlayer(player);
                    }
                    else if (!isEnemy && !Variables::Chams_ShowTeammates) {
                        RemoveChamsFromPlayer(player);
                    }
                }
            }
            else {
                if (wasChamsEnabled) {
                    for (const auto& player : playerList) {
                        if (player.IsValid()) {
                            RemoveChamsFromPlayer(player);
                        }
                    }
                    originalShaders.clear();
                }
            }
            wasChamsEnabled = Variables::Chams;
        }
    }
    namespace Features::ESP
    {
        static std::vector<PlayerRender> playersToRender;
        static std::vector<PlayerRender> playersProcessing;

        // ✨ NEW: Track last update time
        static std::chrono::steady_clock::time_point lastUpdateTime = std::chrono::steady_clock::now();
        static const float DATA_TIMEOUT_SECONDS = 1.0f;  // Clear after 1 second of no updates

        namespace DrawingUtils {
            void DrawESPBox(ImVec2 topLeft, ImVec2 botRight, ImColor color, int type, float thickness = 1.5f) {
                ImDrawList* d = ImGui::GetBackgroundDrawList();
                ImColor topFill = ImColor(color.Value.x, color.Value.y, color.Value.z, 0.2f * color.Value.w);
                ImColor botFill = ImColor(color.Value.x, color.Value.y, color.Value.z, 0.05f * color.Value.w);
                d->AddRectFilledMultiColor(topLeft, botRight, topFill, topFill, botFill, botFill);
                ImColor black(0, 0, 0, 255);
                float shadowThickness = thickness + 1.0f;

                if (type == 0) {
                    d->AddRect(topLeft, botRight, black, 0.0f, 0, shadowThickness);
                    d->AddRect(topLeft, botRight, color, 0.0f, 0, thickness);
                }
                else if (type == 1) {
                    float cornerW = (botRight.x - topLeft.x) * 0.25f;
                    float cornerH = (botRight.y - topLeft.y) * 0.25f;
                    auto drawLineWithShadow = [&](ImVec2 p1, ImVec2 p2) {
                        d->AddLine(p1, p2, black, shadowThickness);
                        d->AddLine(p1, p2, color, thickness);
                        };
                    drawLineWithShadow({ topLeft.x, topLeft.y }, { topLeft.x + cornerW, topLeft.y });
                    drawLineWithShadow({ topLeft.x, topLeft.y }, { topLeft.x, topLeft.y + cornerH });
                    drawLineWithShadow({ botRight.x, topLeft.y }, { botRight.x - cornerW, topLeft.y });
                    drawLineWithShadow({ botRight.x, topLeft.y }, { botRight.x, topLeft.y + cornerH });
                    drawLineWithShadow({ topLeft.x, botRight.y }, { topLeft.x + cornerW, botRight.y });
                    drawLineWithShadow({ topLeft.x, botRight.y }, { topLeft.x, botRight.y - cornerH });
                    drawLineWithShadow({ botRight.x, botRight.y }, { botRight.x - cornerW, botRight.y });
                    drawLineWithShadow({ botRight.x, botRight.y }, { botRight.x, botRight.y - cornerH });
                }
            }

            void DrawTextOutlined(ImVec2 pos, ImColor color, const std::string& text) {
                ImDrawList* d = ImGui::GetBackgroundDrawList();
                d->AddText(pos + ImVec2(1, 1), ImColor(0, 0, 0, 255), text.c_str());
                d->AddText(pos - ImVec2(1, 1), ImColor(0, 0, 0, 255), text.c_str());
                d->AddText(pos, color, text.c_str());
            }
        }

        void GatherData() {
            playersProcessing.clear();

            // ✨ NEW: Track if we successfully gathered data
            bool gatheredData = false;

            if (Variables::ESP_Enabled && localPlayer.IsValid() && !playerList.empty()) {
                if (!(Variables::ESP_OnlyInMatch && Pointers::InAppBonusesController::IsInMatch && !Pointers::InAppBonusesController::IsInMatch())) {
                    void* mainCamera = localPlayer.GetCamera();
                    if (mainCamera) {
                        for (const auto& player : playerList) {
                            if (!player.IsValid() || player == localPlayer || player.IsDead()) continue;
                            bool isEnemy = player.IsEnemyTo(localPlayer);
                            if (!isEnemy && !Variables::ESP_Teammates) continue;

                            Vector3 headWorld = player.GetPosition() + Vector3(0, 1.0f, 0);
                            Vector3 headScreen = Pointers::Camera::WorldToScreenPoint(mainCamera, headWorld);
                            if (headScreen.Z <= 0.1f) continue;

                            Vector3 feetWorld = player.GetPosition() - Vector3(0, 1.1f, 0);
                            Vector3 feetScreen = Pointers::Camera::WorldToScreenPoint(mainCamera, feetWorld);

                            // Calculate screen coordinates for aimbot target points
                            Vector3 aimHeadWorld = player.GetPosition() + Vector3(0, 0.8f, 0);
                            Vector3 aimBodyWorld = player.GetPosition() + Vector3(0, 0.4f, 0);
                            Vector3 aimHeadScreen = Pointers::Camera::WorldToScreenPoint(mainCamera, aimHeadWorld);
                            Vector3 aimBodyScreen = Pointers::Camera::WorldToScreenPoint(mainCamera, aimBodyWorld);

                            playersProcessing.push_back({ player.GetPosition(), headScreen, feetScreen, aimHeadScreen, aimBodyScreen, player.GetNickname(), isEnemy, player.GetInstance() });
                            gatheredData = true;  // ✨ NEW: Mark that we got data
                        }
                    }
                }
            }

            // ✨ NEW: Update timestamp if we gathered any data
            if (gatheredData) {
                lastUpdateTime = std::chrono::steady_clock::now();
            }

            playersToRender.swap(playersProcessing);
        }

        void Render() {
            // ✨ NEW: Check if data is stale (older than 1 second)
            auto currentTime = std::chrono::steady_clock::now();
            float timeSinceUpdate = std::chrono::duration<float>(currentTime - lastUpdateTime).count();

            // ✨ NEW: Clear stale data
            if (timeSinceUpdate > DATA_TIMEOUT_SECONDS && !playersToRender.empty()) {
                playersToRender.clear();
                return;
            }

            if (!Variables::ESP_Enabled || playersToRender.empty()) return;

            ImDrawList* drawList = ImGui::GetBackgroundDrawList();
            const auto& displaySize = ImGui::GetIO().DisplaySize;

            // Draw FOV Circle
            if (Variables::ESP_DrawFovCircle && Variables::Aimbot_Enabled) {
                const ImVec2 screenCenter = { displaySize.x / 2.f, displaySize.y / 2.f };
                drawList->AddCircle(screenCenter, Variables::Aimbot_FOV, ImColor(0, 0, 0, 255), 128, 2.0f);
                drawList->AddCircle(screenCenter, Variables::Aimbot_FOV, ImColor(255, 255, 255, 220), 128, 1.0f);
            }

            for (const auto& p : playersToRender) {
                ImVec2 head = { p.screenHead.X, displaySize.y - p.screenHead.Y };
                ImVec2 feet = { p.screenFeet.X, displaySize.y - p.screenFeet.Y };

                ImColor espColor = p.isEnemy ? ImColor(255, 0, 0, 255) : ImColor(0, 255, 0, 255);
                float boxHeight = std::abs(head.y - feet.y);
                if (boxHeight > displaySize.y || boxHeight <= 1) continue;
                float boxWidth = boxHeight * 0.65f;
                ImVec2 topLeft = { head.x - (boxWidth / 2.f), head.y };
                ImVec2 botRight = { topLeft.x + boxWidth, feet.y };

                if (Variables::ESP_Box) DrawingUtils::DrawESPBox(topLeft, botRight, espColor, Variables::ESP_BoxType);

                if (Variables::ESP_Snaplines) {
                    ImVec2 startPoint;
                    if (Variables::ESP_SnaplinePos == 0) startPoint = { displaySize.x / 2.f, displaySize.y };
                    else if (Variables::ESP_SnaplinePos == 1) startPoint = { displaySize.x / 2.f, displaySize.y / 2.f };
                    else startPoint = { displaySize.x / 2.f, 0.f };
                    drawList->AddLine(startPoint, feet, ImColor(0, 0, 0, 255), 2.0f);
                    drawList->AddLine(startPoint, feet, espColor, 1.0f);
                }

                if (Variables::ESP_Names) {
                    ImVec2 textSize = ImGui::CalcTextSize(p.nickname.c_str());
                    DrawingUtils::DrawTextOutlined({ topLeft.x + (boxWidth - textSize.x) / 2.f, botRight.y + 2.f }, ImColor(255, 255, 255, 255), p.nickname);
                }

                if (Variables::ESP_ShowAimPoints) {
                    ImColor aimColor(255, 255, 0, 255); // Yellow
                    if (p.screenAimHead.Z > 0.1f) {
                        ImVec2 headAimPos = { p.screenAimHead.X, displaySize.y - p.screenAimHead.Y };
                        drawList->AddCircleFilled(headAimPos, 4.0f, aimColor);
                    }
                    if (p.screenAimBody.Z > 0.1f) {
                        ImVec2 bodyAimPos = { p.screenAimBody.X, displaySize.y - p.screenAimBody.Y };
                        drawList->AddCircleFilled(bodyAimPos, 4.0f, aimColor);
                    }
                }
            }
        }
    }

    namespace PlayerHooks {
        void (*PlayerMoveC_ctor_o)(IL2CPP::Object*);
        void PlayerMoveC_ctor_hk(IL2CPP::Object* instance) {
            playerList.emplace_back(instance);
            PlayerMoveC_ctor_o(instance);
        }

        void (*PlayerMoveC_OnDestroy_o)(IL2CPP::Object*);
        void PlayerMoveC_OnDestroy_hk(IL2CPP::Object* instance) {
            Features::Chams::Cleanup(instance);
            playerList.erase(std::remove_if(playerList.begin(), playerList.end(),
                [instance](const Player& p) { return p.GetInstance() == instance; }), playerList.end());
            PlayerMoveC_OnDestroy_o(instance);
        }

        void (*PlayerMoveC_Update_o)(IL2CPP::Object*);
        void PlayerMoveC_Update_hk(IL2CPP::Object* instance) {
            Player p(instance);
            if (p.IsMine()) {
                localPlayer = p;
                Variables::gMyPlayerMoveC = instance;  // ADD THIS LINE
            }
            PlayerMoveC_Update_o(instance);
        }
    }
    namespace GameConnectHooks
    {
        // Helper for safe string logging
        const char* GetSafeStr(IL2CPP::String* str) {
            if (!str) return "null";
            return str->ToString().c_str();
        }

        // --- Hook for Index 0x47 (Long Version) ---
        // Signature: String, Int, Int, Int, Object, Int, Bool, Bool, String[], Object, Int, Int, String
        typedef void (*CreateGameRoom_Long_t)(IL2CPP::String* roomName, int playerLimit, int mapIndex, int maxKill, IL2CPP::Object* password, int gameMode, bool joinIfExists, bool visible, IL2CPP::Array<IL2CPP::String*>* expectedUsers, IL2CPP::Object* mapEvent, int unk1, int unk2, IL2CPP::String* unk3);
        inline CreateGameRoom_Long_t CreateGameRoom_Long_o = nullptr;

        void CreateGameRoom_Long_hk(IL2CPP::String* roomName, int playerLimit, int mapIndex, int maxKill, IL2CPP::Object* password, int gameMode, bool joinIfExists, bool visible, IL2CPP::Array<IL2CPP::String*>* expectedUsers, IL2CPP::Object* mapEvent, int unk1, int unk2, IL2CPP::String* unk3)
        {
            // 1. Spoof Data
            IL2CPP::String* spoofedName = IL2CPP::String::Create("[FF0000]Nova Client");
            int spoofedMapIndex = Variables::MapIndex; // Force Map 1001 //11010
            int spooferPlayerLimit = Variables::MapIndex; // Force Map 1001 //11010

            // 2. Safe Logging
            printf("\n[GameConnect] CreateGameRoom (0x47) Called:\n");
            printf("  Original Name: %s\n", GetSafeStr(roomName));
            printf("  Spoofed Name:  %s\n", GetSafeStr(spoofedName));
            printf("  Original Map:  %d\n", mapIndex);
            printf("  Spoofed Map:   %d\n", spoofedMapIndex);
            printf("  Player Limit:  %d\n", playerLimit);
            printf("  Max Kill:      %d\n", maxKill);

            // 3. Call Original with SPOOFED Name AND Map Index
            return CreateGameRoom_Long_o(spoofedName, spooferPlayerLimit, spoofedMapIndex, maxKill, password, gameMode, joinIfExists, visible, expectedUsers, mapEvent, unk1, unk2, unk3);
        }

        // --- Hook for Index 0x46 (Short Version) ---
        // Signature: String, Int, Int, Bool, Bool, Int, Object, String[], Int, String
        typedef void (*CreateGameRoom_Short_t)(IL2CPP::String* roomName, int mapIndex, int gameMode, bool joinIfExists, bool visible, int unk1, IL2CPP::Object* unk2, IL2CPP::Array<IL2CPP::String*>* unk3, int unk4, IL2CPP::String* unk5);
        inline CreateGameRoom_Short_t CreateGameRoom_Short_o = nullptr;

        void CreateGameRoom_Short_hk(IL2CPP::String* roomName, int mapIndex, int gameMode, bool joinIfExists, bool visible, int unk1, IL2CPP::Object* unk2, IL2CPP::Array<IL2CPP::String*>* unk3, int unk4, IL2CPP::String* unk5)
        {
            // 1. Spoof Data
            IL2CPP::String* spoofedName = IL2CPP::String::Create("[FF0000]Nova Client");
            int spoofedMapIndex = Variables::MapIndex; // Force Map 1001

            // 2. Safe Logging
            printf("\n[GameConnect] CreateGameRoom (0x46) Called:\n");
            printf("  Original Name: %s\n", GetSafeStr(roomName));
            printf("  Spoofed Name:  %s\n", GetSafeStr(spoofedName));
            printf("  Original Map:  %d\n", mapIndex);
            printf("  Spoofed Map:   %d\n", spoofedMapIndex);

            // 3. Call Original with SPOOFED Name AND Map Index
            return CreateGameRoom_Short_o(spoofedName, spoofedMapIndex, gameMode, joinIfExists, visible, unk1, unk2, unk3, unk4, unk5);
        }
        typedef void (*CreateSquadRoom_t)(int playerLimit, IL2CPP::String* roomName, bool joinIfExists);
        inline CreateSquadRoom_t CreateSquadRoom_o = nullptr;

        void CreateSquadRoom_hk(int playerLimit, IL2CPP::String* roomName, bool joinIfExists)
        {
            // 1. Spoof Limit
            int spoofedLimit = Variables::SpoofLimit;

            // 2. Safe Log
            printf("\n[GameConnect] CreateSquadRoom (0x48) Called:\n");
            printf("  Limit Original: %d\n", playerLimit);
            printf("  Limit Spoofed:  %d\n", spoofedLimit);
            printf("  Room Name:      %s\n", GetSafeStr(roomName));

            // 3. Call Original with spoofed limit
            return CreateSquadRoom_o(spoofedLimit, roomName, joinIfExists);
        }
    }
    namespace PhotonHooks
    {
        static constexpr size_t RoomOptions_MaxPlayers_Offset = 0x12;
        // A utility function to log messages with a timestamp to a file
        void LogPhotonEvent(const std::string& message)
        {
            if (!Variables::LogPhotonEvents) return;

            // Get current time for the log entry
            auto now = std::chrono::system_clock::now();
            auto in_time_t = std::chrono::system_clock::to_time_t(now);
            std::stringstream ss;
            tm buf;
            localtime_s(&buf, &in_time_t);
            ss << std::put_time(&buf, "%Y-%m-%d %X");

            // Open the log file in append mode
            std::ofstream logFile("photon_log.txt", std::ios_base::app);
            if (logFile.is_open())
            {
                logFile << "[" << ss.str() << "] " << message << std::endl;
            }
        }
        void SpoofRoomOptions(IL2CPP::Object* roomOptions) {
            if (roomOptions) {
                // 1. Cast object pointer to an integer address (uintptr_t)
                // 2. Add the offset (0x12) to get the address of the MaxPlayers byte
                // 3. Cast that specific address to a uint8_t pointer
                uint8_t* maxPlayersPtr = reinterpret_cast<uint8_t*>((uintptr_t)roomOptions + RoomOptions_MaxPlayers_Offset);

                // 4. Write our new value (69)
                *maxPlayersPtr = 11;
            }
        }
        // Helper to format object arrays for logging
        std::string FormatObjectArray(IL2CPP::Array<IL2CPP::Object*>* arr)
        {
            if (!arr) return "null";
            return "Array (length: " + std::to_string(arr->GetLength()) + ")";
        }

        // --- Room Creation Hooks ---

        // CreateRoom(string roomName) -> Index 0x57
        typedef bool (*CreateRoom_1_t)(IL2CPP::String* roomName);
        inline CreateRoom_1_t CreateRoom_1_o = nullptr;
        bool CreateRoom_1_hk(IL2CPP::String* roomName)
        {
            // Define the custom name
            IL2CPP::String* spoofedName = IL2CPP::String::Create("[FF0000]Nova Client");

            // Log the change
            LogPhotonEvent("CreateRoom [SPOOFED] -> Name: " + spoofedName->ToString());

            // Call original function with our NEW name
            return CreateRoom_1_o(spoofedName);
        }

        // CreateRoom(string roomName, RoomOptions roomOptions, TypedLobby typedLobby) -> Index 0x58
        typedef bool (*CreateRoom_2_t)(IL2CPP::String* roomName, IL2CPP::Object* roomOptions, IL2CPP::Object* typedLobby);
        inline CreateRoom_2_t CreateRoom_2_o = nullptr;
        bool CreateRoom_2_hk(IL2CPP::String* roomName, IL2CPP::Object* roomOptions, IL2CPP::Object* typedLobby)
        {
            // 1. Spoof Name
            IL2CPP::String* spoofedName = IL2CPP::String::Create("[FF0000]Nova Client");

            // 2. Spoof Max Players (Memory Write)
            SpoofRoomOptions(roomOptions);

            // Log
            LogPhotonEvent("CreateRoom [SPOOFED] -> Name: " + spoofedName->ToString() + ", MaxPlayers set to 69");

            return CreateRoom_2_o(spoofedName, roomOptions, typedLobby);
        }

        // CreateRoom(string roomName, RoomOptions roomOptions, TypedLobby typedLobby, string[] expectedUsers) -> Index 0x59
        typedef bool (*CreateRoom_3_t)(IL2CPP::String* roomName, IL2CPP::Object* roomOptions, IL2CPP::Object* typedLobby, IL2CPP::Array<IL2CPP::String*>* expectedUsers);
        inline CreateRoom_3_t CreateRoom_3_o = nullptr;
        bool CreateRoom_3_hk(IL2CPP::String* roomName, IL2CPP::Object* roomOptions, IL2CPP::Object* typedLobby, IL2CPP::Array<IL2CPP::String*>* expectedUsers)
        {
            // 1. Spoof Name
            IL2CPP::String* spoofedName = IL2CPP::String::Create("[FF0000]Nova Client");

            // 2. Spoof Max Players (Memory Write)
            SpoofRoomOptions(roomOptions);

            // Log
            LogPhotonEvent("CreateRoom [SPOOFED] -> Name: " + spoofedName->ToString() + ", MaxPlayers set to 69");

            return CreateRoom_3_o(spoofedName, roomOptions, typedLobby, expectedUsers);
        }



        // --- Room Joining Hooks ---

        // JoinRoom(string roomName) -> Index 0x5A
        typedef bool (*JoinRoom_1_t)(IL2CPP::String* roomName);
        inline JoinRoom_1_t JoinRoom_1_o = nullptr;
        bool JoinRoom_1_hk(IL2CPP::String* roomName)
        {
            std::string rn = roomName ? roomName->ToString() : "null";
            LogPhotonEvent("JoinRoom(roomName: \"" + rn + "\")");
            return JoinRoom_1_o(roomName);
        }

        // JoinRoom(string roomName, string[] expectedUsers) -> Index 0x5B
        typedef bool (*JoinRoom_2_t)(IL2CPP::String* roomName, IL2CPP::Array<IL2CPP::String*>* expectedUsers);
        inline JoinRoom_2_t JoinRoom_2_o = nullptr;
        bool JoinRoom_2_hk(IL2CPP::String* roomName, IL2CPP::Array<IL2CPP::String*>* expectedUsers)
        {
            std::string rn = roomName ? roomName->ToString() : "null";
            std::stringstream ss;
            ss << "JoinRoom(roomName: \"" << rn << "\", expectedUsers: " << (expectedUsers ? std::to_string(expectedUsers->GetLength()) : "null") << ")";
            LogPhotonEvent(ss.str());
            return JoinRoom_2_o(roomName, expectedUsers);
        }

        // JoinOrCreateRoom(string roomName, RoomOptions roomOptions, TypedLobby typedLobby) -> Index 0x5C
        typedef bool (*JoinOrCreateRoom_1_t)(IL2CPP::String* roomName, IL2CPP::Object* roomOptions, IL2CPP::Object* typedLobby);
        inline JoinOrCreateRoom_1_t JoinOrCreateRoom_1_o = nullptr;
        bool JoinOrCreateRoom_1_hk(IL2CPP::String* roomName, IL2CPP::Object* roomOptions, IL2CPP::Object* typedLobby)
        {
            std::string rn = roomName ? roomName->ToString() : "null";
            std::stringstream ss;
            ss << "JoinOrCreateRoom(roomName: \"" << rn << "\", roomOptions: " << roomOptions << ", typedLobby: " << typedLobby << ")";
            LogPhotonEvent(ss.str());
            return JoinOrCreateRoom_1_o(roomName, roomOptions, typedLobby);
        }

        // JoinOrCreateRoom(string roomName, RoomOptions roomOptions, TypedLobby typedLobby, string[] expectedUsers) -> Index 0x5D
        typedef bool (*JoinOrCreateRoom_2_t)(IL2CPP::String* roomName, IL2CPP::Object* roomOptions, IL2CPP::Object* typedLobby, IL2CPP::Array<IL2CPP::String*>* expectedUsers);
        inline JoinOrCreateRoom_2_t JoinOrCreateRoom_2_o = nullptr;
        bool JoinOrCreateRoom_2_hk(IL2CPP::String* roomName, IL2CPP::Object* roomOptions, IL2CPP::Object* typedLobby, IL2CPP::Array<IL2CPP::String*>* expectedUsers)
        {
            std::string rn = roomName ? roomName->ToString() : "null";
            std::stringstream ss;
            ss << "JoinOrCreateRoom(roomName: \"" << rn << "\", roomOptions: " << roomOptions << ", typedLobby: " << typedLobby << ", expectedUsers: " << (expectedUsers ? std::to_string(expectedUsers->GetLength()) : "null") << ")";
            LogPhotonEvent(ss.str());
            return JoinOrCreateRoom_2_o(roomName, roomOptions, typedLobby, expectedUsers);
        }

        // JoinRandomRoom() -> Index 0x5E
        typedef bool (*JoinRandomRoom_1_t)();
        inline JoinRandomRoom_1_t JoinRandomRoom_1_o = nullptr;
        bool JoinRandomRoom_1_hk()
        {
            LogPhotonEvent("JoinRandomRoom()");
            return JoinRandomRoom_1_o();
        }

        // JoinRandomRoom(Hashtable expectedCustomRoomProperties, byte expectedMaxPlayers) -> Index 0x5F
        typedef bool (*JoinRandomRoom_2_t)(IL2CPP::Object* expectedCustomRoomProperties, uint8_t expectedMaxPlayers);
        inline JoinRandomRoom_2_t JoinRandomRoom_2_o = nullptr;
        bool JoinRandomRoom_2_hk(IL2CPP::Object* expectedCustomRoomProperties, uint8_t expectedMaxPlayers)
        {
            std::stringstream ss;
            ss << "JoinRandomRoom(expectedCustomRoomProperties: " << expectedCustomRoomProperties << ", expectedMaxPlayers: " << (int)expectedMaxPlayers << ")";
            LogPhotonEvent(ss.str());
            return JoinRandomRoom_2_o(expectedCustomRoomProperties, expectedMaxPlayers);
        }

        // JoinRandomRoom(...) -> Index 0x60 (the long one)
        typedef bool (*JoinRandomRoom_3_t)(IL2CPP::Object* expectedCustomRoomProperties, uint8_t expectedMaxPlayers, int matchingType, IL2CPP::Object* typedLobby, IL2CPP::String* sqlLobbyFilter, IL2CPP::Array<IL2CPP::String*>* expectedUsers);
        inline JoinRandomRoom_3_t JoinRandomRoom_3_o = nullptr;
        bool JoinRandomRoom_3_hk(IL2CPP::Object* expectedCustomRoomProperties, uint8_t expectedMaxPlayers, int matchingType, IL2CPP::Object* typedLobby, IL2CPP::String* sqlLobbyFilter, IL2CPP::Array<IL2CPP::String*>* expectedUsers)
        {
            std::stringstream ss;
            ss << "JoinRandomRoom(properties: " << expectedCustomRoomProperties << ", maxPlayers: " << (int)expectedMaxPlayers << ", matchingType: " << matchingType << ", ...)";
            LogPhotonEvent(ss.str());
            return JoinRandomRoom_3_o(expectedCustomRoomProperties, expectedMaxPlayers, matchingType, typedLobby, sqlLobbyFilter, expectedUsers);
        }

        // ReJoinRoom(string roomName) -> Index 0x61
        typedef bool (*ReJoinRoom_t)(IL2CPP::String* roomName);
        inline ReJoinRoom_t ReJoinRoom_o = nullptr;
        bool ReJoinRoom_hk(IL2CPP::String* roomName)
        {
            std::string rn = roomName ? roomName->ToString() : "null";
            LogPhotonEvent("ReJoinRoom(roomName: \"" + rn + "\")");
            return ReJoinRoom_o(roomName);
        }

        // LeaveRoom(bool becomeInactive) -> Index 0x66
        typedef bool (*LeaveRoom_t)(bool becomeInactive);
        inline LeaveRoom_t LeaveRoom_o = nullptr;
        bool LeaveRoom_hk(bool becomeInactive)
        {
            LogPhotonEvent(std::string("LeaveRoom(becomeInactive: ") + (becomeInactive ? "true" : "false") + ")");
            return LeaveRoom_o(becomeInactive);
        }


        // --- Instantiation Hooks ---

        // Instantiate(string prefabName, Vector3 position, Quaternion rotation, byte group) -> Index 0x71
        typedef IL2CPP::Object* (*Instantiate_1_t)(IL2CPP::String* prefabName, Vector3 position, Quaternion rotation, uint8_t group);
        inline Instantiate_1_t Instantiate_1_o = nullptr;
        IL2CPP::Object* Instantiate_1_hk(IL2CPP::String* prefabName, Vector3 position, Quaternion rotation, uint8_t group)
        {
            std::string pn = prefabName ? prefabName->ToString() : "null";
            std::stringstream ss;
            ss << "Instantiate(prefab: \"" << pn << "\", pos: {" << position.X << ", " << position.Y << ", " << position.Z << "}, group: " << (int)group << ")";
            LogPhotonEvent(ss.str());
            return Instantiate_1_o(prefabName, position, rotation, group);
        }
        void LogPhotonPacket(const std::string& direction, byte eventCode, IL2CPP::Object* content, int senderId = -1)
        {
            if (!Variables::LogPhotonPackets) return;

            auto now = std::chrono::system_clock::now();
            auto in_time_t = std::chrono::system_clock::to_time_t(now);
            std::stringstream time_ss;
            tm buf;
            localtime_s(&buf, &in_time_t);
            time_ss << std::put_time(&buf, "%X");

            std::string contentStr = "null";
            if (content && Pointers::Json::Encode) {
                // Attempt to serialize the content to a JSON string for readability
                IL2CPP::String* jsonStr = Pointers::Json::Encode(content);
                if (jsonStr) {
                    contentStr = jsonStr->ToString();
                }
                else {
                    contentStr = "[Non-serializable object]";
                }
            }

            std::stringstream log_ss;
            log_ss << "[" << time_ss.str() << "] " << direction << " EventCode: " << (int)eventCode;
            if (senderId != -1) log_ss << ", Sender: " << senderId;
            log_ss << ", Content: " << contentStr;

            std::ofstream logFile("photon_packet_log.txt", std::ios_base::app);
            if (logFile.is_open())
            {
                logFile << log_ss.str() << std::endl;
            }
        }

        // --- HOOK FOR OUTGOING PACKETS ---
        // We hook the most fundamental event sending function: PhotonNetwork.RaiseEvent
        // Obfuscated Name: 丘丈丈丑丙丌丟丁且 (Index: 0x6B)
        typedef bool (*RaiseEvent_t)(byte eventCode, IL2CPP::Object* eventContent, bool sendReliable, IL2CPP::Object* raiseEventOptions);
        inline RaiseEvent_t RaiseEvent_o = nullptr;
        bool RaiseEvent_hk(byte eventCode, IL2CPP::Object* eventContent, bool sendReliable, IL2CPP::Object* raiseEventOptions)
        {
            LogPhotonPacket("[SEND]", eventCode, eventContent);
            return RaiseEvent_o(eventCode, eventContent, sendReliable, raiseEventOptions);
        }

        // --- HOOK FOR INCOMING PACKETS ---
        // We hook the internal function that Photon uses to dispatch received events to the game.
        // Obfuscated Name: 七丁专丘世不且不丄 (Index: 0x93)
        typedef bool (*CallEvent_t)(byte eventCode, IL2CPP::Object* content, int senderId);
        inline CallEvent_t CallEvent_o = nullptr;
        bool CallEvent_hk(byte eventCode, IL2CPP::Object* content, int senderId)
        {
            LogPhotonPacket("[RECV]", eventCode, content, senderId);
            return CallEvent_o(eventCode, content, senderId);
        }

        // --- FUNCTION TO SEND OUR OWN CUSTOM PACKETS ---
        

        // Instantiate(string prefabName, Vector3 position, Quaternion rotation, byte group, object[] data) -> Index 0x72
        typedef IL2CPP::Object* (*Instantiate_2_t)(IL2CPP::String* prefabName, Vector3 position, Quaternion rotation, uint8_t group, IL2CPP::Array<IL2CPP::Object*>* data);
        inline Instantiate_2_t Instantiate_2_o = nullptr;
        IL2CPP::Object* Instantiate_2_hk(IL2CPP::String* prefabName, Vector3 position, Quaternion rotation, uint8_t group, IL2CPP::Array<IL2CPP::Object*>* data)
        {
            std::string pn = prefabName ? prefabName->ToString() : "null";
            std::stringstream ss;
            ss << "Instantiate(prefab: \"" << pn << "\", pos: {" << position.X << ", " << position.Y << ", " << position.Z << "}, group: " << (int)group << ", data: " << FormatObjectArray(data) << ")";
            LogPhotonEvent(ss.str());
            return Instantiate_2_o(prefabName, position, rotation, group, data);
        }

        // InstantiateSceneObject(string prefabName, Vector3 position, Quaternion rotation, byte group, object[] data) -> Index 0x73
        typedef IL2CPP::Object* (*InstantiateSceneObject_t)(IL2CPP::String* prefabName, Vector3 position, Quaternion rotation, uint8_t group, IL2CPP::Array<IL2CPP::Object*>* data);
        inline InstantiateSceneObject_t InstantiateSceneObject_o = nullptr;
        IL2CPP::Object* InstantiateSceneObject_hk(IL2CPP::String* prefabName, Vector3 position, Quaternion rotation, uint8_t group, IL2CPP::Array<IL2CPP::Object*>* data)
        {
            std::string pn = prefabName ? prefabName->ToString() : "null";
            std::stringstream ss;
            ss << "InstantiateSceneObject(prefab: \"" << pn << "\", pos: {" << position.X << ", " << position.Y << ", " << position.Z << "}, group: " << (int)group << ", data: " << FormatObjectArray(data) << ")";
            LogPhotonEvent(ss.str());
            return InstantiateSceneObject_o(prefabName, position, rotation, group, data);
        }
    }

    void (*AimCrosshairController_Update_o)(IL2CPP::Object* instance) = nullptr;
    void AimCrosshairController_Update_hk(IL2CPP::Object* instance)
    {
        if (Variables::Triggerbot_Enabled && localPlayer.IsValid() && Pointers::PlayerMoveC::ShotPressed)
        {
            auto color = *reinterpret_cast<Color*>(reinterpret_cast<uintptr_t>(instance) + 0x15c);
            if (color.r >= 0.5f && color.g < 0.01f && color.b < 0.01f)
            {
                Pointers::PlayerMoveC::ShotPressed(localPlayer.GetInstance(), true);
            }
        }
        AimCrosshairController_Update_o(instance);
    }

    void (*ApplySlots_o)(IL2CPP::Object* slots) = nullptr;
    void ApplySlots_hk(IL2CPP::Object* slots) { ApplySlots_o(slots); }

    void (*ResetSlots_o)() = nullptr;
    void ResetSlots_hk() {}

    IL2CPP::String* (*GetID_o)();
    IL2CPP::String* GetID_hk()
    {
        if (!Variables::newPlayerID.empty())
        {
            return IL2CPP::String::Create(Variables::newPlayerID.c_str());
        }
        return GetID_o();
    }

    bool (*IsValid_o)(void* instance, void* targetUri, void* certs);
    bool IsValid_hk(void* instance, void* targetUri, void* certs) { return true; }

    static bool isSafeModeActive = false;

    void CheckMySlots(const int& slot, bool& function)
    {
        Socket::SendCommand(Commands::MySlots({ slot }), [&](Structs::Socket::Response packet)
            {
                if (packet.ResponseStatus == OBF("OK"))
                {
                    function = true;
                    ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Slot check successful!") });
                }
                else
                {
                    ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("Slot check failed.") });
                }
            });
    }

    void CheckPlayerSlots(int playerID, const std::vector<int>& slots)
    {
        Socket::SendCommand(Commands::SpoofSlots(playerID, slots), [&](Structs::Socket::Response packet) {
            if (packet.ResponseStatus == OBF("OK")) {
                if (packet.response.is_array() && !packet.response.empty())
                {
                    const auto& responseData = packet.response[0];
                    if (responseData.contains("slots"))
                    {
                        const auto& slotsData = responseData["slots"];
                        Variables::savedPlayerProgressJson = slotsData.dump(4);

                        printf("\n--- SPOOFED PLAYER PROGRESS CAPTURED ---\n%s\n--- END SPOOFED DUMP ---\n\n", Variables::savedPlayerProgressJson.c_str());
                        ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Player progress captured successfully!") });
                        return;
                    }
                }
                ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("Player progress received, but format is invalid.") });

            }
            else {
                ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("Failed to get player progress.") });
            }
            });
    }

    VOID(*PixelTime_o)(IL2CPP::Object* Instance);
    VOID PixelTime(IL2CPP::Object* Instance)
    {
        if (Instance != nullptr && Pointers::SocketInstance != nullptr)
        {
            Variables::GameVersion = Pointers::Profile::GetVersion()->ToString();
            Variables::PlayerID = Pointers::Profile::GetID()->ToString();
            Variables::PlayerUsername = Pointers::Profile::GetUsername()->ToString();
            Variables::PlayerLevel = Pointers::Profile::GetLevel();

            Features::ESP::GatherData();
            Features::Chams::Update();

            static bool isXrayActive = false;
            if (Variables::Xray_Enabled != isXrayActive)
            {
                if (Pointers::PlayerMoveC::SetXrayShader && !playerList.empty())
                {
                    for (const auto& player : playerList)
                    {
                        if (player.IsValid() && !player.IsMine())
                        {
                            Pointers::PlayerMoveC::SetXrayShader(player.GetInstance(), Variables::Xray_Enabled);
                        }
                    }
                }
                isXrayActive = Variables::Xray_Enabled;
            }

            if (localPlayer.IsValid())
            {
                
                if (Variables::SpawnItem)
                {
                    auto transform = localPlayer.GetTransform();
                    if (transform && Pointers::Transform::GetForward)
                    {
                        Vector3 forward = Pointers::Transform::GetForward(transform);
                        Vector3 spawnPos = localPlayer.GetPosition() + (forward * 3.0f);

                        auto pickupType = static_cast<PickUpObjectType>(Variables::spawner_selected_type_index);
                        std::string prefabName = Variables::spawner_prefab_buffer;

                        PickupObjectController::SpawnPickup(pickupType, prefabName, spawnPos, Variables::spawner_ammo_in_clip, Variables::spawner_max_ammo);
                    }
                    Variables::SpawnItem = false;
                }
                if (Variables::SpawnItemTeammate)
                {
                    auto pickupType = static_cast<PickUpObjectType>(Variables::spawner_selected_type_index);
                    std::string prefabName = Variables::spawner_prefab_buffer;

                    // Spawn on self
                    auto transform = localPlayer.GetTransform();
                    if (transform && Pointers::Transform::GetForward)
                    {
                        Vector3 forward = Pointers::Transform::GetForward(transform);
                        Vector3 spawnPos = localPlayer.GetPosition() + (forward * 3.0f);
                        PickupObjectController::SpawnPickup(pickupType, prefabName, spawnPos, Variables::spawner_ammo_in_clip, Variables::spawner_max_ammo);
                    }

                    // Spawn on ALL teammates (no visibility or distance checks)
                    for (const auto& player : playerList)
                    {
                        if (player.IsValid() && !player.IsMine() && !player.IsDead())
                        {
                            // Check if teammate
                            if (!player.IsEnemyTo(localPlayer))
                            {
                                Vector3 playerPos = player.GetPosition();
                                Vector3 spawnPos = playerPos + Vector3(0, 1.0f, 2.0f);
                                PickupObjectController::SpawnPickup(pickupType, prefabName, spawnPos, Variables::spawner_ammo_in_clip, Variables::spawner_max_ammo);
                            }
                        }
                    }
                    Variables::SpawnItemTeammate = false;
                }
                static bool nKeyWasPressed = false;
                static bool rKeyWasPressed = false;
                bool nKeyIsPressed = (GetAsyncKeyState('N') & 0x8000) != 0;
                bool rKeyIsPressed = (GetAsyncKeyState('R') & 0x8000) != 0;
               
                if (nKeyIsPressed && !nKeyWasPressed) {
                    // N key just pressed (not held)
                    Variables::SpawnItemKit = true;
                }
                nKeyWasPressed = nKeyIsPressed;
                // Spawn item on everyone
                if (Variables::SpawnItemKit)
                {
                    std::vector<Player> targetsToSpawnOn;

                    if (Variables::SpawnKitOnSelf) {
                        targetsToSpawnOn.push_back(localPlayer);
                    }

                    // Get ALL players in lobby (no visibility or distance checks)
                    if (Variables::SpawnKitOnTeammates || Variables::SpawnKitOnEveryone) {
                        for (const auto& player : playerList) {
                            if (player.IsValid() && !player.IsMine() && !player.IsDead()) {
                                if (Variables::SpawnKitOnEveryone) {
                                    // Everyone - no filtering
                                    targetsToSpawnOn.push_back(player);
                                }
                                else if (!player.IsEnemyTo(localPlayer)) {
                                    // Teammates only
                                    targetsToSpawnOn.push_back(player);
                                }
                            }
                        }
                    }

                    // Spawn each kit item on each target
                    for (const auto& target : targetsToSpawnOn)
                    {
                        Vector3 basePos = target.GetPosition();

                        // Use actual kit size instead of hardcoded 6
                        int kitSize = (int)Variables::KitItems.size();

                        for (int i = 0; i < kitSize; i++)
                        {
                            const auto& kitItem = Variables::KitItems[i];

                            if (kitItem.selectedIndex < 0) continue;

                            std::string prefabName;
                            PickUpObjectType pickupType;
                            int ammoInClip = 999;
                            int maxAmmo = 999;

                            if (kitItem.type == 0) // Weapon
                            {
                                if (strlen(kitItem.nameBuffer) > 0) {
                                    const WeaponData::WeaponInfo* weapon = WeaponData::FindByName(kitItem.nameBuffer);
                                    if (weapon) {
                                        int weaponNum = weapon->Index / 1000;
                                        prefabName = "Weapon" + std::to_string(weaponNum);
                                        pickupType = static_cast<PickUpObjectType>(2);
                                        ammoInClip = 999;
                                        maxAmmo = 999;
                                    }
                                    else {
                                        continue;
                                    }
                                }
                                else {
                                    continue;
                                }
                            }
                            else if (kitItem.type == 1) // Gadget
                            {
                                if (GiftingData::isReady && GiftingData::giftingCategories && GiftingData::giftingCategories->count("Gadget")) {
                                    const auto& gadgets = (*GiftingData::giftingCategories)["Gadget"];
                                    if (kitItem.selectedIndex < gadgets.size()) {
                                        prefabName = gadgets[kitItem.selectedIndex].name;
                                        pickupType = static_cast<PickUpObjectType>(1);
                                    }
                                    else {
                                        continue;
                                    }
                                }
                                else {
                                    continue;
                                }
                            }
                            else if (kitItem.type == 2) // Consumable
                            {
                                prefabName = (kitItem.selectedIndex == 0) ? "Medkit" : "ArmorPlate";
                                pickupType = static_cast<PickUpObjectType>(3);
                            }

                            // Offset spawn position in a circle pattern around the player
                            // Dynamic radius based on number of items (more items = bigger circle)
                            float angle = (360.0f / kitSize) * i * (3.14159265f / 180.0f);
                            float radius = 2.0f + (kitSize > 6 ? (kitSize - 6) * 0.2f : 0.0f); // Expand radius for more items
                            Vector3 spawnPos;
                            spawnPos.X = basePos.X + (cosf(angle) * radius);
                            spawnPos.Y = basePos.Y + 1.0f;
                            spawnPos.Z = basePos.Z + (sinf(angle) * radius);

                            PickupObjectController::SpawnPickup(pickupType, prefabName, spawnPos, ammoInClip, maxAmmo);
                        }
                    }

                    // If spawning on everyone, trigger the Nova chat spam
                    if (Variables::SpawnKitOnEveryone && Pointers::PlayerMoveC::SendChat)
                    {
                        Variables::NovaKitSpamActive = true;
                        Variables::NovaKitSpamStartTime = std::chrono::steady_clock::now();
                    }

                    Variables::SpawnItemKit = false;
                }
                if (rKeyIsPressed && !rKeyWasPressed) {
                    // R key just pressed (not held) - triggers random gun spawn
                    Variables::SpawnRandomGuns = true;
                }
                rKeyWasPressed = rKeyIsPressed;

                // Spawn random guns on everyone
                if (Variables::SpawnRandomGuns)
                {
                    // ... (Target selection logic remains unchanged) ...
                    std::vector<Player> targetsToSpawnOn;

                    if (Variables::SpawnKitOnSelf) {
                        targetsToSpawnOn.push_back(localPlayer);
                    }

                    if (Variables::SpawnKitOnTeammates || Variables::SpawnKitOnEveryone) {
                        for (const auto& player : playerList) {
                            if (player.IsValid() && !player.IsMine() && !player.IsDead()) {
                                if (Variables::SpawnKitOnEveryone) {
                                    targetsToSpawnOn.push_back(player);
                                }
                                else if (!player.IsEnemyTo(localPlayer)) {
                                    targetsToSpawnOn.push_back(player);
                                }
                            }
                        }
                    }
                    // ... (End target selection) ...


                    // --- FIX START: Safely access the master list ---
                    if (!WeaponData::isReady || !WeaponData::allWeapons || WeaponData::allWeapons->empty())
                    {
                        // Data is not ready or the list is empty. Prevent crash and exit.
                        Variables::SpawnRandomGuns = false;
                        return;
                    }

                    // Use the dereferenced pointer as the source of truth
                    const auto& allValidWeapons = *WeaponData::allWeapons;

                    // --- FIX END ---


                    for (const auto& target : targetsToSpawnOn)
                    {
                        Vector3 basePos = target.GetPosition();
                        int numGuns = 12;

                        for (int i = 0; i < numGuns; i++)
                        {
                            // 1. Pick a random index within the list of valid weapons
                            size_t randomIdx = rand() % allValidWeapons.size();

                            // 2. Get the specific weapon's data struct
                            // Note: Since allValidWeapons is a const reference to a vector, this is safe.
                            const auto& randomWeapon = allValidWeapons[randomIdx];

                            // 3. Derive the weapon number exactly like the kit does: Index / 1000
                            int weaponNum = randomWeapon.Index / 1000;

                            // 4. Construct the prefab name
                            std::string prefabName = "Weapon" + std::to_string(weaponNum);

                            PickUpObjectType pickupType = static_cast<PickUpObjectType>(2);
                            int ammoInClip = 999;
                            int maxAmmo = 999;

                            // Offset spawn position in a circle pattern
                            float angle = (360.0f / numGuns) * i * (3.14159265f / 180.0f);
                            float radius = 5.0f;
                            Vector3 spawnPos;
                            spawnPos.X = basePos.X + (cosf(angle) * radius);
                            spawnPos.Y = basePos.Y + 1.0f;
                            spawnPos.Z = basePos.Z + (sinf(angle) * radius);

                            PickupObjectController::SpawnPickup(pickupType, prefabName, spawnPos, ammoInClip, maxAmmo);
                        }
                    }

                    // ... (Chat spam logic remains unchanged) ...
                    if (Variables::SpawnKitOnEveryone && Pointers::PlayerMoveC::SendChat)
                    {
                        Variables::NovaKitSpamActive2 = true;
                        Variables::NovaKitSpamStartTime = std::chrono::steady_clock::now();
                    }

                    Variables::SpawnRandomGuns = false;
                }
                if (Variables::Aimbot_Enabled && localPlayer.IsValid())
                {
                    // Aim only when the aim key (Right Mouse Button) is held down
                    if (GetAsyncKeyState('F') & 0x8000)
                    {
                        void* cam = localPlayer.GetCamera();
                        IL2CPP::Object* myPlrTransform = localPlayer.GetTransform();
                        IL2CPP::Object* camTransform = cam ? Pointers::Component::GetTransform(cam) : nullptr;

                        if (camTransform && myPlrTransform)
                        {
                            float screenWidth = static_cast<float>(Pointers::Screen::GetWidth());
                            float screenHeight = static_cast<float>(Pointers::Screen::GetHeight());

                            if (screenWidth > 1.0f && screenHeight > 1.0f)
                            {
                                Vector3 screenCenter(screenWidth / 2.0f, screenHeight / 2.0f, 0);
                                Vector3 myPos = localPlayer.GetPosition();
                                Player targetPlayer;
                                float minDistance = FLT_MAX;

                                for (const auto& player : playerList)
                                {
                                    if (!player.IsValid() || player.IsMine() || player.IsDead() || !player.IsEnemyTo(localPlayer))
                                        continue;

                                    Vector3 screenPos = Pointers::Camera::WorldToScreenPoint(cam, player.GetPosition());
                                    if (screenPos.Z <= 0.1f)
                                        continue;

                                    screenPos.Y = screenHeight - screenPos.Y;

                                    // ANTI-FLIP FIX #1: Ensure target stays on screen during tracking
                                    if (screenPos.X < 0 || screenPos.X > screenWidth ||
                                        screenPos.Y < 0 || screenPos.Y > screenHeight)
                                        continue;

                                    float distance = Math::Distance(Vector3(screenPos.X, screenPos.Y, 0), screenCenter);

                                    if (distance < Variables::Aimbot_FOV && distance < minDistance)
                                    {
                                        minDistance = distance;
                                        targetPlayer = player;
                                    }
                                }

                                if (targetPlayer.IsValid())
                                {
                                    // CALCULATE TARGET POSITION WITH OFFSET
                                    float y_offset = Variables::Aimbot_AimHead ? Variables::Aimbot_HeadOffset : Variables::Aimbot_BodyOffset;
                                    Vector3 targetPos = targetPlayer.GetPosition() + Vector3(0, y_offset, 0);

                                    Vector3 direction = targetPos - myPos;

                                    // ANTI-FLIP FIX #2: Validate direction vector before normalization
                                    float directionMagnitude = sqrtf(direction.X * direction.X + direction.Y * direction.Y + direction.Z * direction.Z);
                                    if (directionMagnitude < 0.001f) // Avoid division by zero
                                        return;

                                    direction = Math::Normalize(direction);

                                    // ANTI-FLIP FIX #3: Strict clamp on direction.Y BEFORE angle calculation
                                    // This is the KEY fix - prevents gimbal lock at extreme angles
                                    direction.Y = (std::max)(-0.98f, (std::min)(0.98f, direction.Y));

                                    // Calculate target angles
                                    float targetYaw = atan2f(direction.X, direction.Z) * 57.2957795f;
                                    float targetPitch = -asinf(direction.Y) * 57.2957795f;

                                    // ANTI-FLIP FIX #4: Hard pitch limits (prevents 90-degree flips)
                                    targetPitch = (std::max)(-80.0f, (std::min)(80.0f, targetPitch));

                                    // GET CURRENT EULER ANGLES
                                    Vector3 currentPlrEuler = Math::QuaternionToEuler(Pointers::Transform::GetRotation(myPlrTransform));
                                    Vector3 currentCamEuler = Math::QuaternionToEuler(Pointers::Transform::GetRotation(camTransform));

                                    // ANTI-FLIP FIX #5: Normalize angle function to handle wrapping
                                    auto normalizeAngle = [](float angle) -> float {
                                        while (angle > 180.0f) angle -= 360.0f;
                                        while (angle < -180.0f) angle += 360.0f;
                                        return angle;
                                        };

                                    // Normalize all angles to -180 to 180 range
                                    targetYaw = normalizeAngle(targetYaw);
                                    currentPlrEuler.Y = normalizeAngle(currentPlrEuler.Y);

                                    // ANTI-FLIP FIX #6: Calculate shortest angle delta
                                    float yawDelta = normalizeAngle(targetYaw - currentPlrEuler.Y);
                                    float pitchDelta = targetPitch - currentCamEuler.X;

                                    // ANTI-FLIP FIX #7: Safety check - if angle change is too extreme, abort
                                    // This prevents sudden snaps when targets leave FOV
                                    if (fabsf(yawDelta) > 120.0f || fabsf(pitchDelta) > 120.0f)
                                        return; // Target moved too fast or left FOV, don't snap

                                    // APPLY ROTATIONS (FRAME PERFECT)
                                    // PLAYER (YAW): Set the new yaw angle
                                    currentPlrEuler.Y = targetYaw;
                                    currentPlrEuler.Z = 0.0f; // Force roll to 0

                                    // ANTI-FLIP FIX #8: Normalize the final euler before converting
                                    currentPlrEuler.Y = normalizeAngle(currentPlrEuler.Y);
                                    currentPlrEuler.X = normalizeAngle(currentPlrEuler.X);

                                    Pointers::Transform::SetRotation(myPlrTransform, Math::EulerToQuaternion(currentPlrEuler));

                                    // CAMERA (PITCH): Set the new pitch angle
                                    currentCamEuler.X = targetPitch;
                                    currentCamEuler.Z = 0.0f; // Force roll to 0

                                    // ANTI-FLIP FIX #9: Normalize camera euler
                                    currentCamEuler.X = normalizeAngle(currentCamEuler.X);
                                    currentCamEuler.Y = normalizeAngle(currentCamEuler.Y);

                                    Pointers::Transform::SetRotation(camTransform, Math::EulerToQuaternion(currentCamEuler));
                                }
                            }
                        }
                    }
                }
                // Spawn Kit
                if (Variables::SpawnItemKit)
                {
                    std::vector<Player> targetsToSpawnOn;

                    if (Variables::SpawnKitOnSelf) {
                        targetsToSpawnOn.push_back(localPlayer);
                    }

                    if (Variables::SpawnKitOnTeammates || Variables::SpawnKitOnEveryone) {
                        for (const auto& player : playerList) {
                            if (player.IsValid() && !player.IsMine() && !player.IsDead()) {
                                if (Variables::SpawnKitOnEveryone || !player.IsEnemyTo(localPlayer)) {
                                    targetsToSpawnOn.push_back(player);
                                }
                            }
                        }
                    }

                    // Spawn each kit item on each target
                    for (const auto& target : targetsToSpawnOn)
                    {
                        Vector3 basePos = target.GetPosition();

                        for (int i = 0; i < 6; i++)
                        {
                            const auto& kitItem = Variables::KitItems[i];

                            if (kitItem.selectedIndex < 0) continue;

                            std::string prefabName;
                            PickUpObjectType pickupType;
                            int ammoInClip = 1;
                            int maxAmmo = 1;

                            if (kitItem.type == 0) // Weapon
                            {
                                if (strlen(kitItem.nameBuffer) > 0) {
                                    const WeaponData::WeaponInfo* weapon = WeaponData::FindByName(kitItem.nameBuffer);
                                    if (weapon) {
                                        int weaponNum = weapon->Index / 1000;
                                        prefabName = "Weapon" + std::to_string(weaponNum);
                                        pickupType = static_cast<PickUpObjectType>(2);
                                        ammoInClip = 999;
                                        maxAmmo = 999;
                                    }
                                    else {
                                        continue;
                                    }
                                }
                                else {
                                    continue;
                                }
                            }
                            else if (kitItem.type == 1) // Gadget
                            {
                                if (GiftingData::isReady && GiftingData::giftingCategories && GiftingData::giftingCategories->count("Gadget")) {
                                    const auto& gadgets = (*GiftingData::giftingCategories)["Gadget"];
                                    if (kitItem.selectedIndex < gadgets.size()) {
                                        prefabName = gadgets[kitItem.selectedIndex].name;
                                        pickupType = static_cast<PickUpObjectType>(1);
                                    }
                                    else {
                                        continue;
                                    }
                                }
                                else {
                                    continue;
                                }
                            }
                            else if (kitItem.type == 2) // Consumable
                            {
                                prefabName = (kitItem.selectedIndex == 0) ? "Medkit" : "ArmorPlate";
                                pickupType = static_cast<PickUpObjectType>(3);
                            }

                            // Offset spawn position in a circle pattern around the player
                            float angle = (360.0f / 6.0f) * i * (3.14159265f / 180.0f);
                            float radius = 2.0f;
                            Vector3 spawnPos;
                            spawnPos.X = basePos.X + (cosf(angle) * radius);
                            spawnPos.Y = basePos.Y + 1.0f;
                            spawnPos.Z = basePos.Z + (sinf(angle) * radius);

                            PickupObjectController::SpawnPickup(pickupType, prefabName, spawnPos, ammoInClip, maxAmmo);
                        }
                    }

                    // If spawning on everyone, trigger the Nova chat spam
                    if (Variables::SpawnKitOnEveryone && Pointers::PlayerMoveC::SendChat)
                    {
                        Variables::NovaKitSpamActive = true;
                        Variables::NovaKitSpamStartTime = std::chrono::steady_clock::now();
                    }

                    Variables::SpawnItemKit = false;
                }

                // Nova Kit Spam Logic (RGB Gradient)
                if (Variables::NovaKitSpamActive && Pointers::PlayerMoveC::SendChat)
                {
                    auto now = std::chrono::steady_clock::now();
                    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - Variables::NovaKitSpamStartTime).count();

                    // Spam for 5 seconds
                    if (elapsed >= 6000)
                    {
                        Variables::NovaKitSpamActive = false;
                    }
                    else
                    {
                        static auto lastSpamTick = std::chrono::steady_clock::now();
                        auto spamElapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastSpamTick).count();
                        static int emojiCounter = 1;

                        // Send every 250ms for smooth spam
                        if (spamElapsed >= 120)
                        {
                            // Calculate RGB gradient based on time (smooth rainbow cycle)
                            float cycle = (elapsed % 3000) / 3000.0f; // 3 second rainbow cycle
                            float r, g, b;

                            if (cycle < 0.166f) { // Red to Yellow
                                r = 1.0f;
                                g = cycle / 0.166f;
                                b = 0.0f;
                            }
                            else if (cycle < 0.333f) { // Yellow to Green
                                r = 1.0f - ((cycle - 0.166f) / 0.167f);
                                g = 1.0f;
                                b = 0.0f;
                            }
                            else if (cycle < 0.5f) { // Green to Cyan
                                r = 0.0f;
                                g = 1.0f;
                                b = (cycle - 0.333f) / 0.167f;
                            }
                            else if (cycle < 0.666f) { // Cyan to Blue
                                r = 0.0f;
                                g = 1.0f - ((cycle - 0.5f) / 0.166f);
                                b = 1.0f;
                            }
                            else if (cycle < 0.833f) { // Blue to Magenta
                                r = (cycle - 0.666f) / 0.167f;
                                g = 0.0f;
                                b = 1.0f;
                            }
                            else { // Magenta to Red
                                r = 1.0f;
                                g = 0.0f;
                                b = 1.0f - ((cycle - 0.833f) / 0.167f);
                            }

                            // Convert to hex color code with proper format [RRGGBB[FF]]
                            char colorCode[13];
                            snprintf(colorCode, sizeof(colorCode), "[%02X%02X%02X[FF]]",
                                (int)(r * 255), (int)(g * 255), (int)(b * 255));

                            // Generate emoji names
                            std::string emojiName1 = "Smile_1_" + std::to_string(emojiCounter);
                            emojiCounter = (emojiCounter % 20) + 1;

                            std::string emojiName2 = "Smile_1_" + std::to_string(emojiCounter);
                            emojiCounter = (emojiCounter % 20) + 1;

                            std::string emojiName3 = "Smile_1_" + std::to_string(emojiCounter);
                            emojiCounter = (emojiCounter % 20) + 1;

                            std::string emojiName4 = "Smile_1_" + std::to_string(emojiCounter);
                            emojiCounter = (emojiCounter % 20) + 1;

                            // Build the messages with color codes
                            std::string msg1 = std::string(colorCode) + "";
                            std::string msg2 = std::string(colorCode) + "Join at discord,gg/pgcentral  ";
                            std::string msg4 = std::string(colorCode) + "Best Menu, Fully Undetected  ";
                            std::string msg6 = std::string(colorCode) + "Hosted with Nova  ";

                            // Send all messages with shuffled emojis
                            Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(msg1.c_str()), false, IL2CPP::String::Create(emojiName1.c_str()));
                            std::this_thread::sleep_for(std::chrono::milliseconds(10));
                            Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(msg2.c_str()), false, IL2CPP::String::Create(emojiName2.c_str()));
                            std::this_thread::sleep_for(std::chrono::milliseconds(10));
                            Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(msg4.c_str()), false, IL2CPP::String::Create(emojiName3.c_str()));
                            std::this_thread::sleep_for(std::chrono::milliseconds(10));
                            Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(msg6.c_str()), false, IL2CPP::String::Create(emojiName4.c_str()));

                            lastSpamTick = now;
                        }
                    }
                }
                // Nova Kit Spam Logic (RGB Gradient)
                if (Variables::NovaKitSpamActive2 && Pointers::PlayerMoveC::SendChat)
                {
                    auto now = std::chrono::steady_clock::now();
                    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - Variables::NovaKitSpamStartTime).count();

                    // Spam for 5 seconds
                    if (elapsed >= 6000)
                    {
                        Variables::NovaKitSpamActive2 = false;
                    }
                    else
                    {
                        static auto lastSpamTick = std::chrono::steady_clock::now();
                        auto spamElapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastSpamTick).count();
                        static int emojiCounter = 1;

                        // Send every 250ms for smooth spam
                        if (spamElapsed >= 120)
                        {
                            // Calculate RGB gradient based on time (smooth rainbow cycle)
                            float cycle = (elapsed % 3000) / 3000.0f; // 3 second rainbow cycle
                            float r, g, b;

                            if (cycle < 0.166f) { // Red to Yellow
                                r = 1.0f;
                                g = cycle / 0.166f;
                                b = 0.0f;
                            }
                            else if (cycle < 0.333f) { // Yellow to Green
                                r = 1.0f - ((cycle - 0.166f) / 0.167f);
                                g = 1.0f;
                                b = 0.0f;
                            }
                            else if (cycle < 0.5f) { // Green to Cyan
                                r = 0.0f;
                                g = 1.0f;
                                b = (cycle - 0.333f) / 0.167f;
                            }
                            else if (cycle < 0.666f) { // Cyan to Blue
                                r = 0.0f;
                                g = 1.0f - ((cycle - 0.5f) / 0.166f);
                                b = 1.0f;
                            }
                            else if (cycle < 0.833f) { // Blue to Magenta
                                r = (cycle - 0.666f) / 0.167f;
                                g = 0.0f;
                                b = 1.0f;
                            }
                            else { // Magenta to Red
                                r = 1.0f;
                                g = 0.0f;
                                b = 1.0f - ((cycle - 0.833f) / 0.167f);
                            }

                            // Convert to hex color code with proper format [RRGGBB[FF]]
                            char colorCode[13];
                            snprintf(colorCode, sizeof(colorCode), "[%02X%02X%02X[FF]]",
                                (int)(r * 255), (int)(g * 255), (int)(b * 255));

                            // Generate emoji names
                            std::string emojiName1 = "Smile_1_" + std::to_string(emojiCounter);
                            emojiCounter = (emojiCounter % 20) + 1;

                            std::string emojiName2 = "Smile_1_" + std::to_string(emojiCounter);
                            emojiCounter = (emojiCounter % 20) + 1;

                            std::string emojiName3 = "Smile_1_" + std::to_string(emojiCounter);
                            emojiCounter = (emojiCounter % 20) + 1;

                            std::string emojiName4 = "Smile_1_" + std::to_string(emojiCounter);
                            emojiCounter = (emojiCounter % 20) + 1;

                            // Build the messages with color codes
                            std::string msg1 = std::string(colorCode) + "";
                            std::string msg2 = std::string(colorCode) + "Get Nova at discord,gg/pgcentral ";
                            std::string msg4 = std::string(colorCode) + "Hosted with Nova Client ";
                            std::string msg6 = std::string(colorCode) + "Random Gun Event! ";

                            // Send all messages with shuffled emojis
                            Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(msg1.c_str()), false, IL2CPP::String::Create(emojiName1.c_str()));
                            std::this_thread::sleep_for(std::chrono::milliseconds(10));
                            Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(msg2.c_str()), false, IL2CPP::String::Create(emojiName2.c_str()));
                            std::this_thread::sleep_for(std::chrono::milliseconds(10));
                            Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(msg4.c_str()), false, IL2CPP::String::Create(emojiName3.c_str()));
                            std::this_thread::sleep_for(std::chrono::milliseconds(10));
                            Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(msg6.c_str()), false, IL2CPP::String::Create(emojiName4.c_str()));

                            lastSpamTick = now;
                        }
                    }
                }
                 static auto lastTick = std::chrono::steady_clock::now();
                 if (Variables::NovaSpamCrash && Pointers::PlayerMoveC::SendChat)
                 {
                     auto now = std::chrono::steady_clock::now();
                     auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - Variables::NovaKitSpamStartTime).count();

                     // Spam for 10 seconds
                     if (elapsed >= 10000)
                     {
                         Variables::NovaSpamCrash = false;
                     }
                     else
                     {
                         static auto lastSpamTick = std::chrono::steady_clock::now();
                         auto spamElapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastSpamTick).count();

                         // Send every 10ms for maximum spam
                         if (spamElapsed >= 10)
                         {
                             // Build massive NOVA string (100,000+ repetitions)
                             std::string novaSpam;
                             novaSpam.reserve(500000); // Reserve space for efficiency

                             for (int i = 0; i < 10000; i++)
                             {
                                 novaSpam += "NOVA";
                             }

                             // Send the massive message
                             Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(novaSpam.c_str()), false, nullptr);

                             lastSpamTick = now;
                         }
                     }
                 }
                if (Variables::SendChat)
                {
                    if (Variables::ChatLoop)
                    {
                        auto now = std::chrono::steady_clock::now();
                        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTick).count();

                        if (elapsed >= 500)
                        {
                            Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(Variables::SendChatInput), false, IL2CPP::String::Create(Variables::EmojiInput));
                            lastTick = now;
                        }
                        Variables::SendChat = Variables::ChatLoop;
                    }
                    else
                    {
                        Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create(Variables::SendChatInput), false, IL2CPP::String::Create(Variables::EmojiInput));
                        Variables::SendChat = false;
                    }
                }

                static auto lastTickNova = std::chrono::steady_clock::now();
                static int emojiCounter = 1;
                if (Variables::EnableFly && localPlayer.IsValid())
                {
                    auto transform = localPlayer.GetTransform();
                    if (transform && Pointers::Transform::GetPosition && Pointers::Transform::SetPosition && Pointers::Transform::GetForward)
                    {
                        Vector3 currentPos = Pointers::Transform::GetPosition(transform);
                        Vector3 forward = Pointers::Transform::GetForward(transform);

                        // Normalize forward vector (just X and Z, ignore Y for horizontal movement)
                        Vector3 horizontalForward = { forward.X, 0, forward.Z };
                        float length = sqrtf(horizontalForward.X * horizontalForward.X + horizontalForward.Z * horizontalForward.Z);
                        if (length > 0.001f) {
                            horizontalForward.X /= length;
                            horizontalForward.Z /= length;
                        }

                        // Calculate right vector (perpendicular to forward)
                        Vector3 right = { -horizontalForward.Z, 0, horizontalForward.X };

                        bool shouldMove = false;
                        Vector3 movement = { 0, 0, 0 };

                        // Forward/Backward (W/S)
                        if (GetAsyncKeyState('W') & 0x8000) {
                            movement.X += horizontalForward.X * Variables::FlySpeed;
                            movement.Z += horizontalForward.Z * Variables::FlySpeed;
                            shouldMove = true;
                        }
                        if (GetAsyncKeyState('S') & 0x8000) {
                            movement.X -= horizontalForward.X * Variables::FlySpeed;
                            movement.Z -= horizontalForward.Z * Variables::FlySpeed;
                            shouldMove = true;
                        }

                        // Strafe Left/Right (A/D)
                        if (GetAsyncKeyState('D') & 0x8000) {
                            movement.X -= right.X * Variables::FlySpeed;
                            movement.Z -= right.Z * Variables::FlySpeed;
                            shouldMove = true;
                        }
                        if (GetAsyncKeyState('A') & 0x8000) {
                            movement.X += right.X * Variables::FlySpeed;
                            movement.Z += right.Z * Variables::FlySpeed;
                            shouldMove = true;
                        }

                        // Up/Down (Space/Ctrl)
                        if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
                            movement.Y += Variables::FlySpeed;
                            shouldMove = true;
                        }
                        if (GetAsyncKeyState(VK_LCONTROL) & 0x8000) {
                            movement.Y -= Variables::FlySpeed;
                            shouldMove = true;
                        }

                        // Apply movement
                        if (shouldMove) {
                            currentPos.X += movement.X;
                            currentPos.Y += movement.Y;
                            currentPos.Z += movement.Z;
                            Pointers::Transform::SetPosition(transform, currentPos);
                        }

                        // Override gravity by setting velocity to 0 or custom value
                        auto characterController = *reinterpret_cast<IL2CPP::Object**>(reinterpret_cast<uintptr_t>(localPlayer.GetInstance()) + 0x74);
                        if (characterController) {
                            // CharacterController has a velocity field we can override
                            // This prevents gravity from pulling you down
                            Vector3* velocity = reinterpret_cast<Vector3*>(reinterpret_cast<uintptr_t>(characterController) + 0x48); // velocity offset
                            if (velocity) {
                                velocity->Y = Variables::FlyGravityOverride;
                            }
                        }

                        // Optional: Disable collisions for noclip
                        if (Variables::FlyNoclip && characterController) {
                            // Set CharacterController.detectCollisions = false
                            *reinterpret_cast<bool*>(reinterpret_cast<uintptr_t>(characterController) + 0x44) = false;
                        }
                        else if (!Variables::FlyNoclip && characterController) {
                            *reinterpret_cast<bool*>(reinterpret_cast<uintptr_t>(characterController) + 0x44) = true;
                        }
                    }
                }
                if (Variables::SendChatNova)
                {
                    auto now = std::chrono::steady_clock::now();
                    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTickNova).count();

                    if (elapsed >= 250)
                    {
                        std::string emojiName1 = "Smile_1_" + std::to_string(emojiCounter);
                        Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create("Join discord,gg/pgcentral to get it!"), false, IL2CPP::String::Create(emojiName1.c_str()));
                        emojiCounter = (emojiCounter % 20) + 1;

                        std::string emojiName2 = "Smile_1_" + std::to_string(emojiCounter);
                        Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create("Fully undetected, Best Features, always updated"), false, IL2CPP::String::Create(emojiName2.c_str()));
                        emojiCounter = (emojiCounter % 20) + 1;

                        std::string emojiName3 = "Smile_1_" + std::to_string(emojiCounter);
                        Pointers::PlayerMoveC::SendChat(localPlayer.GetInstance(), IL2CPP::String::Create("Nova, PG3D's Best Menu"), false, IL2CPP::String::Create(emojiName3.c_str()));
                        emojiCounter = (emojiCounter % 20) + 1;
                        lastTickNova = now;
                    }
                }
                else
                {
                    emojiCounter = 1;
                }

                if (Variables::SendFakeKill)
                {
                    if (Pointers::PlayerMoveC::SystemMessageFunc) {
                        Color white(1.f, 1.f, 1.f, 1.f);
                        Pointers::PlayerMoveC::SystemMessageFunc(
                            localPlayer.GetInstance(),
                            IL2CPP::String::Create(Variables::FakeKillVictim), 2,
                            IL2CPP::String::Create(""),
                            IL2CPP::String::Create(Variables::FakeKillKiller), 1,
                            white,
                            IL2CPP::String::Create("Weapon834")
                        );
                    }
                    Variables::SendFakeKill = false;
                }
                
                if (Variables::SendCustomSystemMessage)
                {
                    if (Pointers::PlayerMoveC::SystemMessageFunc) {
                        Color red(1.f, 0.f, 0.f, 1.f);
                        Pointers::PlayerMoveC::SystemMessageFunc(
                            localPlayer.GetInstance(),
                            IL2CPP::String::Create(Variables::CustomSystemMessage), 0,
                            IL2CPP::String::Create(""),
                            IL2CPP::String::Create(""), 0,
                            red,
                            nullptr
                        );
                    }
                    Variables::SendCustomSystemMessage = false;
                }
            }
            if (Variables::LoadCustomShaderTrigger) {
                LoadCustomChamsBundle();
                Variables::LoadCustomShaderTrigger = false; // Reset trigger
            }
            if (Variables::RescanAllShadersTrigger) {
                RebuildShaderList();
                Variables::RescanAllShadersTrigger = false; // Reset trigger
            }
            if (Variables::applyIdChange)
            {
                Variables::newPlayerID = Variables::idChangeBuffer;
                if (Variables::newPlayerID.empty()) {
                    ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("ID spoofing disabled.") });
                }
                else {
                    ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Player ID is now being spoofed!") });
                }
                Variables::applyIdChange = false;
            }

            if (Variables::OutputTokenTrigger)
            {
                if (Pointers::AuthDC::GetInstance && Pointers::AuthDC::GetToken)
                {
                    // 1. Get Instance (I)
                    void* instance = Pointers::AuthDC::GetInstance();

                    if (instance)
                    {
                        // 2. Call gT(instance)
                        // This executes the Void function at 0x1C but treats the return register as a String*
                        IL2CPP::String* monoString = Pointers::AuthDC::GetToken(instance);

                        // 3. Check and Print
                        if (monoString)
                        {
                            // This is the equivalent of ->ToString() in the source
                            std::string token = monoString->ToString();

                            printf("\n[NOVA] YOUR PLAYER TOKEN:\n%s\n\n", token.c_str());
                            ImGui::SetClipboardText(token.c_str());
                            ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Token copied!") });
                        }
                        else {
                            // If RAX/Return register was empty/null
                            ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("Token pointer was null.") });
                        }
                    }
                }
                Variables::OutputTokenTrigger = false;
            }

            // 2. LOGIN WITH TOKEN
            if (Variables::TokenLogin)
            {
                if (Variables::AUTH_PlayerToken.empty()) {
                    ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("No token entered!") });
                }
                else {
                    // Arm hook
                    Variables::AUTH_LoginWithToken = true;
                    // Trigger reset
                    TriggerAuthReset();
                    ImGui::InsertNotification({ ImGuiToastType::Info, 2000, OBF("Login attempt started...") });
                }
                Variables::TokenLogin = false;
            }
            if (Variables::applySlotChanges)
            {
                try {
                    switch (Variables::selectedSlotIndex)
                    {
                    case 1:
                    {
                        if (!Variables::savedPlayerProgressJson.empty())
                        {
                            json progress = json::parse(Variables::savedPlayerProgressJson);
                            if (progress.contains("28") && progress["28"].is_object())
                            {
                                auto& slot28 = progress["28"];
                                for (auto& category : slot28.items())
                                {
                                    if (category.value().is_object())
                                    {
                                        for (auto& weapon : category.value().items())
                                        {
                                            if (weapon.value().is_object())
                                            {
                                                weapon.value()["l"] = Variables::weaponEditLevel;
                                                weapon.value()["r"] = Variables::weaponEditRarity;
                                            }
                                        }
                                    }
                                }

                                json finalPayload;
                                finalPayload["28"] = slot28;
                                Websocket::UpdateData(finalPayload.dump());
                                ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Applied edited weapon slot!") });
                            }
                        }
                        break;
                    }
                    case 2:
                    {
                        json currencyPayload = {
                            {"3", {
                                {"Coins", Variables::currencyEditCoins},
                                {"GemsCurrency", Variables::currencyEditGems}
                            }}
                        };
                        Websocket::UpdateData(currencyPayload.dump());
                        ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Applied edited currency slot!") });
                        break;
                    }
                    case 3:
                    {
                        if (strlen(Variables::usernameEditBuffer) > 0)
                        {
                            json usernamePayload = {
                                {"1", {
                                    {"n", Variables::usernameEditBuffer}
                                }}
                            };
                            Websocket::UpdateData(usernamePayload.dump());
                            ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Applied edited username slot!") });
                        }
                        else
                        {
                            ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("Username field cannot be empty.") });
                        }
                        break;
                    }
                    case 4:
                    {
                        if (strlen(Variables::customSlotsBuffer) > 0)
                        {
                            json customPayload = json::parse(Variables::customSlotsBuffer);
                            Websocket::UpdateData(customPayload.dump());
                            ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Applied custom slots!") });
                        }
                        else
                        {
                            ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("Custom slots JSON cannot be empty.") });
                        }
                        break;
                    }
                    }
                }
                catch (const json::parse_error& e) {
                    printf("JSON Parse Error: %s\n", e.what());
                }
                Variables::applySlotChanges = false;
            }
            if (Variables::LocalProgress)
            {
                if (GetFullLocalProgress_ptr && Pointers::Json::Encode)
                {
                    IL2CPP::Object* progressDict = GetFullLocalProgress_ptr();
                    if (progressDict)
                    {
                        savedLocalProgressJson = Pointers::Json::Encode(progressDict)->ToString();

                        printf("\n--- LOCAL PROGRESS DUMP ---\n%s\n--- END DUMP ---\n\n", savedLocalProgressJson.c_str());
                        ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Local progress captured and logged!") });
                    }
                }
                Variables::LocalProgress = false;
            }
            if (Variables::ApplyLocalProgress)
            {
                if (!savedLocalProgressJson.empty())
                {
                    Websocket::UpdateData(savedLocalProgressJson);
                    ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Applied saved local progress!") });
                }
                else
                {
                    ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("No Local Progress Save Available.") });
                }
                Variables::ApplyLocalProgress = false;
            }

            if (Variables::GetPlayerProgress)
            {
                std::vector<int> allSlots;
                for (int i = 1; i <= 100; ++i) allSlots.push_back(i);
                CheckPlayerSlots(Variables::SpoofID, allSlots);
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Requesting player progress...") });
                Variables::GetPlayerProgress = false;
            }

            if (Variables::ApplyPlayerProgress)
            {
                if (!Variables::savedPlayerProgressJson.empty())
                {
                    Websocket::UpdateData(Variables::savedPlayerProgressJson);
                    ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Applied saved player progress!") });
                }
                else
                {
                    ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("No Player Progress Save Available.") });
                }
                Variables::ApplyPlayerProgress = false;
            }

            if (Variables::SafeMode != isSafeModeActive)
            {
                LPVOID saveProgressPtr = GetMappedPointer("ProgressUpdater", static_cast<uint64_t>(0x74));
                if (saveProgressPtr)
                {
                    if (Variables::SafeMode)
                    {
                        PatchToRet(saveProgressPtr);
                        ImGui::InsertNotification({ ImGuiToastType::Warning, 3000, OBF("Safe Mode ON: Progress saving is disabled.") });
                    }
                    else
                    {
                        RestoreMemory(saveProgressPtr);
                        ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Safe Mode OFF: Progress saving is enabled.") });
                    }
                    isSafeModeActive = Variables::SafeMode;
                }
            }

            if (Variables::ResetSlots)
            {
                if (ResetSlots_o)
                {
                    ResetSlots_o();
                    ImGui::InsertNotification({ ImGuiToastType::Success, 3000, OBF("Account progress has been reset!") });
                }
                Variables::ResetSlots = false;
            }

            if (Variables::ReloadSocket)
            {
                Socket::SendCommand(Commands::Reload());
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Reloading socket") });
                Variables::ReloadSocket = false;
            }

            if (Variables::AddCurrency)
            {
                Socket::SendNotifCommand(OBF("Add Currency"), Commands::Currency());
                Variables::AddCurrency = false;
            }

            if (Variables::SpendCurrency)
            {
                Socket::SendNotifCommand(OBF("Spend Currency"), Commands::Currency(true));
                Variables::SpendCurrency = false;
            }
            if (Variables::AddIndividualAvatar)
            {
                int selectedAvatarId = Lists::AvatarList[Variables::ProfileAvatarType].first;
                Socket::SendNotifCommand(OBF("Add Avatar"), Commands::AddDecoration(selectedAvatarId));
                Variables::AddIndividualAvatar = false;
            }
            if (Variables::GiftTest)
            {
                long long now = std::chrono::duration_cast<std::chrono::seconds>(
                    std::chrono::system_clock::now().time_since_epoch()
                ).count();

                std::string giftId = Commands::SENDER_ID + "." + std::to_string(now) + ".9";

                // --- STEP 1: INITIALIZE (Fixes variable error) ---
                Socket::SendNotifCommand(
                    OBF("Step 1: Setting up..."),
                    Commands::SpoofBonusSetup(now),
                    false
                );

                std::this_thread::sleep_for(std::chrono::milliseconds(150));

                // --- STEP 2: PURCHASE (Fake Payment) ---
                Socket::SendNotifCommand(
                    OBF("Step 2: Spoofing Payment..."),
                    Commands::SpoofPaidGoblinSnapshot(giftId, now),
                    false
                );

                std::this_thread::sleep_for(std::chrono::milliseconds(150));

                // --- STEP 3: DELIVER ---
                Socket::SendNotifCommand(
                    OBF("Step 3: Sending Gift..."),
                    Commands::CreatePaidGoblinCommand(giftId),
                    false
                );

                Variables::GiftTest = false;
            }

            if (Variables::LoadoutFixer)
            {
                Socket::SendNotifCommand(OBF("Resetting Loadouts1"), Commands::SetLoadout(0));
                Socket::SendNotifCommand(OBF("Resetting Loadouts2"), Commands::SetLoadout(1));
                Socket::SendNotifCommand(OBF("Resetting Loadouts3"), Commands::SetLoadout(2));
                Socket::SendNotifCommand(OBF("Resetting Loadouts4"), Commands::ResetLoadout());

                Variables::LoadoutFixer = false;
            }
            if (Variables::AddAllAvatars)
            {
                for (const auto& avatar : Lists::AvatarList) {
                    Socket::SendNotifCommand(OBF("Add All Avatars"), Commands::AddDecoration(avatar.first));
                }
                Variables::AddAllAvatars = false;
            }
            if (Variables::AddIndividualBackground)
            {
                int selectedBgId = Lists::BackgroundList[Variables::ProfileBackgroundType].first;
                Socket::SendNotifCommand(OBF("Add Background"), Commands::AddDecoration(selectedBgId));
                Variables::AddIndividualBackground = false;
            }
            if (Variables::AddAllBackgrounds)
            {
                for (const auto& bg : Lists::BackgroundList) {
                    Socket::SendNotifCommand(OBF("Add All Backgrounds"), Commands::AddDecoration(bg.first));
                }
                Variables::AddAllBackgrounds = false;
            }
            if (Variables::AddIndividualFrame)
            {
                int selectedFrameId = Lists::FrameList[Variables::ProfileFrameType].first;
                Socket::SendNotifCommand(OBF("Add Frame"), Commands::AddDecoration(selectedFrameId));
                Variables::AddIndividualFrame = false;
            }
            if (SimpleFilePicker::is_ready)
            {
                if (!SimpleFilePicker::result_path.empty()) {
                    Variables::SelectedSkinFilePath = SimpleFilePicker::result_path;
                    Variables::SelectedSkinFileName = Variables::SelectedSkinFilePath.substr(Variables::SelectedSkinFilePath.find_last_of("/\\") + 1);
                }
                SimpleFilePicker::is_ready = false;
            }
            if (Variables::UploadCustomSkin)
            {
                if (!Variables::SelectedSkinFilePath.empty() && strlen(Variables::SkinNameBuffer) > 0)
                {
                    std::vector<unsigned char> fileBytes = Variables::ReadFileBytes(Variables::SelectedSkinFilePath);

                    if (!fileBytes.empty()) {
                        std::string base64String = Variables::Base64Encode(fileBytes.data(), fileBytes.size());
                        std::string skinName(Variables::SkinNameBuffer);
                        Socket::SendNotifCommand(OBF("Uploading Skin..."), Commands::AddSkin(skinName, base64String));
                    }
                    else {
                        Socket::SendNotifCommand(OBF("Error"), OBF("Failed to read the skin file."));
                    }
                }
                Variables::UploadCustomSkin = false;
            }

            if (Variables::AddAllFrames)
            {
                for (const auto& frame : Lists::FrameList) {
                    Socket::SendNotifCommand(OBF("Add All Frames"), Commands::AddDecoration(frame.first));
                }
                Variables::AddAllFrames = false;
            }
            if (Variables::AddModule)
            {
                Socket::SendNotifCommand(OBF("Add Module"), Commands::AddModule(346009 + (Variables::ModuleType * 1000)));
                Variables::AddModule = false;
            }

            if (Variables::AddAllModules)
            {
                Socket::SendNotifCommand(OBF("Add All Modules"), Commands::AddAllModules());
                Variables::AddAllModules = false;
            }

            if (Variables::UpgradeModule)
            {
                Socket::SendNotifCommand(OBF("Upgrade Module"), Commands::UpgradeModule(304009 + (Variables::ModuleType * 1000)));
                Variables::UpgradeModule = false;
            }

            if (Variables::UpgradeAllModules)
            {
                Socket::SendNotifCommand(OBF("Upgrade All Modules"), Commands::UpgradeAllModules());
                Variables::UpgradeAllModules = false;
            }

            if (Variables::AddConsumable)
            {
                CommandsID ID = CommandsID::InventoryAddItemConsumable;
                int I = 0, T = 0;

                if (Constants::ConsumableMapping.count(Variables::ConsumableType))
                {
                    std::tie(I, T) = Constants::ConsumableMapping.at(Variables::ConsumableType);

                    if (Variables::ConsumableType < 3)
                    {
                        ID = CommandsID::GameEvents_UpdateFreeSpin;
                    }

                    Socket::SendNotifCommand(OBF("Add Consumable"), Commands::AddConsumable(ID, I, T));
                }

                Variables::AddConsumable = false;
            }
            if (Variables::AddWeapon)
            {
                const WeaponData::WeaponInfo* weapon = nullptr;
                if (Variables::WeaponAddType == 0) weapon = WeaponData::FindByName(Variables::WeaponAddBuffer);
                else if (Variables::WeaponAddType == 1) weapon = WeaponData::FindByGallery(atoi(Variables::WeaponAddBuffer));
                else if (Variables::WeaponAddType == 2) weapon = WeaponData::FindByIndex(atoi(Variables::WeaponAddBuffer));

                if (weapon) {
                    int finalRarity = Variables::UseDefaultRarity ? weapon->Rarity : Variables::WeaponAddRarity;
                    json cmd = Commands::AddWeaponJson(weapon->Index, Variables::WeaponAddLevel, finalRarity);
                    Socket::SendNotifCommand(OBF("Add Weapon"), CreateSnapshot(json::array({ cmd })));
                }
                Variables::AddWeapon = false;
            }

            if (Variables::RemoveWeapon)
            {
                const WeaponData::WeaponInfo* weapon = nullptr;
                if (Variables::WeaponRemoveType == 0) weapon = WeaponData::FindByName(Variables::WeaponRemoveBuffer);
                else if (Variables::WeaponRemoveType == 1) weapon = WeaponData::FindByGallery(atoi(Variables::WeaponRemoveBuffer));
                else if (Variables::WeaponRemoveType == 2) weapon = WeaponData::FindByIndex(atoi(Variables::WeaponRemoveBuffer));

                if (weapon) {
                    json cmd = Commands::RemoveWeaponJson(weapon->Index);
                    Socket::SendNotifCommand(OBF("Remove Weapon"), CreateSnapshot(json::array({ cmd })));
                }
                Variables::RemoveWeapon = false;
            }

            if (Variables::AddSelectedWeapons)
            {
                Socket::SendNotifCommand(OBF("Add Selected Weapons"), Commands::AddSelectedWeaponsJson(Variables::WeaponAddStartIndex, Variables::WeaponAddEndIndex, Variables::WeaponAddLevel, Variables::WeaponAddRarity, Variables::UseDefaultRarity));
                Variables::AddSelectedWeapons = false;
            }
            if (Variables::AddDlcWeapons)
            {
                Socket::SendNotifCommand(OBF("Add DLC Weapons"), Commands::AddDlcWeaponsJson(Variables::WeaponAddLevel, Variables::WeaponAddRarity, Variables::UseDefaultRarity));
                Variables::AddDlcWeapons = false;
            }

            if (Variables::AddWeaponParts)
            {
                if (WeaponData::isReady && WeaponData::allCraftableWeapons &&
                    Variables::selectedCraftableWeaponIndex >= 0 &&
                    Variables::selectedCraftableWeaponIndex < WeaponData::allCraftableWeapons->size())
                {
                    const auto& weapon = (*WeaponData::allCraftableWeapons)[Variables::selectedCraftableWeaponIndex];
                    json cmd = Commands::AddWeaponPartsJson(weapon.Index, Variables::WeaponPartAmount);
                    Socket::SendNotifCommand(OBF("Add Weapon Parts"), CreateSnapshot(json::array({ cmd })));
                }
                Variables::AddWeaponParts = false;
            }

            if (Variables::AddAllWeaponParts)
            {
                Socket::SendNotifCommand(OBF("Add All Weapon Parts"), Commands::AddAllWeaponPartsJson(Variables::WeaponPartAmount));
                Variables::AddAllWeaponParts = false;
            }
            if (Variables::RemoveSelectedWeapons)
            {
                Socket::SendNotifCommand(OBF("Remove Selected Weapons"), Commands::RemoveSelectedWeaponsJson(Variables::WeaponRemoveStartIndex, Variables::WeaponRemoveEndIndex));
                Variables::RemoveSelectedWeapons = false;
            }

            if (Variables::AddAllWeapons)
            {
                Socket::SendNotifCommand(OBF("Add All Weapons"), Commands::AddAllWeaponsJson(Variables::WeaponAddLevel, Variables::WeaponAddRarity, Variables::UseDefaultRarity));
                Variables::AddAllWeapons = false;
            }

            if (Variables::RemoveAllWeapons)
            {
                Socket::SendNotifCommand(OBF("Remove All Weapons"), Commands::RemoveAllWeaponsJson());
                Variables::RemoveAllWeapons = false;
            }
            if (Variables::SetRank)
            {
                Socket::SendNotifCommand(OBF("Set Rank"), Commands::SetRank(Variables::ClanRank, Variables::RankPoints));
                Variables::SetRank = false;
            }
            if (Variables::SetGoblinsPositive)
            {
                Socket::SendNotifCommand(OBF("Add Goblin Time"), Commands::SetGoblinsPositive(Variables::GoblinDays));

                Variables::SetGoblinsPositive = false;
            }
            if (Variables::SetGoblinsNegative)
            {
                Socket::SendNotifCommand(OBF("Remove Goblin Time"), Commands::SetGoblinsNegative(Variables::GoblinDays));
                Variables::SetGoblinsNegative = false;
            }

            if (Variables::BugClanFort)
            {
                Socket::SendNotifCommand(OBF("Bugging Clan Fort"), Commands::BugClanFort());
                Variables::BugClanFort = false;
            }if (Variables::UnBugClanFort)
            {
                Socket::SendNotifCommand(OBF("Unbugging Clan Fort"), Commands::UnBugClanFort());
                Variables::UnBugClanFort = false;
            }

            if (Variables::CompleteTutorial)
            {
                Socket::SendNotifCommand(OBF("Complete Tutorial"), Commands::CompleteTutorial());
                Variables::CompleteTutorial = false;
            }

            if (Variables::AddBadge)
            {
                Socket::SendNotifCommand(OBF("Add Veteran Badge"), Commands::VeteranBadge());
                Variables::AddBadge = false;
            }

            if (Variables::RemoveBadge)
            {
                Socket::SendNotifCommand(OBF("Remove Veteran Badge"), Commands::VeteranBadge(true));
                Variables::RemoveBadge = false;
            }

            if (Variables::SetLevel)
            {
                Socket::SendNotifCommand(OBF("Set Level"), Commands::SetLevel(Variables::AdderLevel));
                Variables::SetLevel = false;
            }
            if (Variables::ChangeAccountName)
            {
                Socket::SendNotifCommand(OBF("Set Name"), Commands::ChangeNickname(Variables::AccountNameBuffer));
                Variables::ChangeAccountName = false;
            }
            if (Variables::SetSandboxHeart) {
                Socket::SendNotifCommand(OBF("Set Heart Count"), Commands::SetSandboxHeart(Variables::SandboxHeartCount));
                Variables::SetSandboxHeart = false;
            }
            if (Variables::SetSandboxWings) {
                Socket::SendNotifCommand(OBF("Set Wings Count"), Commands::SetSandboxWings(Variables::SandboxWingsCount));
                Variables::SetSandboxWings = false;
            }
            if (Variables::SetSandboxDisco) {
                Socket::SendNotifCommand(OBF("Set Disco Count"), Commands::SetSandboxDisco(Variables::SandboxDiscoCount));
                Variables::SetSandboxDisco = false;
            }
            if (Variables::SetSandboxHead) {
                Socket::SendNotifCommand(OBF("Set Head Count"), Commands::SetSandboxHead(Variables::SandboxHeadCount));
                Variables::SetSandboxHead = false;
            }
            if (Variables::SetSandboxBear) {
                Socket::SendNotifCommand(OBF("Set Bear Count"), Commands::SetSandboxBear(Variables::SandboxBearCount));
                Variables::SetSandboxBear = false;
            }
            if (Variables::SetKeys) {
                Socket::SendNotifCommand(OBF("Set Keys"), Commands::SetKeys(Variables::KeyCount, Variables::KeyLotteryCause));
                Variables::SetKeys = false;
            }
            if (Variables::SetPayingUser) {
                Socket::SendNotifCommand(OBF("Set Paying User (1/2)"), Commands::SetPayingUser1());
                Socket::SendNotifCommand(OBF("Set Paying User (2/2)"), Commands::SetPayingUser2());
                Variables::SetPayingUser = false;
            }

            if (Variables::AddWin)
            {
                const std::array<int, 10> GameModeMapping = { 0, 2, 8, 5, 31, 20, 16, 1, 2, 3 };
                const int maxGameMode = static_cast<int>(GameModeMapping.size());
                int GameModeWin = (Variables::GameMode < maxGameMode) ? GameModeMapping[Variables::GameMode] : 0;
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Adding Wins, please wait...") });
                json Command;
                if (Variables::GameMode < 7) {
                    Command = Commands::AddWin(GameModeWin);
                }
                else if (Variables::GameMode < 10) {
                    Command = Commands::AddWinRaid(GameModeWin);
                }
                else {
                    Command = Commands::AddWinTournament();
                }

                for (int i = 0; i < Variables::WinsAmount; ++i) {
                    Socket::SendCommand(Command);
                }
                Variables::AddWin = false;
            }

            if (Variables::MonthlyStats)
            {
                Socket::SendNotifCommand(OBF("Update Monthly Stats"), Commands::UpdateMonthlyStats(Variables::Kills, Variables::Deaths, Variables::HeadShots, Variables::KillStreak, Variables::WinStreak));
                Variables::MonthlyStats = false;
            }

            if (Variables::SetClanFort)
            {
                Socket::SendNotifCommand(OBF("Set Clan Fort Level"), Commands::SetClanFortLevel(Variables::ClanLevel), false);
                Variables::SetClanFort = false;
            }

            if (Variables::SetClanTank)
            {
                Socket::SendNotifCommand(OBF("Set Clan Tank Level"), Commands::SetClanTankLevel(Variables::ClanLevel), false);
                Variables::SetClanTank = false;
            }

            if (Variables::EditClanLogo)
            {
                Socket::SendNotifCommand(OBF("Edit Clan Logo"), Commands::EditClan(Lists::ClanLogos[Variables::LogoType]), false);
                Variables::EditClanLogo = false;
            }

            if (Variables::EditClanName)
            {
                Socket::SendNotifCommand(OBF("Edit Clan Name"), Commands::EditClanName(Variables::ClanNameColor), false);
                Variables::EditClanName = false;
            }

            if (Variables::AddValor)
            {
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Trying to Add Valor...") });
                for (short i = 0; i < Variables::ValorRepeats; ++i)
                {
                    Socket::SendCommand(Commands::AddClanValor());
                }

                Variables::AddValor = false;
            }
            if (Variables::CustomBattlepassSender)
            {
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Step 1/4: Wiping old pass slot...") });
                Socket::SendCommand(Commands::WipePassSlot());
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Step 2/4: Sending custom pass data...") });
                Socket::SendCommand(Commands::SendCustomBattlepass(Variables::PassDayCount, Variables::MaxTierNumber));
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Step 3/4: Setting pass experience...") });
                Socket::SendCommand(Commands::SetPassExperience());
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Step 4/4: Finalizing pass...") });
                Socket::SendCommand(Commands::FinalizePass());
                ImGui::InsertNotification({ ImGuiToastType::Success, 5000, OBF("Custom Battlepass Added!") });
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                Socket::SendCommand(Commands::Reload());
                Variables::CustomBattlepassSender = false;
            }
            if (Variables::GiftingPassSender)
            {
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Step 1/4: Wiping old pass slot...") });
                Socket::SendCommand(Commands::WipePassSlot());
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Step 2/4: Sending gift pass data...") });
                Socket::SendCommand(Commands::CustomGiftingPass(Variables::currentGiftItems));
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                ImGui::InsertNotification({ ImGuiToastType::Success, 5000, OBF("Gift Pass Sent!") });
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                Socket::SendCommand(Commands::Reload());
                Variables::GiftingPassSender = false;
            }
            if (Variables::GiftTester)
            {
                // Ensure we actually have items to send
                if (!Variables::currentGiftItems.empty())
                {
                    ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Step 1/4: Wiping old pass slot...") });
                    Socket::SendCommand(Commands::WipePassSlot());

                    std::this_thread::sleep_for(std::chrono::milliseconds(500));

                    ImGui::InsertNotification({ ImGuiToastType::Info, 3000, OBF("Step 2/4: Sending TEST split-pass data...") });

                    // Call the new command we made
                    Socket::SendCommand(Commands::TestGiftingCommand(Variables::currentGiftItems));

                    std::this_thread::sleep_for(std::chrono::milliseconds(500));

                    ImGui::InsertNotification({ ImGuiToastType::Success, 5000, OBF("Test Pass Sent!") });

                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    Socket::SendCommand(Commands::Reload());
                }
                else
                {
                    ImGui::InsertNotification({ ImGuiToastType::Error, 3000, OBF("Gift list is empty!") });
                }

                Variables::GiftTester = false;
            }
            if (Variables::CompleteClanTasks)
            {
                Socket::SendNotifCommand(OBF("Complete Clan Tasks"), Commands::CompleteClanTasks());
                Variables::CompleteClanTasks = false;
            }
            if (Variables::DumpOfferItemTypes)
            {
                Variables::DumpOfferItemTypes = false;
                static const std::map<std::string, int> offerItemType = {
                    {"None", 0}, {"Weapon", 10}, {"Armor", 20}, {"Mask", 30}, {"Hat", 40},
                    {"Boots", 50}, {"Cape", 60}, {"Skin", 65}, {"Gadget", 70}, {"Pet", 80},
                    {"Egg", 83}, {"LobbyItem", 85}, {"FortItem", 90}, {"Gems", 1000},
                    {"Coins", 1010}, {"Leprechaun", 1020}, {"WeaponUpgrade", 1030},
                    {"GachaFreeSpin", 1040}, {"EventCurrency", 1050}, {"VIP", 1060},
                    {"Parts", 1070}, {"Royale", 1080}, {"BattlePassLevel", 1090},
                    {"BattlePassExp", 1100}, {"BattlePassCurrency", 1110}, {"GoldenSkin", 1120},
                    {"EventChest", 1130}, {"CraftCurrency", 1140}, {"Module", 1150},
                    {"ModulePoint", 1155}, {"ModuleChest", 1160}, {"WeaponSkin", 1170},
                    {"ClanCurrency", 1180}, {"Coupons", 1190}, {"Currency", 1200},
                    {"Character", 1210}, {"ClanShields", 1220}, {"ClanLootBox", 1230},
                    {"ClanPlaceable", 1240}, {"ClanPlaceablePoint", 1250}, {"Detail", 1300},
                    {"WeaponLevelUpgrade", 1310}, {"PlayerBuff", 1320}, {"ClanBuff", 1330},
                    {"WeaponQualityUpgrade", 1340}, 
                    //{"ArmorSkin", 1350}
                    //, 
                    {"ClanBuilding", 1360},
                    {"ClanBuildingPoint", 1370}, {"FreeUpgrade", 1380}, {"Chest", 1390},
                    {"Exp", 1400}, {"Stats", 1410}, {"ModeSlots", 1420}, {"Executable", 1430},
                    {"Tank", 1440}, {"VIP20", 1450}, {"LootBox", 1460}, {"Graffiti", 1470},
                    {"PixelPassExp", 1490}, {"ClanRankExperience", 1500}, {"WearSkin", 1510},
                    {"Applicable", 1520}, {"CraftSet", 1530}, {"FeatureExp", 1540},
                    {"PackagedItem", 1550}, {"Achievement", 1560}, {"ExpirySimple", 1570},
                    {"Static", 1580}, {"GemsHarvester", 1590}, {"TreasureMap", 1600},
                    {"ProfileBackgroundUI", 1610},{"PortraitFrameUI", 1620},{"PortraitUI", 1630}
                };
                if (ContentRegister::GetInstance != nullptr)
                {
                    std::string currentPath = std::filesystem::current_path().string();
                    std::ofstream dumpStream(currentPath + "\\OfferItemTypeDumpWithNames.json", std::ios_base::trunc);
                    std::vector<DumpEntry> allItems;
                    for (const auto& pair : offerItemType)
                    {
                        const std::string& name = pair.first;
                        int type = pair.second;

                        ContentRegister::IterateKeyRegister(type, [&](IL2CPP::String* x, int index) {
                            allItems.push_back({ name, type, index, x });
                            });
                    }
                    dumpStream << "[\n";
                    std::string currentCategory = "";
                    bool firstItem = true;
                    bool isFirstCategory = true;
                    for (const auto& entry : allItems)
                    {
                        if (entry.Category != currentCategory) {
                            if (!isFirstCategory) {
                                dumpStream << "\n    ]\n  },\n";
                            }
                            dumpStream << "  {\n";
                            dumpStream << "    \"Category\": \"" << entry.Category << "\",\n";
                            dumpStream << "    \"TypeID\": " << entry.TypeID << ",\n";
                            dumpStream << "    \"Items\": [\n";

                            currentCategory = entry.Category;
                            firstItem = true;
                            isFirstCategory = false;
                        }

                        if (!firstItem) dumpStream << ",\n";
                        std::string internalID = entry.RawKey ? entry.RawKey->ToString() : "NULL";
                        std::string realName = "Unknown";
                        if (entry.RawKey)
                        {
                            IL2CPP::Object* itemObj = nullptr;

                            if (OfferItem::GetItemTyped)
                                itemObj = OfferItem::GetItemTyped(entry.TypeID, entry.RawKey, 1);

                            if (!itemObj && OfferItem::GetItemByString)
                                itemObj = OfferItem::GetItemByString(entry.RawKey);

                            if (itemObj) {
                                IL2CPP::String* nameStr = nullptr;
                                if (OfferItem::GetName) nameStr = OfferItem::GetName(itemObj);
                                if (!nameStr && OfferItem::GetNameDefault) nameStr = OfferItem::GetNameDefault(itemObj);

                                if (nameStr) realName = nameStr->ToString();
                            }
                        }

                        json itemJson;
                        itemJson["Index"] = entry.Index;
                        itemJson["ID"] = internalID;
                        itemJson["Name"] = realName;
                        dumpStream << "      " << itemJson.dump();
                        dumpStream.flush();
                        firstItem = false;
                    }

                    if (!allItems.empty()) {
                        dumpStream << "\n    ]\n  }\n";
                    }

                    dumpStream << "]\n";
                    dumpStream.flush();

                    ImGui::InsertNotification({ ImGuiToastType::Success, 5000, "Dump Complete!" });
                }
            }
            if (Variables::CheckSlots[0])
            {
                CheckMySlots(56, Variables::CompleteTutorial);
                Variables::CheckSlots[0] = false;
            }

            if (Variables::CheckSlots[1])
            {
                CheckMySlots(37, Variables::UpgradeModule);
                Variables::CheckSlots[1] = false;
            }

            if (Variables::CheckSlots[2])
            {
                CheckMySlots(37, Variables::UpgradeAllModules);
                Variables::CheckSlots[2] = false;
            }

            if (Variables::SendCommand)
            {
                Socket::SendNotifCommand(OBF("Custom Command"), Commands::Custom());
                Variables::SendCommand = false;
            }
        }
        return PixelTime_o(Instance);
    }

    void Init()
    {
        IL2CPP::CommonCShrap::INIT();

       // printf("\n\n[CHAMS DEBUG] Initializing Chams Pointers...\n");
        Pointers::Shader::Find = reinterpret_cast<decltype(Pointers::Shader::Find)>(GetMethodPointer("UnityEngine.Shader", 0x0, "UnityEngine.CoreModule.dll"));
       // printf("  > Finding Shader::Find... %s\n", Pointers::Shader::Find ? "OK!" : "FAILED!");
        Pointers::Material::ctor = reinterpret_cast<decltype(Pointers::Material::ctor)>(GetMethodPointer("UnityEngine.Material", ".ctor", "UnityEngine.CoreModule.dll"));
       // printf("  > Finding Material::.ctor... %s\n", Pointers::Material::ctor ? "OK!" : "FAILED!");
        Pointers::Material::SetInt = reinterpret_cast<decltype(Pointers::Material::SetInt)>(GetMethodPointer("UnityEngine.Material", "SetInt", "UnityEngine.CoreModule.dll"));
        //printf("  > Finding Material::SetInt... %s\n", Pointers::Material::SetInt ? "OK!" : "FAILED!");
        Pointers::Material::SetColor = reinterpret_cast<decltype(Pointers::Material::SetColor)>(GetMethodPointer("UnityEngine.Material", "SetColor", "UnityEngine.CoreModule.dll"));
        //printf("  > Finding Material::SetColor... %s\n", Pointers::Material::SetColor ? "OK!" : "FAILED!");
        Pointers::Material::SetFloat = reinterpret_cast<decltype(Pointers::Material::SetFloat)>(GetMethodPointer("UnityEngine.Material", "SetFloat", "UnityEngine.CoreModule.dll"));
       // printf("  > Finding Material::SetFloat... %s\n", Pointers::Material::SetFloat ? "OK!" : "FAILED!");
        Pointers::Renderer::get_materials = reinterpret_cast<decltype(Pointers::Renderer::get_materials)>(GetMethodPointer("UnityEngine.Renderer", "get_materials", "UnityEngine.CoreModule.dll"));
       // printf("  > Finding Renderer::get_materials... %s\n", Pointers::Renderer::get_materials ? "OK!" : "FAILED!");
        Pointers::Renderer::set_materials = reinterpret_cast<decltype(Pointers::Renderer::set_materials)>(GetMethodPointer("UnityEngine.Renderer", "set_materials", "UnityEngine.CoreModule.dll"));
       // printf("  > Finding Renderer::set_materials... %s\n", Pointers::Renderer::set_materials ? "OK!" : "FAILED!");
        Pointers::Resources::FindObjectsOfTypeAll = reinterpret_cast<decltype(Pointers::Resources::FindObjectsOfTypeAll)>(
            GetMethodPointer("UnityEngine.Resources", "FindObjectsOfTypeAll", "UnityEngine.CoreModule.dll")
            );
       // printf("  > Finding Resources::FindObjectsOfTypeAll... %s\n", Pointers::Resources::FindObjectsOfTypeAll ? "OK!" : "FAILED!");

        Pointers::Object::get_name = reinterpret_cast<decltype(Pointers::Object::get_name)>(
            GetMethodPointer("UnityEngine.Object", "get_name", "UnityEngine.CoreModule.dll")
            );
       // printf("  > Finding Object::get_name... %s\n", Pointers::Object::get_name ? "OK!" : "FAILED!");
        Pointers::Renderer::GetMaterial = reinterpret_cast<decltype(Pointers::Renderer::GetMaterial)>(GetMethodPointer("UnityEngine.Renderer", "get_material", "UnityEngine.CoreModule.dll"));
        Pointers::Material::set_Shader = reinterpret_cast<decltype(Pointers::Material::set_Shader)>(GetMethodPointer("UnityEngine.Material", "set_shader", "UnityEngine.CoreModule.dll"));
        Pointers::Material::get_Shader = reinterpret_cast<decltype(Pointers::Material::get_Shader)>(GetMethodPointer("UnityEngine.Material", "get_shader", "UnityEngine.CoreModule.dll"));

       // HookMethod("BonusController", 0xd, Features::Bonuses::BonusController_SpawnBonus_hk, (LPVOID*)&Features::Bonuses::BonusController_SpawnBonus_o);
        Pointers::Component::GetTransform = reinterpret_cast<decltype(Pointers::Component::GetTransform)>(GetMethodPointer("UnityEngine.Component", "get_transform", "UnityEngine.CoreModule.dll"));
        Pointers::Transform::GetPosition = reinterpret_cast<decltype(Pointers::Transform::GetPosition)>(GetMethodPointer("UnityEngine.Transform", "get_position", "UnityEngine.CoreModule.dll"));
        Pointers::Transform::GetForward = reinterpret_cast<decltype(Pointers::Transform::GetForward)>(GetMethodPointer("UnityEngine.Transform", "get_forward", "UnityEngine.CoreModule.dll"));
        Pointers::Transform::SetPosition = reinterpret_cast<decltype(Pointers::Transform::SetPosition)>(GetMethodPointer("UnityEngine.Transform", "set_position", "UnityEngine.CoreModule.dll")); // ADD THIS
        Pointers::Camera::GetMain = reinterpret_cast<decltype(Pointers::Camera::GetMain)>(GetMethodPointer("UnityEngine.Camera", "get_main", "UnityEngine.CoreModule.dll"));
        Pointers::Camera::WorldToScreenPoint = reinterpret_cast<decltype(Pointers::Camera::WorldToScreenPoint)>(GetMethodPointer("UnityEngine.Camera", 0x38, "UnityEngine.CoreModule.dll"));
        Pointers::Camera::GetCameraFromBase = reinterpret_cast<decltype(Pointers::Camera::GetCameraFromBase)>(GetMethodPointer("BaseCamera", "get_camera"));
        Pointers::Time::DeltaTime = reinterpret_cast<decltype(Pointers::Time::DeltaTime)>(
            GetMethodPointer("UnityEngine.Time", "get_deltaTime", "UnityEngine.CoreModule.dll")
            );

        // Screen
        Pointers::Screen::GetWidth = reinterpret_cast<decltype(Pointers::Screen::GetWidth)>(
            GetMethodPointer("UnityEngine.Screen", "get_width", "UnityEngine.CoreModule.dll")
            );
        Pointers::Screen::GetHeight = reinterpret_cast<decltype(Pointers::Screen::GetHeight)>(
            GetMethodPointer("UnityEngine.Screen", "get_height", "UnityEngine.CoreModule.dll")
            );

        // Physics
        Pointers::Physics::Raycast = reinterpret_cast<decltype(Pointers::Physics::Raycast)>(
            GetMethodPointer("UnityEngine.Physics", "Raycast", "UnityEngine.PhysicsModule.dll")
            );

        // GameObject
        Pointers::GameObject::GetInstanceID = reinterpret_cast<decltype(Pointers::GameObject::GetInstanceID)>(
            GetMethodPointer("UnityEngine.GameObject", 0x0, "UnityEngine.CoreModule.dll")
            );

        // Transform
        Pointers::Transform::GetRotation = reinterpret_cast<decltype(Pointers::Transform::GetRotation)>(
            GetMethodPointer("UnityEngine.Transform", "get_rotation", "UnityEngine.CoreModule.dll")
            );
        Pointers::Transform::SetRotation = reinterpret_cast<decltype(Pointers::Transform::SetRotation)>(
            GetMethodPointer("UnityEngine.Transform", "set_rotation", "UnityEngine.CoreModule.dll")
            );
        Pointers::Transform::LookAt = reinterpret_cast<decltype(Pointers::Transform::LookAt)>(
            GetMethodPointer("UnityEngine.Transform", "LookAt", "UnityEngine.CoreModule.dll")
            );
        Pointers::PlayerDamageable::IsEnemyTo = reinterpret_cast<decltype(Pointers::PlayerDamageable::IsEnemyTo)>(GetMethodPointer("PlayerDamageable", "IsEnemyTo"));
        Pointers::PlayerDamageable::IsDead = reinterpret_cast<decltype(Pointers::PlayerDamageable::IsDead)>(GetMethodPointer("PlayerDamageable", "IsDead"));

        Pointers::PlayerMoveC::GetBaseCamera = reinterpret_cast<decltype(Pointers::PlayerMoveC::GetBaseCamera)>(GetMethodPointer("Player_move_c", 0x8c));
        Pointers::PlayerMoveC::GetHealth = reinterpret_cast<decltype(Pointers::PlayerMoveC::GetHealth)>(GetMethodPointer("Player_move_c", 0x2bb));
        Pointers::PlayerMoveC::GetMaxHealth = reinterpret_cast<decltype(Pointers::PlayerMoveC::GetMaxHealth)>(GetMethodPointer("Player_move_c", 0x2c3));
        Pointers::PlayerMoveC::SetHealth = reinterpret_cast<decltype(Pointers::PlayerMoveC::SetHealth)>(GetMethodPointer("Player_move_c", 0x2bc));

        Pointers::PlayerMoveC::SetXrayShader = reinterpret_cast<decltype(Pointers::PlayerMoveC::SetXrayShader)>(GetMethodPointer("Player_move_c", 0x184));
        Pointers::PlayerMoveC::ShotPressed = reinterpret_cast<decltype(Pointers::PlayerMoveC::ShotPressed)>(GetMethodPointer("Player_move_c", 0x37f));

        Pointers::PlayerMoveC::SendChat = reinterpret_cast<decltype(Pointers::PlayerMoveC::SendChat)>(GetMethodPointer("Player_move_c", 0xce));
        Pointers::PlayerMoveC::SystemMessageFunc = reinterpret_cast<decltype(Pointers::PlayerMoveC::SystemMessageFunc)>(GetMethodPointer("Player_move_c", 0xfe));

        auto pickupControllerClass = IL2CPP::ClassMapping::GetClass("PickUpObjectController");
        if (pickupControllerClass) {
            Pointers::PickupObjectController::s_Instance = pickupControllerClass->GetField(0x0);
            Pointers::PickupObjectController::AddPickUpObject = reinterpret_cast<decltype(Pointers::PickupObjectController::AddPickUpObject)>(pickupControllerClass->GetMethod(0x5)->GetPointer());
        }

        Pointers::TextMesh::GetText = reinterpret_cast<decltype(Pointers::TextMesh::GetText)>(GetMethodPointer("UnityEngine.TextMesh", "get_text", "UnityEngine.TextRenderingModule.dll"));
        Pointers::InAppBonusesController::IsInMatch = reinterpret_cast<decltype(Pointers::InAppBonusesController::IsInMatch)>(GetMappedPointer("inAppBonusesController", 0xc));

        Player::Cache();
        Pointers::AssetBundle::LoadFromFile = reinterpret_cast<decltype(Pointers::AssetBundle::LoadFromFile)>(GetMethodPointer("UnityEngine.AssetBundle", "LoadFromFile", "UnityEngine.AssetBundleModule.dll"));
    
        Pointers::AssetBundle::LoadAsset = reinterpret_cast<decltype(Pointers::AssetBundle::LoadAsset)>(GetMethodPointer("UnityEngine.AssetBundle", 0x8, "UnityEngine.AssetBundleModule.dll"));
        HookMethod("Player_move_c", ".ctor", PlayerHooks::PlayerMoveC_ctor_hk, (LPVOID*)&PlayerHooks::PlayerMoveC_ctor_o);
        HookMethod("Player_move_c", "OnDestroy", PlayerHooks::PlayerMoveC_OnDestroy_hk, (LPVOID*)&PlayerHooks::PlayerMoveC_OnDestroy_o);
        HookMethod("Player_move_c", "Update", PlayerHooks::PlayerMoveC_Update_hk, (LPVOID*)&PlayerHooks::PlayerMoveC_Update_o);
        HookMethod("AimCrosshairController", "LateUpdate", AimCrosshairController_Update_hk, (LPVOID*)&AimCrosshairController_Update_o);
        Pointers::Json::Encode = reinterpret_cast<IL2CPP::String * (*)(IL2CPP::Object*)>(GetMethodPointer("BestHTTP.JSON.Json", 2, "Assembly-CSharp.dll"));
        GetFullLocalProgress_ptr = reinterpret_cast<IL2CPP::Object * (*)()>(GetMappedPointer("SlotsController", static_cast<uint64_t>(0x5e)));
        HookMappedMethod("SlotsController", static_cast<uint64_t>(0x5d), ApplySlots_hk, (LPVOID*)&ApplySlots_o);
        Pointers::Websocket::ApplySlots = ApplySlots_o;
        HookMappedMethod("SlotsController", static_cast<uint64_t>(0x63), ResetSlots_hk, (LPVOID*)&ResetSlots_o);
        HookMappedMethod("ProfileClass", Indexes::GetID, GetID_hk, (LPVOID*)&GetID_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x57, PhotonHooks::CreateRoom_1_hk, (LPVOID*)&PhotonHooks::CreateRoom_1_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x58, PhotonHooks::CreateRoom_2_hk, (LPVOID*)&PhotonHooks::CreateRoom_2_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x59, PhotonHooks::CreateRoom_3_hk, (LPVOID*)&PhotonHooks::CreateRoom_3_o);
        //HookMappedMethod("PhotonNetworkPattern", 0x5A, PhotonHooks::JoinRoom_1_hk, (LPVOID*)&PhotonHooks::JoinRoom_1_o);
        //HookMappedMethod("PhotonNetworkPattern", 0x5B, PhotonHooks::JoinRoom_2_hk, (LPVOID*)&PhotonHooks::JoinRoom_2_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x5C, PhotonHooks::JoinOrCreateRoom_1_hk, (LPVOID*)&PhotonHooks::JoinOrCreateRoom_1_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x5D, PhotonHooks::JoinOrCreateRoom_2_hk, (LPVOID*)&PhotonHooks::JoinOrCreateRoom_2_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x5E, PhotonHooks::JoinRandomRoom_1_hk, (LPVOID*)&PhotonHooks::JoinRandomRoom_1_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x5F, PhotonHooks::JoinRandomRoom_2_hk, (LPVOID*)&PhotonHooks::JoinRandomRoom_2_o);
        //HookMappedMethod("PhotonNetworkPattern", 0x60, PhotonHooks::JoinRandomRoom_3_hk, (LPVOID*)&PhotonHooks::JoinRandomRoom_3_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x61, PhotonHooks::ReJoinRoom_hk, (LPVOID*)&PhotonHooks::ReJoinRoom_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x66, PhotonHooks::LeaveRoom_hk, (LPVOID*)&PhotonHooks::LeaveRoom_o);
        HookMethod("GameConnect", 0x48, GameConnectHooks::CreateSquadRoom_hk, (LPVOID*)&GameConnectHooks::CreateSquadRoom_o);
        HookMethod("NetworkStartTable", 0xba, Pointers::NetworkStartTableHooks::SetMySkin_hk, (LPVOID*)&Pointers::NetworkStartTableHooks::SetMySkin_o);
        HookMethod("NetworkStartTable", 0xbb, Pointers::NetworkStartTableHooks::SetMySkinFromName_hk, (LPVOID*)&Pointers::NetworkStartTableHooks::SetMySkinFromName_o);
        HookMethod("NetworkStartTable", 0xbc, Pointers::NetworkStartTableHooks::SetMySkinLocal_hk, (LPVOID*)&Pointers::NetworkStartTableHooks::SetMySkinLocal_o);
        HookMethod("NetworkStartTable", 0xbf, Pointers::NetworkStartTableHooks::SendMySkin_hk, (LPVOID*)&Pointers::NetworkStartTableHooks::SendMySkin_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x71, PhotonHooks::Instantiate_1_hk, (LPVOID*)&PhotonHooks::Instantiate_1_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x72, PhotonHooks::Instantiate_2_hk, (LPVOID*)&PhotonHooks::Instantiate_2_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x73, PhotonHooks::InstantiateSceneObject_hk, (LPVOID*)&PhotonHooks::InstantiateSceneObject_o);
       // HookMappedMethod("PhotonNetworkPattern", 0x6B, PhotonHooks::RaiseEvent_hk, (LPVOID*)&PhotonHooks::RaiseEvent_o);
        HookMethod("GameConnect", 0x46, GameConnectHooks::CreateGameRoom_Short_hk, (LPVOID*)&GameConnectHooks::CreateGameRoom_Short_o);
        HookMethod("GameConnect", 0x47, GameConnectHooks::CreateGameRoom_Long_hk, (LPVOID*)&GameConnectHooks::CreateGameRoom_Long_o);
        auto itemPriceClass = Cache::GetMappedClass("ItemPriceClass");
        if (itemPriceClass)
        {
            Pointers::ItemPrice::ctor_price_currency = reinterpret_cast<decltype(Pointers::ItemPrice::ctor_price_currency)>(itemPriceClass->GetMethod(0x0)->GetPointer());
        }
        HookMappedMethod("ItemPriceClass", 0x3, ItemPrice_get_Price_hk, (LPVOID*)&ItemPrice_get_Price_o);
        HookMappedMethod("OfferClass", 0x24, Offer_get_Price_hk, (LPVOID*)&Offer_get_Price_o);
        WeaponData::StartDownload();
        GiftingData::StartDownload();
        Pointers::AuthDC::GetInstance = reinterpret_cast<decltype(Pointers::AuthDC::GetInstance)>(GetMappedPointer("AuthDC", 0x19));
        Pointers::AuthDC::GetToken = reinterpret_cast<decltype(Pointers::AuthDC::GetToken)>(GetMappedPointer("AuthDC", 0x1C));

        // 3. Login Triggers
        Pointers::AuthDC::ForceDisconnect = reinterpret_cast<decltype(Pointers::AuthDC::ForceDisconnect)>(GetMappedPointer("AuthDC", 0x53));
        Pointers::AuthDC::ForceInit = reinterpret_cast<decltype(Pointers::AuthDC::ForceInit)>(GetMappedPointer("AuthDC", 0x13));
        HookMappedMethod("GiftingClass", 0x16, GiftingHooks::HK_0x16, (LPVOID*)&GiftingHooks::O_0x16);
        HookMappedMethod("GiftingClass", 0x0F, GiftingHooks::HK_0x0F, (LPVOID*)&GiftingHooks::O_0x0F);
        // 4. Hook
        HookMappedMethod("AuthDC", 0x64, GetTokenDictionary_hk, (LPVOID*)&GetTokenDictionary_o);
        
        ContentRegister::GetInstance = (decltype(ContentRegister::GetInstance))GetMappedPointer("ContentRegister", 0x47);
        ContentRegister::GetRegisterList = (decltype(ContentRegister::GetRegisterList))GetMappedPointer("ContentRegister", 0x54);
        ContentRegister::GetItemIndex = (decltype(ContentRegister::GetItemIndex))GetMappedPointer("ContentRegister", 0x4f);
        OfferItem::GetItemByString = (decltype(OfferItem::GetItemByString))GetMethodPointer("Rilisoft.OfferItem", 0x0);
        OfferItem::GetItemTyped = (decltype(OfferItem::GetItemTyped))GetMethodPointer("Rilisoft.OfferItem", 0x2);
        OfferItem::GetNameDefault = (decltype(OfferItem::GetNameDefault))GetMethodPointer("Rilisoft.OfferItem", 0x24);
        OfferItem::GetName = (decltype(OfferItem::GetName))GetMethodPointer("Rilisoft.OfferItem", 0x23);








        HookMethod("Org.BouncyCastle.Crypto.Tls.PixelCertificateVerifyer", "IsValid", IsValid_hk, (LPVOID*)&IsValid_o);
        HookMethod("PixelTime", "Update", PixelTime, (LPVOID*)&PixelTime_o);
    }
}

