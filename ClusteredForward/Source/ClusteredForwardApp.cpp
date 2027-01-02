#include "Nectarine/Pch.h"
#include "ClusteredForwardApp.h"

#include "Nectarine/Core/Timer.h"
#include "Nectarine/Core/Profiler.h"
#include "Nectarine/RHI/Context.h"

#include "DirectXMath.h"
#include "DirectXColors.h"

#include <imgui.h>
#include "Mesh/MeshLoader.h"
#include <random>
#include "Graphics/ImGuiHelper.h"
#include <DirectXTex.h>

ClusteredForwardApp::ClusteredForwardApp()
{
}

ClusteredForwardApp::~ClusteredForwardApp()
{
}

void ClusteredForwardApp::Initialize()
{
	mWindow.SetTitle("Clustered Forward");

	using namespace DirectX;

	{
		mMainView.Camera.SetProjection(45, (float)mWindow.GetWidth() / mWindow.GetHeight(), 0.1f, 69.0f);

		ManipulatorSettings man;
		man.Position = Vector3(7.5f, 2.0f, 0.0f);
		man.TargetPosition = Vector3(-3.0f, 2.0f, 0.0f);
		mFreeFlightMan = FreeFlightManipulator(man);
	}

	// Load world
	mWorld = {};
	{
		MeshLoader loader(mDevice, mWorld);
		loader.Load("Assets/Models/Sponza/Sponza.gltf");

		mSettings.Bounds = mWorld.Meshes[0].AABox;
		for (uint32_t i = 1; i < mWorld.Meshes.size(); i++)
		{
			const BoundingBox& bounds = mWorld.Meshes[i].AABox;
			BoundingBox::CreateMerged(mSettings.Bounds, mSettings.Bounds, bounds);
		}
	}

	{
		mWorld.Sunlight.Direction = GetSunDirection();
		mWorld.Sunlight.Direction.Normalize();
		mWorld.Sunlight.Color = Colors::Lavender;
		mWorld.Sunlight.Intensity = 1.2f;
	}

	// Create root signature
	{
		mRootSignature = new RootSignature(mDevice);
		mRootSignature->AddRootCBV(0, 0); // Per instance
		mRootSignature->AddRootCBV(1, 0); // Per pass
		mRootSignature->AddRootCBV(2, 0); // Per view
		mRootSignature->AddRootCBV(3, 0); // Per frame
		mRootSignature->Bake("Main Root Signature");
	}

	// Create pipeline state
	{
		PipelineStateSettings settings = {};
		settings.SetRootSignature(mRootSignature->GetRootSignature());

		settings.SetMeshShader("Assets/Shaders/Basic.hlsl", "MSMain", { "DEPTH_ONLY" });
		settings.SetDepthOnlyTarget(mDepthFormat);
		settings.SetDepthTest(D3D12_COMPARISON_FUNC_LESS);
		settings.SetName("PSO Depth Prepass");
		mPSODepthPrepass = new PipelineState(mDevice, settings);

		settings.SetMeshShader("Assets/Shaders/Basic.hlsl", "MSMain");
		settings.SetPixelShader("Assets/Shaders/Basic.hlsl", "PSMain");
		settings.SetRenderTargetFormats(mRTFormat, mDepthFormat);
		settings.SetName("PSO Forward");
		mPSOForward = new PipelineState(mDevice, settings);
		
		settings.SetDepthTest(D3D12_COMPARISON_FUNC_LESS_EQUAL);
		settings.SetDepthWrite(false);
		settings.SetName("PSO Forward Depth Prepass");
		mPSOForwardDepthPrepass = new PipelineState(mDevice, settings);

		settings = {};
		settings.SetRootSignature(mRootSignature->GetRootSignature());
		settings.SetComputeShader("Assets/Shaders/Composite.hlsl", "CSMain");
		settings.SetName("PSO Composite");
		mPSOComposite = new PipelineState(mDevice, settings);
	}

	mFroxelizer.Initialize(mDevice, mRootSignature, &mMainView);

	mWindow.Maximize();
}

void ClusteredForwardApp::Shutdown()
{
}

