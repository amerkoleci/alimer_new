// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#include "Alimer/Core/Assert.h"
#include "Alimer/Core/Log.h"
#include "Alimer/Core/JobSystem.h"
#include "Alimer/Application.h"
#include "Alimer/Platform/Platform.h"
#include "Alimer/Platform/Window.h"
#include <thread>

using namespace Alimer;

std::thread::id mainThreadId = std::this_thread::get_id();
Application* Application::s_Instance = nullptr;

Application& Application::Get()
{
    return *s_Instance;
}

bool Application::IsMainThread()
{
    return std::this_thread::get_id() == mainThreadId;
}

Application::Application(Platform* platform)
    : _platform(platform ? platform : Platform::CreateDefault())
{
    ALIMER_ASSERT_MSG(s_Instance == nullptr, "Cannot create more than one Application");
    Log::Init();
    JobSystem::Initialize();
    mainThreadId = std::this_thread::get_id();

    s_Instance = this;
}

Application::~Application()
{
    Log::Shutdown();
    JobSystem::Shutdown();
    _mainWindow.reset();
    SafeDelete(_platform);
    s_Instance = nullptr;
}

void Application::Run()
{
    ALIMER_ASSERT_MSG(!_running, "The Application is already running");
    ALIMER_ASSERT_MSG(!_exiting, "The Application is already exiting");
    mainThreadId = std::this_thread::get_id();

    // Allow config override.
    Setup();

    // Init platform first
    if (!_platform->Initialize(_options.name))
    {
        LOGF("Failed to initialize platform");
        return;
    }

    _mainWindow = _platform->CreateWindow(_options.mainWindowSettings);
    _mainWindow->Show();
    _running = true;
    while (_running)
    {
        PlatformEvent evt{};

        if (_platform->PoolEvent(evt))
        {
            // Process event
            switch (evt.type)
            {
                case PlatformEventType::Quit:
                    _running = false;
                    break;
                case PlatformEventType::KeyDown:
                    if (evt.key.code == KeyCode::Escape)
                    {
                        _running = false;
                    }
                    break;
            }
        }

        if (!_running)
            break;

        // Tick one frame
        Tick();
    }
}

void Application::Tick()
{
    // Implement tick logic here
}

void Application::RequestExit()
{
    if (_running && !_exiting)
    {
        _platform->RequestExit();
        _exiting = true;
    }
}

Application& Alimer::GetApplication()
{
    return Application::Get();
}
