#include "Nectarine/Pch.h"
#include "RayTracerApp.h"

#include "Assets/SharedWithShaders.h"

#include "Nectarine/Core/Timer.h"

#include <imgui.h>
#include <imgui_internal.h>

RayTracerApp::RayTracerApp()
{
}

RayTracerApp::~RayTracerApp()
{
}

void RayTracerApp::Initialize()
{
	mCamera.Initialize((float)mWindow.GetWidth() / mWindow.GetHeight(), 45, 0.1f, 1000.0f);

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

	std::vector<SWS::Sphere> spheres;
	spheres.push_back(SWS::Sphere(Vector3(-1.0f, 0.0f, 4.0f), 0.5, 0));
	spheres.push_back(SWS::Sphere(Vector3(0.0f, 0.0f, 4.2f), 0.5, 1));
	spheres.push_back(SWS::Sphere(Vector3(1.0f, 0.0f, 4.0f), 0.5, 2));
	spheres.push_back(SWS::Sphere(Vector3(0.0, -100.5, 4.0), 100.0, 3));
	mSphereBuffer = mDevice->CreateBuffer(BufferSettings::CreateStructured(spheres.size(), sizeof(SWS::Sphere)), "Sphere Buffer", spheres.data());

	std::vector<SWS::Material> materials;
	materials.push_back(SWS::Material::Metal(Vector3(0.9f, 0.75f, 0.9f), 0.01f));
	materials.push_back(SWS::Material::Lambertian(Vector3(0.75f, 0.9f, 0.9f)));
	materials.push_back(SWS::Material::Metal(Vector3(0.8f, 0.6f, 0.2f), 0.08f));
	materials.push_back(SWS::Material::Metal(Vector3(0.9f, 0.9f, 0.75f), 0.69f));
	mMaterialBuffer = mDevice->CreateBuffer(BufferSettings::CreateStructured(materials.size(), sizeof(SWS::Material)), "Material Buffer", materials.data());

	mWindow.Maximize();
}

void RayTracerApp::Shutdown()
{
}

void RayTracerApp::Update()
{
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar);
	{
		ImVec2 cursor_pos = ImGui::GetCursorScreenPos();
		ImVec2 image_size = ImMax(ImGui::GetContentRegionAvail(), ImVec2(16, 16));
		if (mViewportTexture == nullptr || mViewportTexture->GetWidth() != image_size.x || mViewportTexture->GetHeight() != image_size.y)
		{
			TextureSettings settings = TextureSettings::Create2D(image_size.x, image_size.y, DXGI_FORMAT_R8G8B8A8_UNORM, 1,
				ETextureFlags::ShaderResource | ETextureFlags::UnorderedAccess);
			mViewportTexture = mDevice->CreateTexture(settings, "Viewport");

			ViewportResized(mViewportTexture->GetWidth(), mViewportTexture->GetHeight());
		}

		Descriptor descriptor = mDevice->GetResourceDescriptor(mViewportTexture->GetSRV());
		ImGui::Image(descriptor.GPUHandle.ptr, image_size);

		if (ImGui::IsWindowHovered() && mMouse.IsButtonDown(EMouseButton::Right))
		{
			Vector2 anchor = Vector2(cursor_pos.x + (image_size.x / 2.0f), cursor_pos.y + (image_size.y / 2.0f));
			mMouse.CaptureCursor(anchor);
			mCamera.Update(mKeyboard, mMouse, Time::DeltaTime());
		}
		else
		{
			mMouse.ReleaseCursor();
		}
	}
	ImGui::End();
	ImGui::PopStyleVar();

	ImGui::Begin("Settings");

	if (ImGui::CollapsingHeader("Ray Tracing Settings", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Checkbox("Accumulate", &mAccumulate);

		if (ImGui::Button("Reset"))
		{
			ResetAccumulation();
		}

		ImGui::SliderInt("Bounces", (int*)&mNumBounces, 1, 100);
		ImGui::SliderInt("Samples", (int*)&mNumSamples, 1, 100);

		if (ImGui::CollapsingHeader("Environment"))
		{
			ImGui::Checkbox("Enabled", &mEnvironment.Enabled);

			ImGui::ColorEdit3("Horizon color", &mEnvironment.HorizonColor.x);
			ImGui::ColorEdit3("Zenith color", &mEnvironment.ZenithColor.x);
			ImGui::ColorEdit3("Ground color", &mEnvironment.GroundColor.x);
		}
	}

	if (ImGui::CollapsingHeader("Camera"))
	{
		float fov = mCamera.GetFieldOfView();
		if (ImGui::SliderFloat("FOV", &fov, 30.0f, 120.0f))
		{
			mCamera.SetFieldOfView(fov);
		}
	}

	if (ImGui::CollapsingHeader("Info"))
	{
		ImGui::Text("Viewport dimensions: %u, %u", mViewportTexture->GetWidth(), mViewportTexture->GetHeight());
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

		context->ClearTextureFloat(mRayTracingTarget, Vector4(0.9, 0.75, 0.75, 1.0));
	
		context->SetPipelineState(mRayTracingPSO.Get());
		context->SetComputeRootSignature(mRayTracingRS);
	
		SWS::FrameConstants frame;
		frame.ClipToView = mCamera.GetProjectionMatrix().Invert();
		frame.ViewToWorld = mCamera.GetWorldMatrix();
		frame.CameraPosition = mCamera.GetPosition();
		frame.Resolution = Vector2(mRayTracingTarget->GetWidth(), mRayTracingTarget->GetHeight());
		frame.ResolutionInv = 1.0 / frame.Resolution;
		frame.FrameIndex = mFrameIndex;
		frame.NumBounces = mNumBounces;
		frame.NumSamples = mNumSamples;
		frame.FOV = mCamera.GetFieldOfView();
		frame.EnvironmentEnabled = mEnvironment.Enabled;
		frame.HorizonColor = mEnvironment.HorizonColor;
		frame.ZenithColor = mEnvironment.ZenithColor;
		frame.GroundColor = mEnvironment.GroundColor;
		frame.OutputUAV = mRayTracingTarget->GetUAV();
		frame.SphereBufferSRV = mSphereBuffer->GetSRV();
		frame.MaterialBufferSRV = mMaterialBuffer->GetSRV();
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
	
	//====== Copying into viewport ============================================================

	context->AddBarrier(current, D3D12_RESOURCE_STATE_COPY_SOURCE);
	context->AddBarrier(mViewportTexture, D3D12_RESOURCE_STATE_COPY_DEST);

	context->CopyResource(mViewportTexture, current);

	context->AddBarrier(mViewportTexture, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	context->FlushBarriers();

	mDevice->SubmitContextWork(context);

	if (mAccumulate)
		mFrameIndex++;
	else
		mFrameIndex = 1;
}

void RayTracerApp::AfterResize()
{
}

void RayTracerApp::ViewportResized(uint32_t inWidth, uint32_t inHeight)
{
	mCamera.SetAspectRatio((float)inWidth / inHeight);

	TextureSettings settings = TextureSettings::Create2D(inWidth, inHeight, DXGI_FORMAT_R8G8B8A8_UNORM, 1,
		ETextureFlags::UnorderedAccess | ETextureFlags::ShaderResource);
	mRayTracingTarget = mDevice->CreateTexture(settings, "Ray Tracing Target");
	mAccumulationTarget[0] = mDevice->CreateTexture(settings, "Accumulation Target 0");
	mAccumulationTarget[1] = mDevice->CreateTexture(settings, "Accumulation Target 1");
}
