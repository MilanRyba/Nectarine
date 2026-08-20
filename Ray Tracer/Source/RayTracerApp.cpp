#include "Nectarine/Pch.h"
#include "RayTracerApp.h"

#include "Nectarine/Core/Timer.h"

#include <imgui.h>

struct Sphere
{
	Vector3 Center;
	float Radius;
};

RayTracerApp::RayTracerApp()
{
}

RayTracerApp::~RayTracerApp()
{
}

void RayTracerApp::Initialize()
{
	mCamera.Initialize((float)mWindow.GetWidth() / mWindow.GetHeight(), mFOV, 0.1f, 1000.0f);

	mRayTracingRS = new RootSignature(mDevice);
	mRayTracingRS->AddRootCBV(0, 0); // Constant buffer for camera and other general constants
	mRayTracingRS->Bake("Ray Tracing RS");

	mAccumulationRS = new RootSignature(mDevice);
	mAccumulationRS->AddRootCBV(0, 0);
	mAccumulationRS->Bake("Accumulation RS");

	{
		D3D12_COMPUTE_PIPELINE_STATE_DESC desc = {};
		desc.pRootSignature = mRayTracingRS->GetRootSignature();
		ComPtr<ID3DBlob> compute_shader = mDevice->CompileShader("Assets/RayTracing.hlsl", "CSMain", EShaderType::Compute);
		desc.CS = { reinterpret_cast<uint8_t*>(compute_shader->GetBufferPointer()), compute_shader->GetBufferSize() };
		desc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
		NCR_DX12(mDevice->GetDevice()->CreateComputePipelineState(&desc, IID_PPV_ARGS(&mRayTracingPSO)));
	}

	{
		D3D12_COMPUTE_PIPELINE_STATE_DESC desc = {};
		desc.pRootSignature = mAccumulationRS->GetRootSignature();
		ComPtr<ID3DBlob> compute_shader = mDevice->CompileShader("Assets/Accumulation.hlsl", "CSMain", EShaderType::Compute);
		desc.CS = { reinterpret_cast<uint8_t*>(compute_shader->GetBufferPointer()), compute_shader->GetBufferSize() };
		desc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
		NCR_DX12(mDevice->GetDevice()->CreateComputePipelineState(&desc, IID_PPV_ARGS(&mAccumulationPSO)));
	}

	std::vector<Sphere> spheres(3);
	spheres[0].Center = Vector3(0, 0, 5);
	spheres[0].Radius = 3;
	spheres[1].Center = Vector3(0, -105, 5);
	spheres[1].Radius = 100;
	spheres[2].Center = Vector3(100, 10, -100);
	spheres[2].Radius = 20;
	mSphereBuffer = mDevice->CreateBuffer(BufferSettings::CreateStructured(spheres.size(), sizeof(Sphere)), "Sphere Buffer", spheres.data());

	AfterResize();
}

void RayTracerApp::Shutdown()
{
}

void RayTracerApp::Update()
{
	mCamera.Update(mKeyboard, mMouse, Time::DeltaTime());

	ImGui::Begin("Settings");

	ImGui::ColorEdit3("Sphere Color", &mSphereColor.x);
	if (ImGui::SliderFloat("FOV", &mFOV, 30.0f, 120.0f))
	{
		mCamera.SetFieldOfView(mFOV);
	}

	ImGui::End();
}

void RayTracerApp::Render()
{
	const uint32_t num_threads = 16;
	uint32_t num_threads_groups_x = (mRayTracingTarget->GetWidth() + num_threads - 1) / (num_threads);
	uint32_t num_threads_groups_y = (mRayTracingTarget->GetHeight() + num_threads - 1) / (num_threads);

	CommandContext* context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);

	//====== Dispatch ray tracing ============================================================
	{
		context->AddBarrier(mRayTracingTarget, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	
		context->SetPipelineState(mRayTracingPSO.Get());
		context->SetComputeRootSignature(mRayTracingRS);
	
		struct FrameConstants
		{
			Matrix ClipToView;
			Matrix ViewToWorld;
			Vector3 CameraPosition;
			uint32_t Padding;
			Vector2 Resolution;    // Viewport resolution in pixels
			Vector2 ResolutionInv; // (1 / Resolution)
			Vector3 SphereColor;
			float Time;
			uint32_t FrameIndex;
			uint32_t OutputUAV;
			uint32_t SphereBufferSRV;
		} frame;
		frame.ClipToView = mCamera.GetProjectionMatrix().Invert();
		frame.ViewToWorld = mCamera.GetWorldMatrix();
		frame.CameraPosition = mCamera.GetPosition();
		frame.Resolution = Vector2(mRayTracingTarget->GetWidth(), mRayTracingTarget->GetHeight());
		frame.ResolutionInv = 1.0 / frame.Resolution;
		frame.SphereColor = mSphereColor;
		frame.Time = Time::TotalTime();
		frame.FrameIndex = mFrameIndex;
		frame.OutputUAV = mRayTracingTarget->GetUAV();
		frame.SphereBufferSRV = mSphereBuffer->GetSRV();
		context->SetRootCBV(0, frame);
	
		context->Dispatch(num_threads_groups_x, num_threads_groups_y);
	}
	
	//====== Accumulate ============================================================
	
	// if index is even, shader resource is 0
	//          ... odd, shader resource is 1
	Texture* previous;
	Texture* current;
	if (mFrameIndex % 2 == 0)
	{
		previous = mAccumulationTarget[0];
		current = mAccumulationTarget[1];
	}
	else
	{
		previous = mAccumulationTarget[1];
		current = mAccumulationTarget[0];
	}
	
	context->AddBarrier(mRayTracingTarget, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
	context->AddBarrier(previous, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
	context->AddBarrier(current, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	
	context->SetPipelineState(mAccumulationPSO.Get());
	context->SetComputeRootSignature(mAccumulationRS);
	
	struct AccumulationConstants
	{
		uint32_t FrameIndex;
		uint32_t RayTracedImageSRV;
		uint32_t PreviousImageSRV;
		uint32_t CurrentImageUAV;
	} acc;
	acc.FrameIndex = mFrameIndex;
	acc.RayTracedImageSRV = mRayTracingTarget->GetSRV();
	acc.PreviousImageSRV = previous->GetSRV();
	acc.CurrentImageUAV = current->GetUAV();
	context->SetRootCBV(0, acc);
	
	context->Dispatch(num_threads_groups_x, num_threads_groups_y);
	
	//====== Copying into back buffer ============================================================

	Texture* back_buffer = mDevice->GetSwapChain()->GetCurrentBackBuffer();

	context->AddBarrier(current, D3D12_RESOURCE_STATE_COPY_SOURCE);
	context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_COPY_DEST);

	context->CopyResource(back_buffer, current);

	mDevice->SubmitContextWork(context);

	mFrameIndex++;
}

void RayTracerApp::AfterResize()
{
	float width = mWindow.GetWidth();
	float height = mWindow.GetHeight();

	mCamera.SetAspectRatio(width / height);

	TextureSettings settings = TextureSettings::Create2D(width, height, DXGI_FORMAT_R8G8B8A8_UNORM, 1, 
		ETextureFlags::UnorderedAccess | ETextureFlags::ShaderResource);
	mRayTracingTarget = mDevice->CreateTexture(settings, "Ray Tracing Target");
	mAccumulationTarget[0] = mDevice->CreateTexture(settings, "Accumulation Target 0");
	mAccumulationTarget[1] = mDevice->CreateTexture(settings, "Accumulation Target 1");
}
