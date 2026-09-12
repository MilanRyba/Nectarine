#include "Nectarine/Pch.h"
#include "RayTracerApp.h"

#include "Nectarine/Core/EntryPoint.h"
#include "Nectarine/Core/Timer.h"

#include <imgui.h>
#include <imgui_internal.h>

#include "DirectXTex.h"

const char* sTonemapperNames[] = {
	"None", "Aces", "GT7"
};

RayTracerApp::RayTracerApp()
{
}

RayTracerApp::~RayTracerApp()
{
}

void RayTracerApp::Initialize()
{
	float aspect = (float)mWindow.GetWidth() / mWindow.GetHeight();

	mMainCamera = new Camera();
	mMainCamera->SetLensProjection(mFocalLength, aspect, 0.1f, 1000.0f);
	// mMainCamera->SetProjection(45, aspect, 0.1f, 1000.0f);
	ManipulatorSettings man;
	man.Position = Vector3(0.0f, 3.7f, -24.0f);
	mCameraManipulator = new FreeFlightManipulator(man);

	mCamera.Initialize(aspect, 45, 0.1f, 1000.0f);
	mCamera.SetPosition(Vector3(0.0f, 3.7f, -24.0f));

	mUniversalRS = new RootSignature(mDevice);
	mUniversalRS->AddRootCBV(0, 0);
	mUniversalRS->Bake("Universal RS");

	{
		D3D12_COMPUTE_PIPELINE_STATE_DESC desc = {};
		desc.pRootSignature = mUniversalRS->GetRootSignature();
		desc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;

		ComPtr<ID3DBlob> compute_shader = mDevice->CompileShader("Assets/RayTracing.hlsl", "CSMain", EShaderType::Compute);
		desc.CS = { reinterpret_cast<uint8_t*>(compute_shader->GetBufferPointer()), compute_shader->GetBufferSize() };
		NCR_DX12(mDevice->GetDevice()->CreateComputePipelineState(&desc, IID_PPV_ARGS(&mRayTracingPSO)));

		compute_shader = mDevice->CompileShader("Assets/Composite.hlsl", "CSMain", EShaderType::Compute);
		desc.CS = { reinterpret_cast<uint8_t*>(compute_shader->GetBufferPointer()), compute_shader->GetBufferSize() };
		NCR_DX12(mDevice->GetDevice()->CreateComputePipelineState(&desc, IID_PPV_ARGS(&mCompositePSO)));
	}

	{
		mSpheres.push_back(SWS::Sphere(Vector3(-3.5f, 0.0f, 0.0f), 1.5, 0));
		mSpheres.push_back(SWS::Sphere(Vector3(0.0f, 0.0f, 0.2f), 1.5, 1));
		mSpheres.push_back(SWS::Sphere(Vector3(3.5f, 0.0f, 0.0f), 1.5, 2));

		mSpheres.push_back(SWS::Sphere(Vector3(-4.0f, 4.0f, -2.5f), 0.75, 7));
		mSpheres.push_back(SWS::Sphere(Vector3(-2.0f, 4.0f, -2.5f), 0.75, 8));
		mSpheres.push_back(SWS::Sphere(Vector3(0.0f, 4.0f, -2.5f), 0.75, 9));
		mSpheres.push_back(SWS::Sphere(Vector3(2.0f, 4.0f, -2.5f), 0.75, 10));
		mSpheres.push_back(SWS::Sphere(Vector3(4.0f, 4.0f, -2.5f), 0.75, 11));
		mSphereBuffer = mDevice->CreateBuffer(
			BufferSettings::CreateStructured((uint32_t)mSpheres.size(), sizeof(SWS::Sphere)), "Sphere Buffer", mSpheres.data());

		float w2 = 5.5f;
		float bottom = -1.5f;
		float top = 9.0f;
		float d2 = 4.0f;

		// Triangle need to be defined in a clockwise order

		// Floor
		mTriangles.push_back(SWS::Triangle(Vector3(-w2, bottom, -d2), Vector3(-w2, bottom, d2), Vector3(w2, bottom, d2), Vector3::Up, 3));
		mTriangles.push_back(SWS::Triangle(Vector3(w2, bottom, d2), Vector3(w2, bottom, -d2), Vector3(-w2, bottom, -d2), Vector3::Up, 3));

		// Ceiling
		mTriangles.push_back(SWS::Triangle(Vector3(-w2, top, -d2), Vector3(w2, top, -d2), Vector3(w2, top, d2), Vector3::Down, 3));
		mTriangles.push_back(SWS::Triangle(Vector3(w2, top, d2), Vector3(-w2, top, d2), Vector3(-w2, top, -d2), Vector3::Down, 3));

		// Back
		mTriangles.push_back(SWS::Triangle(Vector3(-w2, bottom, d2), Vector3(-w2, top, d2), Vector3(w2, top, d2), Vector3::Forward, 3));
		mTriangles.push_back(SWS::Triangle(Vector3(w2, top, d2), Vector3(w2, bottom, d2), Vector3(-w2, bottom, d2), Vector3::Forward, 3));

		// Front
		mTriangles.push_back(SWS::Triangle(Vector3(-w2, bottom, -d2), Vector3(w2, top, -d2), Vector3(-w2, top, -d2), Vector3::Backward, 3));
		mTriangles.push_back(SWS::Triangle(Vector3(w2, top, -d2), Vector3(-w2, bottom, -d2), Vector3(w2, bottom, -d2), Vector3::Backward, 3));

		// Left
		mTriangles.push_back(SWS::Triangle(Vector3(-w2, bottom, -d2), Vector3(-w2, top, -d2), Vector3(-w2, top, d2), Vector3::Right, 4));
		mTriangles.push_back(SWS::Triangle(Vector3(-w2, bottom, -d2), Vector3(-w2, top, d2), Vector3(-w2, bottom, d2), Vector3::Right, 4));

		// Right
		mTriangles.push_back(SWS::Triangle(Vector3(w2, bottom, -d2), Vector3(w2, top, d2), Vector3(w2, top, -d2), Vector3::Left, 5));
		mTriangles.push_back(SWS::Triangle(Vector3(w2, bottom, -d2), Vector3(w2, bottom, d2), Vector3(w2, top, d2), Vector3::Left, 5));

		// Light
		float lw = w2 / 2.5f;
		float lh = top - 0.01f;
		float ld = d2 / 2.5f;
		mTriangles.push_back(SWS::Triangle(Vector3(-lw, lh, -ld), Vector3(lw, lh, -ld), Vector3(lw, lh, ld), Vector3::Down, 6));
		mTriangles.push_back(SWS::Triangle(Vector3(lw, lh, ld), Vector3(-lw, lh, ld), Vector3(-lw, lh, -ld), Vector3::Down, 6));

		mTriangleBuffer = mDevice->CreateBuffer(
			BufferSettings::CreateStructured((uint32_t)mTriangles.size(), sizeof(SWS::Triangle)), "Triangle Buffer", mTriangles.data());

		// Spheres
		mMaterials.push_back(SWS::Material::Diffuse(Vector3(0.5f, 0.9f, 0.9f)));
		// mMaterials.push_back(SWS::Material::Diffuse(Vector3(0.9f, 0.9f, 0.5f)));
		mMaterials.push_back(SWS::Material::Specular(Vector3(0.9f, 0.9f, 0.5f), 0.1f, Vector3(0.9f, 0.9f, 0.9f), 0.2f));
		// mMaterials.push_back(SWS::Material::Diffuse(Vector3(0.9f, 0.5f, 0.9f)));
		mMaterials.push_back(SWS::Material::Specular(Vector3(0.9f, 0.5f, 0.9f), 0.3f, Vector3(0.9f, 0.9f, 0.9f), 0.2f));

		// Walls
		mMaterials.push_back(SWS::Material::Diffuse(Vector3(0.7f, 0.7f, 0.7f)));
		mMaterials.push_back(SWS::Material::Diffuse(Vector3(0.7f, 0.1f, 0.1f)));
		mMaterials.push_back(SWS::Material::Diffuse(Vector3(0.1f, 0.7f, 0.1f)));

		mMaterials.push_back(SWS::Material::Emissive(Vector3(0.9f, 0.85f, 0.88f), 20.0f));

		mMaterials.push_back(SWS::Material::Specular(Vector3::One, 1.0f, Vector3(0.3f, 0.3f, 1.0f), 0.0f));
		mMaterials.push_back(SWS::Material::Specular(Vector3::One, 1.0f, Vector3(0.3f, 0.3f, 1.0f), 0.25f));
		mMaterials.push_back(SWS::Material::Specular(Vector3::One, 1.0f, Vector3(0.3f, 0.3f, 1.0f), 0.5f));
		mMaterials.push_back(SWS::Material::Specular(Vector3::One, 1.0f, Vector3(0.3f, 0.3f, 1.0f), 0.75f));
		mMaterials.push_back(SWS::Material::Specular(Vector3::One, 1.0f, Vector3(0.3f, 0.3f, 1.0f), 1.0f));
		mMaterialBuffer = mDevice->CreateBuffer(
			BufferSettings::CreateStructured((uint32_t)mMaterials.size(), sizeof(SWS::Material)), "Material Buffer", mMaterials.data());
	}

	mWindow.Maximize();
}

