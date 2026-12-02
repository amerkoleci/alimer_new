// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#pragma once

#include "Alimer/Platform/PlatformTypes.h"

namespace Alimer
{
    class ALIMER_API Window
    {
    public:
        /// Destructor.
        virtual ~Window() = default;

        ALIMER_DISABLE_COPY_MOVE(Window);

        /// Unique window id
        [[nodiscard]] virtual uint32_t GetId() const noexcept = 0;

    protected:
        Window() = default;
    };
}
