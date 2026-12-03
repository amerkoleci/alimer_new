// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#pragma once

#include "Alimer/Core/Object.h"
#include "Alimer/Core/Signal.h"
#include "Alimer/Platform/PlatformTypes.h"

namespace Alimer
{
    struct ApplicationOptions final
    {
        /// Application name.
        StringView name = "Alimer";

        /// Main application window settings.
        WindowSettings mainWindowSettings {};
    };

    /// Class that provides graphics initialization, application logic, and rendering code.
    class ALIMER_API Application : public Object
    {
        ALIMER_OBJECT(Application, Object);

    public:
        /// Destructor.
        virtual ~Application();

        ALIMER_DISABLE_COPY_MOVE(Application);

        static Application& Get();
        static bool IsMainThread();

        /// Setups all subsystem and run's platform main loop.
        void Run();

        /// Tick one frame.
        void Tick();

        /// Request exit application.
        void RequestExit();

        /// Get platform instance.
        [[nodiscard]] Platform* GetPlatform() const noexcept { return _platform; }

        /// Get application options.
        [[nodiscard]] const ApplicationOptions& GetOptions() const noexcept { return _options; }

        /// Get main window.
        [[nodiscard]] Window* GetMainWindow() const noexcept { return _mainWindow.get(); }

    protected:
        /// Constructor.
        Application(Platform* platform = nullptr);

        /// Setup is called before platform initialization. Override this function to setup your application.
        virtual void Setup() {}

    protected:
        Platform* _platform{ nullptr };
        ApplicationOptions _options{};
        bool _running{ false };
        bool _exiting{ false };
        std::unique_ptr<Window> _mainWindow;

    private:
        static Application* s_Instance;
    };

    /** Provides easier access to Application. */
    ALIMER_API Application& GetApplication();
}
