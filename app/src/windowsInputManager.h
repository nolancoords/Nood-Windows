#pragma once

#ifdef Q_OS_WIN

#include <windows.h>
#include <QObject>

class WindowsInputManager : public QObject
{
    Q_OBJECT

public:
    explicit WindowsInputManager(QObject* parent = nullptr);
    ~WindowsInputManager();

    bool startMonitoring();
    void stopMonitoring();

private:
    static LRESULT CALLBACK keyboardHook(
        int nCode,
        WPARAM wParam,
        LPARAM lParam
    );

    static HHOOK hookHandle;
};

#endif