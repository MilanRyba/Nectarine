#include "Pch.h"

#include "Application.h"
#include "Timer.h"
#include "Nectarine/Graphics/ImGuiHelper.h"
#include "Profiler.h"

Application::Application()
{
}

Application::~Application()
{
}

void Application::Run()
{
    Initialize_Internal();

    while (mWindow.PollMessages())
    {
        // If window is not minimized
        Update_Internal();
        Render_Internal();
    }

    Shutdown_Internal();
}

void Application::OnWindowResized(uint32_t inWidth, uint32_t inHeight)
{
    // Wait for the previous frame to be rendered
    mDevice->WaitForGPU();

    mDevice->OnWindowResized(inWidth, inHeight);

    AfterResize_Internal();
}

void Application::Initialize_Internal()
{
    // Initialize Application
    mWindow.Initialize("Nectarine Application");
    mWindow.OnKeyInput = [this](uint32_t inKeyCode, bool inIsDown) { mKeyboard.UpdateKey(inKeyCode, inIsDown); };
    mWindow.OnMouseInput = [this](uint32_t inButton, bool inIsDown) { mMouse.UpdateMouseButton(inButton, inIsDown); };
    mWindow.OnMouseMove = [this](int inX, int inY) { mMouse.UpdateMousePosition(inX, inY); };
    mWindow.OnMouseScroll = [this](float inWheel) { mMouse.UpdateMouseWheel(inWheel); };
    mWindow.OnWindowResized = [this](uint32_t inWidth, uint32_t inHeight) { OnWindowResized(inWidth, inHeight); };

    mMouse.Initialize(&mWindow);

    mDevice = new Device(&mWindow);

    Time::Reset();

    ImGuiHelper::Initialize(mWindow.GetWindowHandle(), mDevice);

    Initialize();
}

void Application::Shutdown_Internal()
{
    mDevice->WaitForGPU();

    ImGuiHelper::Shutdown();

    Shutdown();
}

void Application::Update_Internal()
{
    // Update Application
    Time::Tick();

    ImGuiHelper::BeginFrame();

    gCPUProfiler.DrawProfilerEvents();

    Update();

    mKeyboard.Reset();
    mMouse.Reset();
}

void Application::Render_Internal()
{
    PROFILE_CPU_SCOPE();

    // Prepare for rendering this frame
    mDevice->BeginFrame();

    Render();

    // End and present this frame
    mDevice->EndFrame();
}

void Application::AfterResize_Internal()
{
    AfterResize();
}
