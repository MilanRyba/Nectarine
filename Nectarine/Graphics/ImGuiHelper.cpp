#include "Pch.h"
#include "ImGuiHelper.h"

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx12.h"

#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Context.h"

#include "Nectarine/Core/Profiler.h"

namespace ImGuiHelper {

	static DescriptorHeap* sCbvSrvUavHeap = nullptr;

	void Initialize(HWND inWindowHandle, Device* inDevice)
	{
		// Setup Dear ImGui context
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO();
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;       // Enable Multi-Viewport / Platform Windows
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // IF using Docking Branch

		ImGui::StyleColorsDark();

		ImGuiStyle& style = ImGui::GetStyle();

		// When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular ones.
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			style.WindowRounding = 0.0f;
			style.Colors[ImGuiCol_WindowBg].w = 1.0f;
		}

		// Setup Platform/Renderer backends
		ImGui_ImplWin32_Init(inWindowHandle);

		ImGui_ImplDX12_InitInfo init_info = {};
		init_info.Device = inDevice->GetDevice();
		init_info.CommandQueue = inDevice->GetGraphicsQueue()->GetQueue();
		init_info.NumFramesInFlight = inDevice->GetFrameCount();
		init_info.RTVFormat = inDevice->GetSwapChain()->cBackBufferFormat;

		sCbvSrvUavHeap = inDevice->GetCbvSrvUavHeap();
		init_info.SrvDescriptorHeap = sCbvSrvUavHeap->GetHeap();
		init_info.SrvDescriptorAllocFn = []
			(ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE* out_cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE* out_gpu_handle)
			{
				DescriptorAllocation descriptor = sCbvSrvUavHeap->Allocate();
				*out_cpu_handle = descriptor.CPUHandle;
				*out_gpu_handle = descriptor.GPUHandle;
			};
		init_info.SrvDescriptorFreeFn = []
			(ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE gpu_handle)
			{
				sCbvSrvUavHeap->Free(cpu_handle);
			};

		ImGui_ImplDX12_Init(&init_info);
	}

	void Shutdown()
	{
		ImGui_ImplDX12_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
	}

	void BeginFrame()
	{
		ImGui_ImplDX12_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		// Create a dockspace in main viewport.
		ImGui::DockSpaceOverViewport();
	}

	void Render(CommandContext* inContext)
	{
		{
			PROFILE_CPU_SCOPE();
			ImGui::Render();
		}

		// TODO: We will render ImGui ourselves and not use their implementation
		ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), inContext->GetCommandList());

		// Update and Render additional Platform Windows
		if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			ImGui::UpdatePlatformWindows();
			ImGui::RenderPlatformWindowsDefault();
		}
	}

}