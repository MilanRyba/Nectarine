#include "Nectarine/Pch.h"
#include "ClusteredForwardApp.h"

#include "Nectarine/Core/Timer.h"
#include "Nectarine/Core/Profiler.h"
#include "Nectarine/RHI/Context.h"

#include "DirectXMath.h"
#include "DirectXColors.h"

#include <imgui.h>
#include "Mesh/MeshLoader.h"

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

	int width = mWindow.GetWidth();
	int height = mWindow.GetHeight();
	float aspect = (float)width / height;

	{
		mMainView.Camera.SetProjection(45, aspect, 0.1f, 100.0f);

		ManipulatorSettings man;
		man.Position = Vector3(7.5f, 2.0f, 0.0f);
		man.TargetPosition = Vector3(-3.0f, 2.0f, 0.0f);
		mFreeFlightMan = new FreeFlightManipulator(man);

		OrbitSettings orbit;
		orbit.Position = Vector3(0.0f, 1.25f, -10.0f);
		mOrbitMan = new OrbitManipulator(orbit);
	}

	// Load world
	mWorld = {};
	{
		MeshLoader loader(mDevice, mWorld);
		loader.Load("Assets/Models/Sponza/Sponza.gltf");
	}

	{
		mWorld.Sunlight.Direction = GetSunDirection();
		mWorld.Sunlight.Direction.Normalize();
		mWorld.Sunlight.Color = Colors::Lavender;
		mWorld.Sunlight.Intensity = 0.75f;

		// {
		// 	Light& light = mWorld.Lights.emplace_back();
		// 	light.Type = LightType::Point;
		// 	light.Color = Colors::GhostWhite;
		// 	light.Intensity = 13.0f;
		// 	light.Position = Vector3(0, 8, 0);
		// 	light.Range = 15.0f;
		// }
		
		float range = 5.8f;
		float intensity = 12.0f;
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(-6.5, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(-6.5, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(-6.5, 2, 0);
			light.Range = range;
		}



		
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(0, 2, 0);
			light.Range = range;
		}

		
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(6.5, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(6.5, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(6.5, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(6.5, 2, 0);
			light.Range = range;
		}
		{
			Light& light = mWorld.Lights.emplace_back();
			light.Type = LightType::Point;
			light.Color = Colors::FloralWhite;
			light.Intensity = intensity;
			light.Position = Vector3(6.5, 2, 0);
			light.Range = range;
		}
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
		settings.SetVertexShader("Assets/Shaders/Basic.hlsl", "VSMain");
		settings.SetPixelShader("Assets/Shaders/Basic.hlsl", "PSMain");
		settings.SetRenderTargetFormats(mRTFormat, DXGI_FORMAT_D32_FLOAT);
		settings.SetName("PSO Standard");
		mPSOStandard = new PipelineState(mDevice, settings);

		settings.SetVertexShader("", "");
		settings.SetMeshShader("Assets/Shaders/Basic.hlsl", "MSMain");
		settings.SetName("PSO Mesh");
		mPSOMesh = new PipelineState(mDevice, settings);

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
	delete mFreeFlightMan;
	delete mOrbitMan;
}

void ClusteredForwardApp::Update()
{
	NCR_PROFILE_CPU_SCOPE("Update");

	static bool sShowCameraSettings = false;
	static bool sShowOrbitSettings = false;
	static bool sShowFreeFlightSettings = false;

	if (ImGui::BeginMainMenuBar())
	{
		if (ImGui::BeginMenu("File"))
		{
			if (ImGui::MenuItem("Profiler", "Ctrl+P")) {}
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("Edit"))
		{
			if (ImGui::MenuItem("Undo", "Ctrl+Z")) {}
			if (ImGui::MenuItem("Redo", "Ctrl+Y", false, false)) {} // Disabled item
			ImGui::Separator();
			if (ImGui::MenuItem("Cut", "Ctrl+X")) {}
			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Camera"))
		{
			ImGui::MenuItem("Camera Settings", nullptr, &sShowCameraSettings);

			ImGui::Separator();

			ImGui::MenuItem("Orbit", nullptr, &sShowOrbitSettings);
			ImGui::MenuItem("Free Flight", nullptr, &sShowFreeFlightSettings);

			ImGui::EndMenu();
		}

		ImGui::EndMainMenuBar();
	}

	if (sShowCameraSettings)
		mMainView.Camera.DrawUI();

	if (sShowOrbitSettings)
		mOrbitMan->DrawUI();

	if (sShowFreeFlightSettings)
		mFreeFlightMan->DrawUI();

	ImGui::Begin("Settings");
	if (ImGui::CollapsingHeader("Rendering"))
	{
		ImGui::BeginDisabled();
		// TODO: Using the standard pipeline causes a crash for now
		ImGui::Checkbox("Use Mesh Shaders", (bool*)(&mUseMeshShaders));
		ImGui::EndDisabled();
		ImGui::Checkbox("Enable Normal Maps", (bool*)(&mMainPassConstants.EnableNormalMaps));
		ImGui::Checkbox("Enable Froxel Visualization", (bool*)(&mMainPassConstants.EnableFroxelViz));

		ImGui::Checkbox("Fast SRGB", &mFastSRGB);
		ImGui::SliderFloat("Exposure", &mExposure, 0.0f, 7.0f);
	}
	if (ImGui::CollapsingHeader("Shading"))
	{
	}
	if (ImGui::CollapsingHeader("Atmosphere"))
	{
		ImGui::SliderFloat("Sun Azimuth", &mSunAzimuth, 0.0f, 360.0f);
		ImGui::SliderFloat("Sun Elevation", &mSunElevation, -90.0f, 90.0f);

		mWorld.Sunlight.Direction = GetSunDirection();
		ImGui::ColorEdit3("Sun Color", &mWorld.Sunlight.Color.x);
		ImGui::DragFloat("Sun Intensity", &mWorld.Sunlight.Intensity, 0.1f, 0.0f, 100.0f, "%.1f");
	}
	ImGui::End();

	// if (mKeyboard.IsKeyDown(EKey::Alt))
	// 	mOrbitMan->Update(mKeyboard, mMouse, Time::DeltaTime());
	// mOrbitMan->SetCameraWorldMatrix(mMainView.Camera);

	if (mMouse.IsButtonDown(EMouseButton::Right))
		mFreeFlightMan->Update(mKeyboard, mMouse, Time::DeltaTime());
	mFreeFlightMan->SetCameraWorldMatrix(mMainView.Camera);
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

		// This should only be done when we resize the screen (or other parameters change like the near plane).
		// However for simplicity and benchmarking we do it always.
		// TODO: Do not do this every frame.
		mFroxelizer.FroxelizeFrustum(*context, mFrameContext);

		mFroxelizer.AssignLightsToFroxels(*context, mFrameContext);

		// Render Opaque
		{
			NCR_PROFILE_GPU_SCOPE("Render Opaque", *context);

			// Render scene
			context->AddBarrier(mRenderTarget, D3D12_RESOURCE_STATE_RENDER_TARGET);

			RenderPassSettings render_pass(mRenderTarget, ERenderPassColorFlags::Clear, mDepthBuffer, ERenderPassDepthFlags::ClearDepth);
			context->BeginRenderPass(render_pass);

			context->SetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

			context->SetGraphicsRootSignature(mRootSignature);

			mMainPassConstants.FroxelGridDim = mFroxelizer.GetFroxelGridDim();
			mMainPassConstants.FroxelSize = mFroxelizer.GetFroxelScreenSize();
			mMainPassConstants.FroxelGridParams = mFroxelizer.GetFroxelGridParams();
			mMainPassConstants.FroxelLightIndicesSRV = mFroxelizer.GetLightIndexBufferSRV();
			mMainPassConstants.FroxelLightCountSRV = mFroxelizer.GetFroxelLightCountsSRV();
			context->SetRootCBV(ResourceBinding::PerPass, mMainPassConstants);

			mMainView.BindViewConstants(*context);
			mFrameContext.BindFrameConstants(*context);

			context->SetPipelineState(mUseMeshShaders ? mPSOMesh->Get() : mPSOStandard->Get());

			for (const Renderable& r : mRenderables)
			{
				const Mesh* mesh = r.Mesh;
				context->SetRootCBV(ResourceBinding::PerInstance, r.InstanceId);

				if (mUseMeshShaders)
				{
					context->DispatchMesh(mesh->NumMeshlets, 1, 1);
				}
				else
				{
					D3D12_INDEX_BUFFER_VIEW view;
					view.BufferLocation = mesh->Indices.Address;
					view.Format = mesh->Indices.Format;
					view.SizeInBytes = mesh->Indices.NumElements * sizeof(uint32_t); // Indices are uint32
					context->SetIndexBuffer(view);

					context->DrawIndexedInstanced(mesh->Indices.NumElements, 1, 0, 0, 0);
				}
			}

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
				uint32_t FastSRGB;
			} constants;
			constants.InputSRV = mRenderTarget->GetSRV();
			constants.OutputUAV = mCompositeTarget->GetUAV();
			constants.Exposure = mExposure;
			constants.FastSRGB = mFastSRGB;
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
	mDevice->SubmitContextWork(context);
}

void ClusteredForwardApp::AfterResize()
{
	uint32_t width = mWindow.GetWidth();
	uint32_t height = mWindow.GetHeight();

	mMainView.Resize(width, height);
	CreateRenderTargets(width, height);

	mFroxelizer.Update();
}

void ClusteredForwardApp::CreateRenderTargets(uint32_t inWidth, uint32_t inHeight)
{
	mRenderTarget = mDevice->CreateTexture(
		TextureSettings::Create2D(inWidth, inHeight, mRTFormat[0], 1, ETextureFlags::RenderTarget | ETextureFlags::ShaderResource,
			Color(0.0075f, 0.0086f, 0.4179f)), "Main Target");

	mDepthBuffer = mDevice->CreateTexture(
		TextureSettings::Create2D(inWidth, inHeight, DXGI_FORMAT_D32_FLOAT, 1, ETextureFlags::DepthStencil, TextureClearValue(1.0f, 0)),
		"Main Depth Buffer");

	DXGI_FORMAT format = mDevice->GetSwapChain()->cBackBufferFormat;
	mCompositeTarget = mDevice->CreateTexture(
		TextureSettings::Create2D(inWidth, inHeight, format, 1, ETextureFlags::UnorderedAccess), "Composite Target");
}

void ClusteredForwardApp::UploadWorldData(CommandContext& inContext)
{
	auto UploadBufferData = [&](const void* inSource, uint32_t inStride, uint32_t inNumElements, Ref<Buffer>& inTarget, const char* inName)
		{
			if (inNumElements == 0)
				return;

			if (inTarget == nullptr)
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

ENTRY_POINT(ClusteredForwardApp)
