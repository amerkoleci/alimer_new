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

bool SDLPlatform::Initialize(const String& name)
{
    if (!name.empty())
    {
        SDL_SetHint(SDL_HINT_APP_NAME, name.c_str());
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

void SDLPlatform::RunMainLoop()
{
    _exitRequested = false;
    while (!_exitRequested)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            switch (event.type)
            {
                case SDL_EVENT_QUIT:
                    _exitRequested = true;
                    break;
                case SDL_EVENT_TERMINATING:
                    //ev.type = events::app_terminating;
                    break;
                case SDL_EVENT_LOW_MEMORY:
                    //ev.type = events::app_low_memory;
                    break;
                case SDL_EVENT_WILL_ENTER_BACKGROUND:
                    //ev.type = events::app_will_enter_background;
                    break;
                case SDL_EVENT_DID_ENTER_BACKGROUND:
                    //ev.type = events::app_did_enter_background;
                    break;
                case SDL_EVENT_WILL_ENTER_FOREGROUND:
                    //ev.type = events::app_will_enter_foreground;
                    break;
                case SDL_EVENT_DID_ENTER_FOREGROUND:
                    //ev.type = events::app_did_enter_foreground;
                    break;
                case SDL_EVENT_DISPLAY_ORIENTATION:
                    //ev.type = events::display_orientation;
                    break;
                case SDL_EVENT_DISPLAY_ADDED:
                    //ev.type = events::display_connected;
                    break;
                case SDL_EVENT_DISPLAY_REMOVED:
                    //ev.type = events::display_disconnected;
                    break;
                case SDL_EVENT_DISPLAY_MOVED:
                    //ev.type = events::display_moved;
                    break;
                case SDL_EVENT_DISPLAY_CONTENT_SCALE_CHANGED:
                    //ev.type = events::display_content_scale_changed;
                    break;
                case SDL_EVENT_KEY_DOWN:
                case SDL_EVENT_KEY_UP:
#if defined(_DEBUG)
                    if (event.key.scancode == SDL_SCANCODE_ESCAPE)
                    {
                        _exitRequested = true;
                    }
#endif
                    break;
                case SDL_EVENT_TEXT_INPUT:
                    //ev.type = events::text_input;
                    //ev.text.window_id = e.text.windowID;
                    //ev.text.text = e.text.text;
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    break;

                case SDL_EVENT_MOUSE_WHEEL:
                    break;
                case SDL_EVENT_FINGER_DOWN:
                    //ev.type = events::finger_down;
                    break;
                case SDL_EVENT_FINGER_UP:
                    //ev.type = events::finger_up;
                    break;
                case SDL_EVENT_FINGER_MOTION:
                    //ev.type = events::finger_motion;
                    break;
                case SDL_EVENT_CLIPBOARD_UPDATE:
                    //ev.type = events::clipboard_update;
                    break;
                case SDL_EVENT_DROP_FILE:
                    //ev.type = events::drop_file;
                    //ev.drop.window_id = e.drop.windowID;
                    //if (e.drop.file != nullptr)
                    //{
                    //    ev.drop.file = e.drop.file;
                    //    SDL_free(e.drop.file);
                    //}
                    break;
                default:
                    if (event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST)
                    {
#if TODO
                        // Window events.
                        if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
                            event.window.windowID == _mainWindow->GetId())
                        {
                            _exitRequested = true;
                        }
                        else
                        {
                            if (event.type == SDL_EVENT_WINDOW_RESIZED)
                            {
                                //mainWindow->OnResized(event.window.data1, event.window.data2);
                                _mainWindow->OnResized();
                            }
                        }
#endif // TODO

                    }
                    break;
            }
        }

        if (_exitRequested)
        {
            break;
        }

        // Tick one frame
        //Tick();
    }
}

std::unique_ptr<Window> SDLPlatform::CreateWindow(const WindowDesc& desc)
{
    bool fullscreen = CheckBitsAny(desc.flags, WindowFlags::Fullscreen) || CheckBitsAny(desc.flags, WindowFlags::ExclusiveFullscreen);

    SDL_WindowFlags windowFlags = SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN;

    if (fullscreen)
    {
        windowFlags |= SDL_WINDOW_FULLSCREEN;
    }
    else
    {
        if (CheckBitsAny(desc.flags, WindowFlags::Borderless))
            windowFlags |= SDL_WINDOW_BORDERLESS;

        if (CheckBitsAny(desc.flags, WindowFlags::Resizable))
            windowFlags |= SDL_WINDOW_RESIZABLE;

        if (CheckBitsAny(desc.flags, WindowFlags::Maximized))
            windowFlags |= SDL_WINDOW_MAXIMIZED;

        if (CheckBitsAny(desc.flags, WindowFlags::AlwaysOnTop))
            windowFlags |= SDL_WINDOW_ALWAYS_ON_TOP;

        if (CheckBitsAny(desc.flags, WindowFlags::Transparent))
            windowFlags |= SDL_WINDOW_TRANSPARENT;
    }

    SDL_Window* window = SDL_CreateWindow(desc.title.c_str(),
        static_cast<int>(desc.width),
        static_cast<int>(desc.height),
        windowFlags
    );
    if (window == nullptr)
    {
        //throw std::runtime_error(fmt::format("Alimer: SDL_CreateWindow Failed: {}", SDL_GetError()));
        return nullptr;
    }

    return std::make_unique<SDLWindow>(window);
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
