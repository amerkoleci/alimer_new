// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#include "SDLPlatform.h"
#include "SDLWindow.h"
#include "Alimer/Core/Log.h"
#include <SDL3/SDL.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>

using namespace Alimer;

namespace
{
    static void AlimerLog_SDL(void* /*userdata*/, int /*category*/, SDL_LogPriority priority, const char* message)
    {
        switch (priority)
        {
            case SDL_LOG_PRIORITY_VERBOSE:
                Log::Trace(message);
                break;
            case SDL_LOG_PRIORITY_DEBUG:
                Log::Debug(message);
                break;
            case SDL_LOG_PRIORITY_INFO:
                Log::Info(message);
                break;
            case SDL_LOG_PRIORITY_WARN:
                Log::Warn(message);
                break;
            case SDL_LOG_PRIORITY_ERROR:
                Log::Error(message);
                break;
            case SDL_LOG_PRIORITY_CRITICAL:
                Log::Critical(message);
                break;
            default:
                break;
        }
    }

    inline WindowEventType ToWindowEventType(Uint32 value)
    {
        switch (value)
        {
            case SDL_EVENT_WINDOW_SHOWN:
                return WindowEventType::Shown;
            case SDL_EVENT_WINDOW_HIDDEN:
                return WindowEventType::Hidden;
            case SDL_EVENT_WINDOW_EXPOSED:
                return WindowEventType::Exposed;
            case SDL_EVENT_WINDOW_MOVED:
                return WindowEventType::Moved;
            case SDL_EVENT_WINDOW_RESIZED:
                return WindowEventType::Resized;
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                return WindowEventType::PixelSizeChanged;
            case SDL_EVENT_WINDOW_MAXIMIZED:
                return WindowEventType::Maximized;
            case SDL_EVENT_WINDOW_MINIMIZED:
                return WindowEventType::Minimized;
            case SDL_EVENT_WINDOW_RESTORED:
                return WindowEventType::Restored;
            case SDL_EVENT_WINDOW_MOUSE_ENTER:
                return WindowEventType::MouseEnter;
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
                return WindowEventType::MouseLeave;
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                return WindowEventType::FocusGained;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                return WindowEventType::FocusLost;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                return WindowEventType::CloseRequested;
        }

        return WindowEventType::None;
    }

    inline PlatformEvent ToPlatformEvent(const SDL_Event& sdlEvent) 
    {
        PlatformEvent evt{};
        switch (sdlEvent.type)
        {
            case SDL_EVENT_QUIT:
                evt.type = PlatformEventType::Quit;
                break;
            default:
                if (sdlEvent.type >= SDL_EVENT_WINDOW_FIRST && sdlEvent.type <= SDL_EVENT_WINDOW_LAST)
                {
                    evt.type = PlatformEventType::Window;
                    evt.window.window_id = sdlEvent.window.windowID;
                    evt.window.type = ToWindowEventType(sdlEvent.type);
                    evt.window.data1 = sdlEvent.window.data1;
                    evt.window.data2 = sdlEvent.window.data2;
                }
                else
                {
                    evt.type = PlatformEventType::None;
                }
        }

        return evt;
    }
}

SDLPlatform::SDLPlatform()
{
    SDL_SetMainReady();
#if defined(_DEBUG)
    SDL_SetLogPriority(SDL_LOG_CATEGORY_ERROR, SDL_LOG_PRIORITY_DEBUG);
#endif
    SDL_SetLogOutputFunction(AlimerLog_SDL, nullptr);
}

SDLPlatform::~SDLPlatform()
{
    if (!_initialized)
        return;

    SDL_RemoveEventWatch(&SDLPlatform::OnWatchedEvent, this);
    SDL_Quit();
    _initialized = false;
}

