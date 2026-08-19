#include "Nectarine/Pch.h"
#include "RayTracerApp.h"

#include "Nectarine/Core/Timer.h"

#include <imgui.h>

RayTracerApp::RayTracerApp()
{
}

RayTracerApp::~RayTracerApp()
{
}

void RayTracerApp::Initialize()
{
	mRayTracingRS = new RootSignature(mDevice);
	mRayTracingRS->AddRootCBV(0, 0); // Constant buffer for camera and other general constants
	mRayTracingRS->Bake("Ray Tracing RS");

	D3D12_COMPUTE_PIPELINE_STATE_DESC desc = {};
	desc.pRootSignature = mRayTracingRS->GetRootSignature();
	ComPtr<ID3DBlob> compute_shader = mDevice->CompileShader("Assets/RayTracing.hlsl", "CSMain", EShaderType::Compute);
	desc.CS = { reinterpret_cast<uint8_t*>(compute_shader->GetBufferPointer()), compute_shader->GetBufferSize() };
	desc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
	NCR_DX12(mDevice->GetDevice()->CreateComputePipelineState(&desc, IID_PPV_ARGS(&mRayTracingPSO)));

	AfterResize();
}

void RayTracerApp::Shutdown()
{
}

void RayTracerApp::Update()
{
}

void RayTracerApp::Render()
{
	CommandContext* context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);

	//====== Dispatch ray tracing ============================================================

	context->AddBarrier(mRenderTarget, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	context->SetPipelineState(mRayTracingPSO.Get());
	context->SetComputeRootSignature(mRayTracingRS);

	struct FrameConstants
	{
		Vector2 Resolution;    // Viewport resolution in pixels
		Vector2 ResolutionInv; // (1 / Resolution)
		float Time;
		uint32_t OutputUAV;
	} frame;
	frame.Resolution = Vector2(mRenderTarget->GetWidth(), mRenderTarget->GetHeight());
	frame.ResolutionInv = 1.0 / frame.Resolution;
	frame.Time = Time::TotalTime();
	frame.OutputUAV = mRenderTarget->GetUAV();
	context->SetRootCBV(0, frame);

	const uint32_t num_threads = 16;
	uint32_t num_threads_groups_x = (mRenderTarget->GetWidth() + num_threads - 1) / (num_threads);
	uint32_t num_threads_groups_y = (mRenderTarget->GetHeight() + num_threads - 1) / (num_threads);
	context->Dispatch(num_threads_groups_x, num_threads_groups_y);

	//====== Copying into back buffer ============================================================

	Texture* back_buffer = mDevice->GetSwapChain()->GetCurrentBackBuffer();

	context->AddBarrier(mRenderTarget, D3D12_RESOURCE_STATE_COPY_SOURCE);
	context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_COPY_DEST);

	context->CopyResource(back_buffer, mRenderTarget);

	context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_PRESENT);
	context->FlushBarriers();

	mDevice->SubmitContextWork(context);


	// TODO: We need to call this end ImGui's frame.
	ImGui::Render();
}

void RayTracerApp::AfterResize()
{
	TextureSettings settings = TextureSettings::Create2D(
		mWindow.GetWidth(), mWindow.GetHeight(), DXGI_FORMAT_R8G8B8A8_UNORM, 1, ETextureFlags::UnorderedAccess);
	mRenderTarget = mDevice->CreateTexture(settings, "Ray Tracing Target");
}
