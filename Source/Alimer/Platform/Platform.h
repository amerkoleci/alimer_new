// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#pragma once

#include "Alimer/Platform/PlatformTypes.h"
#include <deque>

namespace Alimer
{
    class Window;

    class ALIMER_API Platform
    {
    public:
        /// Destructor.
        virtual ~Platform() = default;

        ALIMER_DISABLE_COPY_MOVE(Platform);

        /// Create default platform for the current OS.
        [[nodiscard]] static Platform* CreateDefault();

        virtual bool Initialize(StringView name) = 0;
        virtual bool PoolEvent(PlatformEvent& evt) noexcept = 0;
        virtual void RequestExit();

        /// Get platform capabilities.
        [[nodiscard]] virtual PlatformCapabilities GetCapabilities() const noexcept = 0;

        [[nodiscard]] virtual std::unique_ptr<Window> CreateWindow(const WindowSettings& settings) = 0;

        virtual bool OpenUrl(StringView url) noexcept = 0;

    protected:
        Platform() = default;

        void PushEvent(const PlatformEvent& evt);
        void PushEvent(PlatformEvent&& evt);
        bool PopEvent(PlatformEvent& evt) noexcept;

        bool _exitRequested{ false };
        std::deque<PlatformEvent> _eventQueue;
    };
}
