// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#pragma once

#include "Alimer/Core/Base.h"

namespace Alimer
{
    /* Forward declarations */
    class Window;
    class Platform;

    enum class PlatformCapabilities : uint32_t
    {
        None = 0,
        /// Windows can be created 
        Windowing = 1 << 0,
        /// Multiple windows can be created
        MultipleWindows = 1 << 1,
        /// Windows position can be read and set in desktop coordinates.
        WindowPositioning = 1 << 2,
    };
    ALIMER_ENUM_CLASS_FLAG_OPERATORS(PlatformCapabilities);

    enum class WindowFlags : uint32_t
    {
        None = 0,
        Fullscreen = 1 << 0,
        ExclusiveFullscreen = 1 << 1,
        Borderless = 1 << 2,
        Resizable = 1 << 3,
        Maximized = 1 << 4,
        AlwaysOnTop = 1 << 5,
        Transparent = 1 << 6,
    };
    ALIMER_ENUM_CLASS_FLAG_OPERATORS(WindowFlags);

    constexpr static const int32 WindowPositionCentered = Limits<int32>::Max;

    struct ALIMER_API WindowSettings final
    {
        StringView title = "Alimer";
        int32 x = WindowPositionCentered;
        int32 y = WindowPositionCentered;
        int32 width = 1280;
        int32 height = 720;
        WindowFlags flags = WindowFlags::Resizable;
    };

    enum class WindowEventType : uint8
    {
        None = 0,
        Shown,
        Hidden,
        Exposed,
        Moved,
        Resized,
        PixelSizeChanged,
        Minimized,
        Maximized,
        Restored,
        MouseEnter,
        MouseLeave,
        FocusGained,
        FocusLost,
        CloseRequested,
    };

    enum class PlatformEventType : uint8
    {
        None,
        Quit,
        // Window events (see WindowEvent and WindowEventType)
        Window,
    };

    struct ALIMER_API WindowEvent
    {
        WindowEventType type{};
        uint32 window_id{};
        int32 data1{};
        int32 data2{};
    };

    struct ALIMER_API PlatformEvent final
    {
        PlatformEventType type = PlatformEventType::None;
        union
        {
            WindowEvent window;
        };
    };
}
