#include "WindowsInputManager.h"

HHOOK WindowsInputManager::hookHandle = nullptr;

WindowsInputManager::WindowsInputManager(QObject* parent)
    : QObject(parent)
{
}

WindowsInputManager::~WindowsInputManager()
{
    stopMonitoring();
}

bool WindowsInputManager::startMonitoring()
{
    hookHandle = SetWindowsHookExW(
        WH_KEYBOARD_LL,
        keyboardHook,
        GetModuleHandleW(nullptr),
        0
    );

    return hookHandle != nullptr;
}

void WindowsInputManager::stopMonitoring()
{
    if (hookHandle)
    {
        UnhookWindowsHookEx(hookHandle);
        hookHandle = nullptr;
    }
}

LRESULT CALLBACK WindowsInputManager::keyboardHook(
    int nCode,
    WPARAM wParam,
    LPARAM lParam)
{
    return CallNextHookEx(
        hookHandle,
        nCode,
        wParam,
        lParam
    );
}