void ClusteredForwardApp::Update()
{
	NCR_PROFILE_CPU_SCOPE("Update");

	static bool sShowCameraSettings = false;
	static bool sShowFreeFlightSettings = false;
	static bool sShowSettings = true;

	if (ImGui::BeginMainMenuBar())
	{
		if (ImGui::BeginMenu("General"))
		{
			ImGui::MenuItem("Settings", nullptr, &sShowSettings);
			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Camera"))
		{
			ImGui::MenuItem("Camera Settings", nullptr, &sShowCameraSettings);
			ImGui::MenuItem("Free Flight", nullptr, &sShowFreeFlightSettings);
			ImGui::EndMenu();
		}

		ImGui::EndMainMenuBar();
	}

	if (sShowCameraSettings)
		mMainView.Camera.DrawUI();

	if (sShowFreeFlightSettings)
		mFreeFlightMan.DrawUI();

	if (sShowSettings)
	{
		ImGui::Begin("Settings", &sShowSettings);
		if (ImGui::CollapsingHeader("General"))
		{
			ImGui::Checkbox("Depth Prepass", &mSettings.DepthPrepass);

			ImGui::Checkbox("Clustered Forward", &mSettings.EnableClusteredForward);
			ImGuiHelper::AddTooltip(
				"Disable the clusterd forward algotithm. This makes every fragment evaluate every light in the scene.");

			ImGui::BeginDisabled(!mSettings.DepthPrepass);

			ImGui::Checkbox("Find Active Froxels", &mSettings.FindActiveFroxels);
			ImGuiHelper::AddTooltip(
				"Perform additional compute passes to determine froxels containing scene geometry to (hopefully) "
				"optimize the light assignment pass.\n"
				"This operation requires a depth prepass to be enabled.");

			ImGui::EndDisabled();

			ImGui::Checkbox("Show Light Complexity", &mSettings.EnableFroxelViz);
			ImGuiHelper::AddTooltip(
				"Display a heatmap showing how many lights each point in the scene has evaluated.\n"
				"(Blue (1 light) -> Cyan -> Green -> Yellow -> Red (32+ lights))");

			ImGui::Separator();

			char buffer[256];
			memcpy(buffer, mScreenshotName.c_str(), mScreenshotName.size() + 1);
			if (ImGui::InputText("Screenshot Name", buffer, 255))
			{
				mScreenshotName = buffer;
			}

			if (ImGui::Button("Screenshot"))
			{
				mMakeScreenshot = true;
			}
		}

		DrawGenerateLightsSettings();

		mFroxelizer.DrawUI();

		if (ImGui::CollapsingHeader("Misc"))
		{
			ImGui::SliderFloat("Sun Azimuth", &mSunAzimuth, 0.0f, 360.0f);
			ImGui::SliderFloat("Sun Elevation", &mSunElevation, -90.0f, 90.0f);

			mWorld.Sunlight.Direction = GetSunDirection();
			ImGui::ColorEdit3("Sun Color", &mWorld.Sunlight.Color.x);
			ImGui::DragFloat("Sun Intensity", &mWorld.Sunlight.Intensity, 0.1f, 0.0f, 100.0f, "%.1f");

			ImGui::SliderFloat("Exposure", &mExposure, 0.0f, 7.0f);
		}
		ImGui::End();
	}

	mFreeFlightMan.Update(mKeyboard, mMouse, Time::DeltaTime());
	mFreeFlightMan.SetCameraWorldMatrix(mMainView.Camera);
}

void ClusteredForwardApp::Render()
{
	NCR_PROFILE_CPU_SCOPE("Render");

	CommandContext* context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);
	{
		NCR_PROFILE_GPU_SCOPE("GPU Frame", *context);

		// Upload Renderer Data
		{
			NCR_PROFILE_GPU_SCOPE("Upload Renderer Data", *context);
			UploadWorldData(*context);
			UploadViewsAndFrameContext(*context);
		}

		// Depth Prepass
		if (mSettings.DepthPrepass)
		{
			NCR_PROFILE_GPU_SCOPE("Depth Prepass", *context);

			context->AddBarrier(mDepthBuffer, D3D12_RESOURCE_STATE_DEPTH_WRITE);

			RenderPassSettings render_pass = RenderPassSettings::DepthOnly(mDepthBuffer, ERenderPassDepthFlags::ClearDepth);
			context->BeginRenderPass(render_pass);

			context->SetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

			context->SetGraphicsRootSignature(mRootSignature);
			mMainView.BindViewConstants(*context);
			mFrameContext.BindFrameConstants(*context);

			context->SetPipelineState(mPSODepthPrepass->Get());
			RenderScene(*context);

			context->EndRenderPass();
		}

		// Passes for culling lights using froxels
		if (mSettings.EnableClusteredForward)
		{
			// This should only be done when we resize the screen (or other parameters change, e.g. the near plane).
			// However for simplicity and benchmarking, we do it always.
			mFroxelizer.FroxelizeFrustum(*context, mFrameContext);

			Texture* depth_buffer = mSettings.DepthPrepass && mSettings.FindActiveFroxels ? mDepthBuffer : nullptr;
			mFroxelizer.CullLights(*context, mFrameContext, depth_buffer);
		}

		// Render scene
		{
			NCR_PROFILE_GPU_SCOPE("Render Scene", *context);

			context->AddBarrier(mRenderTarget, D3D12_RESOURCE_STATE_RENDER_TARGET);
			D3D12_RESOURCE_STATES depth_buffer_state = mSettings.DepthPrepass ? D3D12_RESOURCE_STATE_DEPTH_READ : D3D12_RESOURCE_STATE_DEPTH_WRITE;
			context->AddBarrier(mDepthBuffer, depth_buffer_state);

			// PrepareForShading does barriers, so we call here to flush all barriers at once
			mMainPassConstants.FroxelizerBufferSRV = mFroxelizer.PrepareForShading(*context);

			ERenderPassDepthFlags depth_flags = mSettings.DepthPrepass ? ERenderPassDepthFlags::None : ERenderPassDepthFlags::ClearDepth;
			RenderPassSettings render_pass(mRenderTarget, ERenderPassColorFlags::Clear, mDepthBuffer, depth_flags);
			context->BeginRenderPass(render_pass);

			context->SetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

			context->SetGraphicsRootSignature(mRootSignature);

			mMainPassConstants.EnableFroxelViz = mSettings.EnableFroxelViz;
			mMainPassConstants.EnableClusteredForward = mSettings.EnableClusteredForward;
			context->SetRootCBV(ResourceBinding::PerPass, mMainPassConstants);

			mMainView.BindViewConstants(*context);
			mFrameContext.BindFrameConstants(*context);

			PipelineState* pipeline = mSettings.DepthPrepass ? mPSOForwardDepthPrepass : mPSOForward;
			context->SetPipelineState(pipeline->Get());

			RenderScene(*context);

			context->EndRenderPass();
		}

		// Composite
		{
			NCR_PROFILE_GPU_SCOPE("Composite", *context);

			context->AddBarrier(mRenderTarget, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
			context->AddBarrier(mCompositeTarget, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

			context->SetPipelineState(mPSOComposite->Get());
			context->SetComputeRootSignature(mRootSignature);

			struct CompositeConstants
			{
				uint32_t InputSRV;
				uint32_t OutputUAV;
				float Exposure;
			} constants;
			constants.InputSRV = mRenderTarget->GetSRV();
			constants.OutputUAV = mCompositeTarget->GetUAV();
			constants.Exposure = mExposure;
			context->SetRootCBV(ResourceBinding::PerInstance, constants);

			mFrameContext.BindFrameConstants(*context);

			context->Dispatch(Math::NumberOfThreadGroups(mCompositeTarget->GetWidth(), 16, mCompositeTarget->GetHeight(), 16));
		}
		
		// Copy to back buffer
		{
			NCR_PROFILE_GPU_SCOPE("Copy to back buffer", *context);

			Texture* back_buffer = mDevice->GetSwapChain()->GetCurrentBackBuffer();

			context->AddBarrier(mCompositeTarget, D3D12_RESOURCE_STATE_COPY_SOURCE);
			context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_COPY_DEST);

			context->CopyResource(mCompositeTarget, back_buffer);
		}
	}

	// Submit the context on the appropriate queue
	SyncPoint sync = mDevice->SubmitContextWork(context);

	mFroxelizer.StashReadbackSync(sync);

	if (mMakeScreenshot)
	{
		mMakeScreenshot = false;
		MakeScreenshot(mDevice->GetSwapChain()->GetCurrentBackBuffer(), TO_WSTRING(mScreenshotName.c_str()));
	}
}

void ClusteredForwardApp::AfterResize()
{
	uint32_t width = mWindow.GetWidth();
	uint32_t height = mWindow.GetHeight();

	mMainView.Resize(width, height);
	CreateRenderTargets(width, height);

	mFroxelizer.UpdateResources();
}

void ClusteredForwardApp::CreateRenderTargets(uint32_t inWidth, uint32_t inHeight)
{
	mRenderTarget = mDevice->CreateTexture(
		TextureSettings::Create2D(inWidth, inHeight, mRTFormat[0], 1, ETextureFlags::RenderTarget | ETextureFlags::ShaderResource,
			Color(0.0075f, 0.0086f, 0.4179f)), "Main Target");

	mDepthBuffer = mDevice->CreateTexture(
		TextureSettings::Create2D(inWidth, inHeight, DXGI_FORMAT_D32_FLOAT, 1, ETextureFlags::DepthStencil | ETextureFlags::ShaderResource, 
			TextureClearValue(1.0f, 0)), "Main Depth Buffer");

	DXGI_FORMAT format = mDevice->GetSwapChain()->cBackBufferFormat;
	mCompositeTarget = mDevice->CreateTexture(
		TextureSettings::Create2D(inWidth, inHeight, format, 1, ETextureFlags::UnorderedAccess), "Composite Target");
}

void ClusteredForwardApp::RenderScene(CommandContext& inContext)
{
	for (const Renderable& r : mRenderables)
	{
		const Mesh* mesh = r.Mesh;
		inContext.SetRootCBV(ResourceBinding::PerInstance, r.InstanceId);
		inContext.DispatchMesh(mesh->NumMeshlets, 1, 1);
	}
}

void ClusteredForwardApp::UploadWorldData(CommandContext& inContext)
{
	auto UploadBufferData = [&](const void* inSource, uint32_t inStride, uint32_t inNumElements, Ref<Buffer>& inTarget, const char* inName)
		{
			if (inNumElements == 0)
				return;

			if (inTarget == nullptr || inTarget->GetNumElements() != inNumElements)
			{
				BufferSettings settings = BufferSettings::CreateStructured(inNumElements, inStride, EBufferFlags::ShaderResource);
				inTarget = mDevice->CreateBuffer(settings, inName);
			}

			TempBuffer temp_buffer = inContext.AllocateTempBuffer(inStride * inNumElements);
			temp_buffer.Store(inSource);
			inContext.CopyBuffer(inTarget, 0, temp_buffer.BackingResource, temp_buffer.Offset, temp_buffer.Size);
		};

	// Instances
	{
		std::vector<SharedWithShaders::InstanceData> instances;
		instances.reserve(mWorld.Instances.size());
		mRenderables.resize(mWorld.Instances.size());
		for (size_t i = 0; i < mWorld.Instances.size(); i++)
		{
			const Instance& inst = mWorld.Instances[i];
			const Mesh& mesh = mWorld.Meshes[inst.MeshIdx];
			const Material& material = mWorld.Materials[inst.MaterialIdx];

			auto GetBlendMode = [](MaterialAlphaMode inMode)
				{
					switch (inMode)
					{
					case MaterialAlphaMode::Opaque: return Renderable::Blending::Opaque;
					case MaterialAlphaMode::Masked: return Renderable::Blending::AlphaMask;
					case MaterialAlphaMode::Blend: return Renderable::Blending::AlphaBlend;
					}
					return Renderable::Blending::Opaque;
				};

			Renderable& r = mRenderables[i];
			r.InstanceId = (uint32_t)i;
			r.Mesh = &mesh;
			r.Material = &material;
			r.BlendMode = GetBlendMode(material.AlphaMode);

			SharedWithShaders::InstanceData& instance = instances.emplace_back();
			instance.LocalToWorld = inst.LocalToWorld;
			instance.MeshIdx = inst.MeshIdx;
			instance.MaterialIdx = inst.MaterialIdx;
		}
		UploadBufferData(instances.data(), sizeof(SharedWithShaders::InstanceData), (uint32_t)instances.size(), mInstanceBuffer, "Instances Buffer");
	}

	// Meshes
	{
		std::vector<SharedWithShaders::MeshData> meshes;
		meshes.reserve(mWorld.Meshes.size());
		for (size_t i = 0; i < mWorld.Meshes.size(); i++)
		{
			const Mesh& mesh = mWorld.Meshes[i];

			SharedWithShaders::MeshData& mesh_data = meshes.emplace_back();
			mesh_data.DataBuffer = mesh.Buffer->GetSRV();
			mesh_data.PositionsOffset = mesh.PositionsStream.Offset;
			mesh_data.NormalsOffset = mesh.NormalsStream.Offset;
			mesh_data.TangentsOffset = mesh.TangentsStream.Offset;
			mesh_data.UVsOffset = mesh.UVsStream.Offset;
			mesh_data.IndicesOffset = mesh.Indices.Offset;

			mesh_data.MeshletsOffset = mesh.MeshletsLocation;
			mesh_data.MeshletVerticesOffset = mesh.MeshletVerticesLocation;
			mesh_data.MeshletTrianglesOffset = mesh.MeshletTrianglesLocation;
			mesh_data.MeshletCount = mesh.NumMeshlets;
		}
		UploadBufferData(meshes.data(), sizeof(SharedWithShaders::MeshData), (uint32_t)meshes.size(), mMeshBuffer, "Meshes Buffer");
	}

	// Materials
	{
		std::vector<SharedWithShaders::MaterialData> materials;
		materials.reserve(mWorld.Materials.size());
		for (size_t i = 0; i < mWorld.Materials.size(); i++)
		{
			const Material& material = mWorld.Materials[i];

			SharedWithShaders::MaterialData& mat = materials.emplace_back();
			mat.AlbedoTexture = material.AlbedoTexture ? material.AlbedoTexture->GetSRV() : cInvalidResourceView;
			mat.NormalTexture = material.NormalTexture ? material.NormalTexture->GetSRV() : cInvalidResourceView;
			mat.RoughnessMetalnessTexture = material.RoughnessMetalnessTexture ? material.RoughnessMetalnessTexture->GetSRV() : cInvalidResourceView;

			mat.BaseColorFactor = material.BaseColorFactor;
			mat.RoughnessFactor = material.RoughnessFactor;
			mat.MetalnessFactor = material.MetalnessFactor;
			mat.AlphaCutoff = material.AlphaCutoff;
		}
		UploadBufferData(materials.data(), sizeof(SharedWithShaders::MaterialData), (uint32_t)materials.size(), mMaterialBuffer, "Materials Buffer");
	}

	// Lights
	{
		std::vector<SharedWithShaders::Light> lights;
		lights.reserve(mWorld.Lights.size());

		for (const Light& light : mWorld.Lights)
		{
			SharedWithShaders::Light& light_data = lights.emplace_back();
			light_data.Color = light.Color;
			light_data.Intensity = light.Intensity;
			light_data.Position = light.Position;
			light_data.Direction = light.Direction;
			light_data.Range = light.Range;
			light_data.SpotLightAngles = light.SpotLightAngles;
			light_data.IsPoint = light.Type == LightType::Point;
			light_data.IsSpot = light.Type == LightType::Spot;
		}
		UploadBufferData(lights.data(), sizeof(SharedWithShaders::Light), (uint32_t)lights.size(), mLightBuffer, "Lights Buffer");
	}
}

void ClusteredForwardApp::UploadViewsAndFrameContext(CommandContext& inContext)
{
	mMainView.AllocateViewConstants(inContext);

	mFrameContext.FrameConstants = inContext.AllocateConstantBuffer(sizeof(SharedWithShaders::FrameConstants));

	SharedWithShaders::FrameConstants& data = mFrameContext.FrameConstants.As<SharedWithShaders::FrameConstants>();
	data.LightDirection = mWorld.Sunlight.Direction;
	data.LightColor = mWorld.Sunlight.Color;
	data.LightIntensity = mWorld.Sunlight.Intensity;

	data.NumLights = mLightBuffer ? mLightBuffer->GetSettings().NumElements() : 0;

	data.InstancesBuffer = mInstanceBuffer->GetSRV();
	data.MeshesBuffer = mMeshBuffer->GetSRV();
	data.MaterialsBuffer = mMaterialBuffer->GetSRV();
	data.LightsBuffer = mLightBuffer ? mLightBuffer->GetSRV() : cInvalidResourceView;
}

Vector3 ClusteredForwardApp::GetSunDirection() const
{
	using namespace DirectX;
	return Math::SphericalToCartesian(XMConvertToRadians(mSunAzimuth), XMConvertToRadians(mSunElevation));
}

void ClusteredForwardApp::GeneratePointLights()
{
	std::mt19937 rng(mSettings.RandomSeed);

	auto RandomFloat = [&](float inMin, float inMax)
		{
			return std::uniform_real_distribution<float>(inMin, inMax)(rng);
		};

	auto RandomVector3 = [&](const Vector3& inMin, const Vector3& inMax)
		{
			return Vector3(RandomFloat(inMin.x, inMax.x), RandomFloat(inMin.y, inMax.y), RandomFloat(inMin.z, inMax.z));
		};

	mWorld.Lights.clear();

	const Vector3 PositionMin = mSettings.Bounds.Center - mSettings.Bounds.Extents;
	const Vector3 PositionMax = mSettings.Bounds.Center + mSettings.Bounds.Extents;

	for (uint32_t i = 0; i < mSettings.NumPointLights; ++i)
	{
		Light& light = mWorld.Lights.emplace_back();

		light.Type = LightType::Point;
		light.Position = RandomVector3(PositionMin, PositionMax);
		light.Color = DirectX::XMColorHSVToRGB(Vector3(RandomFloat(0.0f, 360.0f), RandomFloat(0.0f, 1.0f), 1.0f));
		light.Intensity = 1.5f;
		light.Range = RandomFloat(mSettings.MinRange, mSettings.MaxRange);
	}
}

void ClusteredForwardApp::DrawGenerateLightsSettings()
{
	if (ImGui::CollapsingHeader("Light Generator"))
	{
		ImGui::Indent();

		int num_point_lights = static_cast<int>(mSettings.NumPointLights);

		if (ImGui::SliderInt("Num Point Lights", &num_point_lights, 0, mSettings.cMaxLightCount))
		{
			mSettings.NumPointLights = static_cast<uint32_t>(num_point_lights);
		}

		ImGui::DragFloat3("Center", &mSettings.Bounds.Center.x, 0.1f);
		ImGui::DragFloat3("Extents", &mSettings.Bounds.Extents.x, 0.1f);

		if (ImGui::DragFloat("Min Range", &mSettings.MinRange, 0.01f, 0.0f, FLT_MAX))
		{
			mSettings.MaxRange = std::max(mSettings.MinRange, mSettings.MaxRange);
		}
		if (ImGui::DragFloat("Max Range", &mSettings.MaxRange, 0.01f, 0.0f, FLT_MAX))
		{
			mSettings.MinRange = std::min(mSettings.MinRange, mSettings.MaxRange);
		}
		if (ImGui::Button("Normalize Light Ranges"))
		{
			Vector3 side_lengths = mSettings.Bounds.Extents * 2.0f;
			float volume = side_lengths.x * side_lengths.y * side_lengths.z;
			mSettings.MaxRange = powf(volume / mSettings.NumPointLights, 1.0f / 3.0f);
			mSettings.MinRange = mSettings.MaxRange - (mSettings.MaxRange * 0.1f);
		}

		// Random seed.
		ImGui::InputInt("Random Seed", (int*)&mSettings.RandomSeed);

		if (ImGui::Button("Generate Lights"))
		{
			GeneratePointLights();
		}

		ImGui::Unindent();
	}
}

void ClusteredForwardApp::MakeScreenshot(Texture* inSource, const wchar_t* inFileName)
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
	image.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, inSource->GetWidth(), inSource->GetHeight(), inSource->GetArraySize(), 1);

	uint32_t target_offset = 0;
	uint32_t image_row_pitch = inSource->GetWidth() * 4;
	for (uint32_t i = 0; i < inSource->GetHeight(); i++)
	{
		memcpy(image.GetPixels() + target_offset, data, image_row_pitch);
		data += footprint.Footprint.RowPitch;
		target_offset += image_row_pitch;
	}

	NCR_VERIFY_HR(DirectX::SaveToWICFile(image.GetImages(), image.GetImageCount(), DirectX::WIC_FLAGS_NONE,
		DirectX::GetWICCodec(DirectX::WIC_CODEC_PNG), inFileName));
}

ENTRY_POINT(ClusteredForwardApp)
