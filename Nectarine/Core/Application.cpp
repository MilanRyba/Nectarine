#include "Pch.h"

#include "Application.h"
#include "Timer.h"
#include "Nectarine/Graphics/ImGuiHelper.h"
#include "Profiler.h"
#include "SystemTime.h"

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
        // gProfiler.ResolvePreviousFrame();
        Profiling::Update();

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

    mWindow.OnKeyInput.AddRaw(&mKeyboard, &Keyboard::UpdateKey);
    mWindow.OnMouseInput.AddRaw(&mMouse, &Mouse::UpdateMouseButton);
    mWindow.OnMouseMove.AddRaw(&mMouse, &Mouse::UpdateMousePosition);
    mWindow.OnMouseScroll.AddRaw(&mMouse, &Mouse::UpdateMouseWheel);
    mWindow.OnWindowResized.AddRaw(this, &Application::OnWindowResized);

    mMouse.Initialize(&mWindow);

    mDevice = new Device(&mWindow);

    Time::Reset();
    SystemTime::Initialize();

    ImGuiHelper::Initialize(mWindow.GetWindowHandle(), mDevice);

    // gProfiler.Initialize();

    Initialize();

    // Force a resize
    AfterResize();
}

void Application::Shutdown_Internal()
{
    mDevice->WaitForGPU();

    ImGuiHelper::Shutdown();

    // gProfiler.Shutdown();

    Shutdown();
}

void Application::Update_Internal()
{
    // Update Application
    Time::Tick();

    ImGuiHelper::BeginFrame();
    // gProfiler.DrawUI();
    Profiling::DrawUI();

    Update();

    mKeyboard.Reset();
    mMouse.Reset();
}

void Application::Render_Internal()
{
    // Prepare for rendering this frame
    mDevice->BeginFrame();

    Render();

    // Render ImGui
    {
        CommandContext* imgui_context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);
        Texture* back_buffer = mDevice->GetSwapChain()->GetCurrentBackBuffer();

        imgui_context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_RENDER_TARGET);

        imgui_context->BeginRenderPass(RenderPassSettings(back_buffer, ERenderPassColorFlags::None, nullptr, ERenderPassDepthFlags::None));
        ImGuiHelper::Render(imgui_context);
        imgui_context->EndRenderPass();

        imgui_context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_PRESENT);
        imgui_context->FlushBarriers();
        mDevice->SubmitContextWork(imgui_context);
    }

    // End and present this frame
    mDevice->EndFrame();
}

void Application::AfterResize_Internal()
{
    AfterResize();
}
