#pragma once

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <winreg.h> // Needed for registry functions

// The registry path where the keybind will be stored.
inline const wchar_t* KEYBIND_REG_PATH = L"Software\\Void Team\\Nova\\Defaults";
inline const wchar_t* KEYBIND_VALUE_NAME = L"MenuKeybindVKey";

namespace Utils
{
    // Internal state to track which keys were pressed in the previous frame.
    // This is necessary to detect a key press event only once.
    inline bool g_keyStates[256] = { false };

    // Checks if a key was just pressed (a down-stroke), preventing repeated triggers when held.
    inline bool keyPressed(int vKey)
    {
        // Check if the key is currently being held down.
        if (GetAsyncKeyState(vKey) & 0x8000)
        {
            // If the key was not held down in the previous check, it means it was just pressed.
            if (!g_keyStates[vKey])
            {
                // Update the state to "held down" and return true for a single press event.
                g_keyStates[vKey] = true;
                return true;
            }
        }
        else
        {
            // The key is not being held down, so reset its state for the next press.
            g_keyStates[vKey] = false;
        }

        // The key is either still being held from a previous press or is not pressed at all.
        return false;
    }

    // Checks if the game window is currently in the foreground
    inline bool isGameWindowActive(HWND hwndGame)
    {
        HWND hwndForeground = GetForegroundWindow();

        if (hwndForeground != hwndGame)
            return false;

        if (IsIconic(hwndGame))
            return false;

        return true;
    }

    // Loads the menu open key from the registry.
    // It caches the key after the first load for performance.
    inline int getOpenMenuKey()
    {
        static int menuKey = 0; // Use 0 as a sentinel for "not loaded yet"

        if (menuKey == 0)
        {
            // Set default key first
            menuKey = VK_RCONTROL;

            HKEY hKey;
            if (RegOpenKeyExW(HKEY_CURRENT_USER, KEYBIND_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS)
            {
                DWORD dwKey = 0;
                DWORD dwSize = sizeof(dwKey);
                if (RegQueryValueExW(hKey, KEYBIND_VALUE_NAME, nullptr, nullptr, (LPBYTE)&dwKey, &dwSize) == ERROR_SUCCESS)
                {
                    // If successful, update the key. If not, the default remains.
                    menuKey = dwKey;
                }
                RegCloseKey(hKey);
            }
        }
        return menuKey;
    }
}