bool SDLPlatform::Initialize(StringView name)
{
    if (!name.empty())
    {
        SDL_SetHint(SDL_HINT_APP_NAME, name.data());
    }

    // Init SDL
    const Uint32 initFlags = SDL_INIT_VIDEO | SDL_INIT_GAMEPAD;
    if (!SDL_Init(initFlags))
    {
        LOGE("Alimer: SDL_Init Failed: {}", SDL_GetError());
        return false;
    }
    SDL_AddEventWatch(&SDLPlatform::OnWatchedEvent, this);

    const int version = SDL_GetVersion();
    [[ maybe_unused ]] const char* revision = SDL_GetRevision();
    LOGI("SDL Initialized: v{}.{}.{}",
        SDL_VERSIONNUM_MAJOR(version),
        SDL_VERSIONNUM_MINOR(version),
        SDL_VERSIONNUM_MICRO(version)
    );

    const char* driver = SDL_GetCurrentVideoDriver();
    const bool wayland = driver != nullptr && SDL_strcmp(driver, "wayland") == 0;
    const bool android = driver != nullptr && SDL_strcmp(driver, "android") == 0;

    bool multipleWindows = !android; // CreateWindow opens windows beside the main one
    bool placesWindows = !wayland && !android;   // SetPosition and X/Y hold, and the global pointer is real
    if (multipleWindows)
    {
        _capabilities |= PlatformCapabilities::MultipleWindows;
    }

    if (placesWindows)
    {
        _capabilities |= PlatformCapabilities::WindowPositioning;
    }

    _initialized = true;
    return true;
}

bool SDLPlatform::PoolEvent(PlatformEvent& evt) noexcept
{
    // Pump events first
    SDL_Event sdlEvent{};
    while (SDL_PollEvent(&sdlEvent) != 0)
    {
        PlatformEvent evt = ToPlatformEvent(sdlEvent);
        PushEvent(std::move(evt));
    }

    return PopEvent(evt);
}

std::unique_ptr<Window> SDLPlatform::CreateWindow(const WindowSettings& settings)
{
    bool fullscreen = CheckBitsAny(settings.flags, WindowFlags::Fullscreen) || CheckBitsAny(settings.flags, WindowFlags::ExclusiveFullscreen);

    SDL_WindowFlags windowFlags = SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN;

    if (fullscreen)
    {
        windowFlags |= SDL_WINDOW_FULLSCREEN;
    }
    else
    {
        if (CheckBitsAny(settings.flags, WindowFlags::Borderless))
            windowFlags |= SDL_WINDOW_BORDERLESS;

        if (CheckBitsAny(settings.flags, WindowFlags::Resizable))
            windowFlags |= SDL_WINDOW_RESIZABLE;

        if (CheckBitsAny(settings.flags, WindowFlags::Maximized))
            windowFlags |= SDL_WINDOW_MAXIMIZED;

        if (CheckBitsAny(settings.flags, WindowFlags::AlwaysOnTop))
            windowFlags |= SDL_WINDOW_ALWAYS_ON_TOP;

        if (CheckBitsAny(settings.flags, WindowFlags::Transparent))
            windowFlags |= SDL_WINDOW_TRANSPARENT;
    }

    SDL_Window* window = SDL_CreateWindow(
        settings.title.empty() ? "Alimer" : settings.title.data(),
        static_cast<int>(settings.width),
        static_cast<int>(settings.height),
        windowFlags
    );
    if (window == nullptr)
    {
        LOGE("Alimer: SDL_CreateWindow Failed: {}", SDL_GetError());
        return nullptr;
    }

    return std::make_unique<SDLWindow>(window);
}

bool SDLPlatform::OpenUrl(StringView url) noexcept
{
    return SDL_OpenURL(url.data());
}

bool SDLPlatform::OnWatchedEvent(void* userdata, SDL_Event* event)
{
    SDLPlatform& platform = *static_cast<SDLPlatform*>(userdata);
    return true;
}

Platform* Platform::CreateDefault()
{
    return new SDLPlatform();
}
