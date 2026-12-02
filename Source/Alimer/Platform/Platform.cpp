// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#include "Alimer/Platform/Platform.h"

using namespace Alimer;

void Platform::RequestExit()
{
    _exitRequested = true;
}
