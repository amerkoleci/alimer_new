// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#include "Alimer/Platform/Platform.h"

using namespace Alimer;

void Platform::RequestExit()
{
    _exitRequested = true;
}

void Platform::PushEvent(const PlatformEvent& evt)
{
    _eventQueue.emplace_back(evt);
}

void Platform::PushEvent(PlatformEvent&& evt)
{
    _eventQueue.emplace_back(std::move(evt));
}

bool Platform::PopEvent(PlatformEvent& evt) noexcept
{
    // Pop the first event of the queue, if it is not empty
    if (_eventQueue.empty())
        return false;

    evt = std::move(_eventQueue.front());
    _eventQueue.pop_front();
    return true;
}
