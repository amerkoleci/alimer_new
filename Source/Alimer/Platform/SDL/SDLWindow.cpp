// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#include "SDLWindow.h"
#include "Alimer/Core/Log.h"
#include <SDL3/SDL.h>

using namespace Alimer;

SDLWindow::SDLWindow(SDL_Window* window)
    : _window(window)
{
    _id = SDL_GetWindowID(_window);
}

SDLWindow::~SDLWindow()
{
    if (_window)
    {
        SDL_DestroyWindow(_window);
        _window = nullptr;
    }
}