void RayTracerApp::Shutdown()
{
	delete mMainCamera;
	delete mCameraManipulator;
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
			mCameraManipulator->Update(mKeyboard, mMouse, Time::DeltaTime());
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
		ImGui::Checkbox("New Camera", &mUseNewCamera);
		ImGui::Checkbox("Accumulate", &mAccumulate);
		if (ImGui::SliderFloat("Focal Length [mm]", &mFocalLength, 18.0f, 135.0f, "%.2f"))
		{
			mMainCamera->SetLensProjection(mFocalLength, (float)mWindow.GetWidth() / mWindow.GetHeight(), 0.1f, 1000.0f);
		}
		ImGui::Text("Vertical Field of View: %.2f", mMainCamera->GetFieldOfViewInDegrees(Camera::EFov::Vertical));

		if (ImGui::Button("Reset"))
		{
			ResetAccumulation();
		}

		if (ImGui::Button("Screenshot"))
		{
			mMakeScreenshot = true;
		}

		ImGui::SliderInt("Bounces", (int*)&mNumBounces, 1, 100);

		ImGui::Combo("Tonemapper", (int*)&mTonemapper, sTonemapperNames, 3);
		ImGui::SliderFloat("Exposure", &mExposure, 0.001f, 10.0f);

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

	if (ImGui::CollapsingHeader("Info", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Text("Viewport dimensions: %u, %u", mViewportTexture->GetWidth(), mViewportTexture->GetHeight());
		ImGui::Text("Number of accumulated frames: %u", mNumAccumulatedFrames + 1);
	}

	ImGui::End();

	mCameraManipulator->RenderUI();

	mCameraManipulator->MakeCameraLookAt(mMainCamera);
}

void RayTracerApp::Render()
{
	CommandContext* context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);

	if (mAccumulate == false)
		ResetAccumulation();

	// Matrix newM = mMainCamera->GetWorldMatrix();
	// Matrix oldM = mCamera.GetWorldMatrix();
	// 
	// NCR_INFO("New Matrix");
	// for (int x = 0; x < 4; x++)
	// {
	// 	NCR_INFO("{}. Column: {}, {}, {}, {}", x, newM.m[x][0], newM.m[x][1], newM.m[x][2], newM.m[x][3]);
	// }
	// 
	// NCR_INFO("Old Matrix");
	// for (int x = 0; x < 4; x++)
	// {
	// 	NCR_INFO("{}. Column: {}, {}, {}, {}", x, oldM.m[x][0], oldM.m[x][1], oldM.m[x][2], oldM.m[x][3]);
	// }
	// 
	// for (int x = 0; x < 4; x++)
	// {
	// 	for (int y = 0; y < 4; y++)
	// 	{
	// 		float n = newM.m[x][y];
	// 		float o = oldM.m[x][y];
	// 		float diff = std::abs(n - o);
	// 		if (diff > 0.001f)
	// 		{
	// 			NCR_ASSERT(false);
	// 		}
	// 	}
	// }

	//====== Ray tracing ============================================================
	{
		mNumAccumulatedFrames++;

		context->AddBarrier(mRTOutputTexture, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	
		context->SetPipelineState(mRayTracingPSO.Get());
		context->SetComputeRootSignature(mUniversalRS);
	
		SWS::FrameConstants frame;
		if (mUseNewCamera)
		{
			frame.ClipToView = mMainCamera->GetProjectionMatrix().Invert();
			frame.ViewToWorld = mMainCamera->GetWorldMatrix();
			frame.CameraPosition = mMainCamera->GetPosition();
			frame.FOV = mMainCamera->GetFieldOfViewInDegrees(Camera::EFov::Vertical);
		}
		else
		{
			frame.ClipToView = mCamera.GetProjectionMatrix().Invert();
			frame.ViewToWorld = mCamera.GetWorldMatrix();
			frame.CameraPosition = mCamera.GetPosition();
			frame.FOV = mCamera.GetFieldOfView();
		}

		frame.Resolution = Vector2(mRTOutputTexture->GetWidth(), mRTOutputTexture->GetHeight());
		frame.ResolutionInv = 1.0 / frame.Resolution;

		frame.AccumulatedFrames = mNumAccumulatedFrames;
		frame.NumBounces = mNumBounces;
		frame.NumSpheres = mSpheres.size();
		frame.NumTriangles = mTriangles.size();

		frame.EnvironmentEnabled = mEnvironment.Enabled;
		frame.HorizonColor = mEnvironment.HorizonColor;
		frame.ZenithColor = mEnvironment.ZenithColor;
		frame.GroundColor = mEnvironment.GroundColor;

		frame.OutputUAV = mRTOutputTexture->GetUAV();
		frame.SphereBufferSRV = mSphereBuffer->GetSRV();
		frame.TriangleBufferSRV = mTriangleBuffer->GetSRV();
		frame.MaterialBufferSRV = mMaterialBuffer->GetSRV();
		context->SetRootCBV(0, frame);
	
		context->Dispatch(Math::NumberOfThreadGroups(mRTOutputTexture->GetWidth(), 16, mRTOutputTexture->GetHeight(), 16));
	}
	
	//====== Composite ============================================================
	{
		context->AddBarrier(mRTOutputTexture, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
		context->AddBarrier(mViewportTexture, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

		context->SetPipelineState(mCompositePSO.Get());
		context->SetComputeRootSignature(mUniversalRS);

		if (mNumAccumulatedFrames == 5000)
			mMakeScreenshot = true;

		SWS::CompositeConstants composite;
		composite.ColorSRV = mRTOutputTexture->GetSRV();
		composite.OutputUAV = mViewportTexture->GetUAV();
		composite.UseSRGB = !mMakeScreenshot;
		composite.Tonemapper = mTonemapper;
		composite.Exposure = mExposure;
		context->SetRootCBV(0, composite);

		context->Dispatch(Math::NumberOfThreadGroups(mRTOutputTexture->GetWidth(), 16, mRTOutputTexture->GetHeight(), 16));
	}

	mDevice->SubmitContextWork(context);

	//====== Readback texture to create a screenshot ==========================================
	if (mMakeScreenshot)
	{
		mMakeScreenshot = false;
		std::string name = std::format("{}-{}-{}.png", sTonemapperNames[mTonemapper], mExposure, mNumAccumulatedFrames);
		MakeScreenshot(mViewportTexture, TO_WSTRING(name.c_str()));
	}
}

void RayTracerApp::AfterResize()
{
}

void RayTracerApp::ViewportResized(uint32_t inWidth, uint32_t inHeight)
{
	float aspect = (float)inWidth / inHeight;
	mCamera.SetAspectRatio(aspect);
	mMainCamera->SetProjection(45, aspect, 0.1f, 1000.0f);

	TextureSettings settings = TextureSettings::Create2D(inWidth, inHeight, cRTFormat, 1, ETextureFlags::UnorderedAccess | ETextureFlags::ShaderResource);
	mRTOutputTexture = mDevice->CreateTexture(settings, "Ray Tracing Output");

	ResetAccumulation();
}

void RayTracerApp::MakeScreenshot(Texture* inSource, const wchar_t* inFileName)
{
	CommandContext* screenshot_context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);

	D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
	D3D12_RESOURCE_DESC desc = inSource->GetResource()->GetDesc();
	uint64_t total_bytes;
	mDevice->GetDevice()->GetCopyableFootprints(&desc, 0, 1, 0, &footprint, nullptr, nullptr, &total_bytes);
	Ref<Buffer> screenshot_buffer = mDevice->CreateBuffer(
		BufferSettings::CreateReadback(footprint.Footprint.RowPitch * footprint.Footprint.Height), "Screenshot buffer");

	screenshot_context->AddBarrier(inSource, D3D12_RESOURCE_STATE_COPY_SOURCE);
	screenshot_context->CopyTexture(inSource, screenshot_buffer, Uint3::Zero(), Uint3((uint32_t)desc.Width, (uint32_t)desc.Height, 1));

	SyncPoint sync = mDevice->SubmitContextWork(screenshot_context);
	sync.Wait();

	uint8_t* data = screenshot_buffer->GetMappedData();
	uint64_t size = screenshot_buffer->GetSize();

	DirectX::ScratchImage image;
	image.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, inSource->GetWidth(), inSource->GetHeight(), inSource->GetArraySize(), 1);

	uint32_t target_offset = 0;
	uint32_t image_row_pitch = inSource->GetWidth() * 4;
	for (uint32_t i = 0; i < inSource->GetHeight(); i++)
	{
		memcpy(image.GetPixels() + target_offset, data, image_row_pitch);
		data += footprint.Footprint.RowPitch;
		target_offset += image_row_pitch;
	}

	NCR_DX12(DirectX::SaveToWICFile(image.GetImages(), image.GetImageCount(), DirectX::WIC_FLAGS_NONE, 
		DirectX::GetWICCodec(DirectX::WIC_CODEC_PNG), inFileName));
}

ENTRY_POINT(RayTracerApp)
