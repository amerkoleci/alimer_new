// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#pragma once

#include "Alimer/Platform/PlatformTypes.h"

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

        virtual bool Initialize(const String& name) = 0;
        virtual void RunMainLoop() = 0;
        virtual void RequestExit();

        /// Get platform capabilities.
        [[nodiscard]] virtual PlatformCapabilities GetCapabilities() const noexcept = 0;

        [[nodiscard]] virtual std::unique_ptr<Window> CreateWindow(const WindowDesc& desc) = 0;

    protected:
        Platform() = default;

        bool _exitRequested{ false };
    };
}
