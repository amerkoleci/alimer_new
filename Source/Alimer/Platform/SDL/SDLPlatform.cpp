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


    constexpr KeyCode FromSDLKeyboardKey(SDL_Scancode code)
    {
        switch (code)
        {
            case SDL_SCANCODE_KP_BACKSPACE: return KeyCode::Backspace;
            case SDL_SCANCODE_KP_TAB:       return KeyCode::Tab;
            case SDL_SCANCODE_KP_CLEAR:     return KeyCode::Clear;
            case SDL_SCANCODE_RETURN:       return KeyCode::Return;
            case SDL_SCANCODE_PAUSE:        return KeyCode::Pause;
            case SDL_SCANCODE_CAPSLOCK:     return KeyCode::CapsLock;
            case SDL_SCANCODE_LANG3:        return KeyCode::Kana;
                //ImeOn = 0x16,
                //Kanji = 0x19,
                //ImeOff = 0x1a,
            case SDL_SCANCODE_ESCAPE:       return KeyCode::Escape;
                //ImeConvert = 0x1c,
                //ImeNoConvert = 0x1d,

            case SDL_SCANCODE_SPACE:        return KeyCode::Space;
            case SDL_SCANCODE_PAGEUP:       return KeyCode::PageUp;
            case SDL_SCANCODE_PAGEDOWN:     return KeyCode::PageDown;
            case SDL_SCANCODE_END:          return KeyCode::End;
            case SDL_SCANCODE_HOME:         return KeyCode::Home;
            case SDL_SCANCODE_LEFT:         return KeyCode::Left;
            case SDL_SCANCODE_UP:           return KeyCode::Up;
            case SDL_SCANCODE_RIGHT:        return KeyCode::Right;
            case SDL_SCANCODE_DOWN:         return KeyCode::Down;
            case SDL_SCANCODE_SELECT:       return KeyCode::Select;
                //case SDL_SCANCODE_PRINTSCREEN:  return KeyCode::Print;
            case SDL_SCANCODE_EXECUTE:      return KeyCode::Execute;
            case SDL_SCANCODE_PRINTSCREEN:  return KeyCode::PrintScreen;
            case SDL_SCANCODE_INSERT:       return KeyCode::Insert;
            case SDL_SCANCODE_DELETE:       return KeyCode::Delete;
            case SDL_SCANCODE_HELP:         return KeyCode::Help;

            case SDL_SCANCODE_1:            return KeyCode::D1;
            case SDL_SCANCODE_2:            return KeyCode::D2;
            case SDL_SCANCODE_3:            return KeyCode::D3;
            case SDL_SCANCODE_4:            return KeyCode::D4;
            case SDL_SCANCODE_5:            return KeyCode::D5;
            case SDL_SCANCODE_6:            return KeyCode::D6;
            case SDL_SCANCODE_7:            return KeyCode::D7;
            case SDL_SCANCODE_8:            return KeyCode::D8;
            case SDL_SCANCODE_9:            return KeyCode::D9;
            case SDL_SCANCODE_0:            return KeyCode::D0;

            case SDL_SCANCODE_A:            return KeyCode::A;
            case SDL_SCANCODE_B:            return KeyCode::B;
            case SDL_SCANCODE_C:            return KeyCode::C;
            case SDL_SCANCODE_D:            return KeyCode::D;
            case SDL_SCANCODE_E:            return KeyCode::E;
            case SDL_SCANCODE_F:            return KeyCode::F;
            case SDL_SCANCODE_G:            return KeyCode::G;
            case SDL_SCANCODE_H:            return KeyCode::H;
            case SDL_SCANCODE_I:            return KeyCode::I;
            case SDL_SCANCODE_J:            return KeyCode::J;
            case SDL_SCANCODE_K:            return KeyCode::K;
            case SDL_SCANCODE_L:            return KeyCode::L;
            case SDL_SCANCODE_M:            return KeyCode::M;
            case SDL_SCANCODE_N:            return KeyCode::N;
            case SDL_SCANCODE_O:            return KeyCode::O;
            case SDL_SCANCODE_P:            return KeyCode::P;
            case SDL_SCANCODE_Q:            return KeyCode::Q;
            case SDL_SCANCODE_R:            return KeyCode::R;
            case SDL_SCANCODE_S:            return KeyCode::S;
            case SDL_SCANCODE_T:            return KeyCode::T;
            case SDL_SCANCODE_U:            return KeyCode::U;
            case SDL_SCANCODE_V:            return KeyCode::V;
            case SDL_SCANCODE_W:            return KeyCode::W;
            case SDL_SCANCODE_X:            return KeyCode::X;
            case SDL_SCANCODE_Y:            return KeyCode::Y;
            case SDL_SCANCODE_Z:            return KeyCode::Z;

            case SDL_SCANCODE_LGUI:         return KeyCode::LeftSuper;
            case SDL_SCANCODE_RGUI:         return KeyCode::RightSuper;
            case SDL_SCANCODE_APPLICATION:  return KeyCode::Apps;
            case SDL_SCANCODE_SLEEP:        return KeyCode::Sleep;

            case SDL_SCANCODE_KP_0:         return KeyCode::Numpad0;
            case SDL_SCANCODE_KP_1:         return KeyCode::Numpad1;
            case SDL_SCANCODE_KP_2:         return KeyCode::Numpad2;
            case SDL_SCANCODE_KP_3:         return KeyCode::Numpad3;
            case SDL_SCANCODE_KP_4:         return KeyCode::Numpad4;
            case SDL_SCANCODE_KP_5:         return KeyCode::Numpad5;
            case SDL_SCANCODE_KP_6:         return KeyCode::Numpad6;
            case SDL_SCANCODE_KP_7:         return KeyCode::Numpad7;
            case SDL_SCANCODE_KP_8:         return KeyCode::Numpad8;
            case SDL_SCANCODE_KP_9:         return KeyCode::Numpad9;
            case SDL_SCANCODE_KP_MULTIPLY:  return KeyCode::Multiply;
            case SDL_SCANCODE_KP_PLUS:      return KeyCode::Add;
            case SDL_SCANCODE_SEPARATOR:    return KeyCode::Separator;
            case SDL_SCANCODE_KP_MINUS:     return KeyCode::Subtract;
            case SDL_SCANCODE_KP_PERIOD:    return KeyCode::Decimal;
            case SDL_SCANCODE_KP_DIVIDE:    return KeyCode::Divide;
                //case SDL_SCANCODE_KP_ENTER:   return KeyCode::Divide;

            case SDL_SCANCODE_F1:           return KeyCode::F1;
            case SDL_SCANCODE_F2:           return KeyCode::F2;
            case SDL_SCANCODE_F3:           return KeyCode::F3;
            case SDL_SCANCODE_F4:           return KeyCode::F4;
            case SDL_SCANCODE_F5:           return KeyCode::F5;
            case SDL_SCANCODE_F6:           return KeyCode::F6;
            case SDL_SCANCODE_F7:           return KeyCode::F7;
            case SDL_SCANCODE_F8:           return KeyCode::F8;
            case SDL_SCANCODE_F9:           return KeyCode::F9;
            case SDL_SCANCODE_F10:          return KeyCode::F10;
            case SDL_SCANCODE_F11:          return KeyCode::F11;
            case SDL_SCANCODE_F12:          return KeyCode::F12;
            case SDL_SCANCODE_F13:          return KeyCode::F13;
            case SDL_SCANCODE_F14:          return KeyCode::F14;
            case SDL_SCANCODE_F15:          return KeyCode::F15;
            case SDL_SCANCODE_F16:          return KeyCode::F16;
            case SDL_SCANCODE_F17:          return KeyCode::F17;
            case SDL_SCANCODE_F18:          return KeyCode::F18;
            case SDL_SCANCODE_F19:          return KeyCode::F19;
            case SDL_SCANCODE_F20:          return KeyCode::F20;
            case SDL_SCANCODE_F21:          return KeyCode::F21;
            case SDL_SCANCODE_F22:          return KeyCode::F22;
            case SDL_SCANCODE_F23:          return KeyCode::F23;
            case SDL_SCANCODE_F24:          return KeyCode::F24;

            case SDL_SCANCODE_NUMLOCKCLEAR: return KeyCode::NumLock;
            case SDL_SCANCODE_SCROLLLOCK:   return KeyCode::ScrollLock;

            case SDL_SCANCODE_LSHIFT:       return KeyCode::LeftShift;
            case SDL_SCANCODE_RSHIFT:       return KeyCode::RightShift;
            case SDL_SCANCODE_LCTRL:        return KeyCode::LeftControl;
            case SDL_SCANCODE_RCTRL:        return KeyCode::RightControl;
            case SDL_SCANCODE_LALT:         return KeyCode::LeftAlt;
            case SDL_SCANCODE_RALT:         return KeyCode::RightAlt;

            default:
                return KeyCode::None;
        }
    }

    constexpr KeyModifiers FromSDLKeyModifiers(Uint16 mod)
    {
        KeyModifiers result = KeyModifiers::None;
        if ((mod & SDL_KMOD_ALT) != 0)
            result |= KeyModifiers::Alt;
        if ((mod & SDL_KMOD_CTRL) != 0)
            result |= KeyModifiers::Control;
        if ((mod & SDL_KMOD_SHIFT) != 0)
            result |= KeyModifiers::Shift;
        if ((mod & SDL_KMOD_GUI) != 0)
            result |= KeyModifiers::Super;

        return result;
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

            case SDL_EVENT_TERMINATING:
            case SDL_EVENT_LOW_MEMORY:
            case SDL_EVENT_WILL_ENTER_BACKGROUND:
            case SDL_EVENT_DID_ENTER_BACKGROUND:
            case SDL_EVENT_WILL_ENTER_FOREGROUND:
            case SDL_EVENT_DID_ENTER_FOREGROUND:
            case SDL_EVENT_LOCALE_CHANGED:
            case SDL_EVENT_SYSTEM_THEME_CHANGED:
                break;

            case SDL_EVENT_KEY_DOWN:
                evt.type = PlatformEventType::KeyDown;
                evt.key.windowId = sdlEvent.key.windowID;
                evt.key.code = FromSDLKeyboardKey(sdlEvent.key.scancode);
                evt.key.modifiers = FromSDLKeyModifiers(sdlEvent.key.mod);
                break;
            case SDL_EVENT_KEY_UP:
                evt.type = PlatformEventType::KeyUp;
                evt.key.windowId = sdlEvent.key.windowID;
                evt.key.code = FromSDLKeyboardKey(sdlEvent.key.scancode);
                evt.key.modifiers = FromSDLKeyModifiers(sdlEvent.key.mod);
                break;

            default:
                if (sdlEvent.type >= SDL_EVENT_WINDOW_FIRST && sdlEvent.type <= SDL_EVENT_WINDOW_LAST)
                {
                    evt.type = PlatformEventType::Window;
                    evt.window.windowId = sdlEvent.window.windowID;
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

    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0"); // Disable touch events generating synthetic mouse events on desktop platforms
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0"); // Disable mouse events generating synthetic touch events on mobile platforms
    SDL_SetHint(SDL_HINT_PEN_TOUCH_EVENTS, "0"); // Disable pen events generating synthetic touch events
    SDL_SetHint(SDL_HINT_PEN_MOUSE_EVENTS, "0"); // Disable pen events generating synthetic mouse events
    SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "composition"); // Use composition UI for IME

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

    const int width = static_cast<int>(settings.width);
    const int height = static_cast<int>(settings.height);

    SDL_Window* window = SDL_CreateWindow(
        settings.title.empty() ? "Alimer" : settings.title.data(),
        width,
        height,
        windowFlags
    );
    if (window == nullptr)
    {
        LOGE("Alimer: SDL_CreateWindow Failed: {}", SDL_GetError());
        return nullptr;
    }

    if (!fullscreen)
    {
        SDL_SetWindowPosition(window,
            settings.x == kWindowPositionCentered ? SDL_WINDOWPOS_CENTERED : settings.x,
            settings.y == kWindowPositionCentered ? SDL_WINDOWPOS_CENTERED : settings.y
        );
    }
    else if (CheckBitsAny(settings.flags, WindowFlags::ExclusiveFullscreen))
    {
        SDL_DisplayMode mode;
        if (SDL_GetClosestFullscreenDisplayMode(SDL_GetPrimaryDisplay(), width, height, 0.0f, true, &mode))
        {
            SDL_SetWindowFullscreenMode(window, &mode);
        }
        else
        {
            LOGW("SDL: no fullscreen mode near {}x{}; the desktop's is used", width, height);
        }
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
