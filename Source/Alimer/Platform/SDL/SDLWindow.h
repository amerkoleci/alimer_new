// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#pragma once

#include "Alimer/Platform/Window.h"
struct SDL_Window;

namespace Alimer
{
    class ALIMER_API SDLWindow : public Window
    {
    public:
        SDLWindow(SDL_Window* window);
        ~SDLWindow() override;

        uint32_t GetId() const noexcept override { return _id; }

    private:
        SDL_Window* _window;
        uint32_t _id;
    };
}
