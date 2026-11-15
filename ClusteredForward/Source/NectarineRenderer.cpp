#include "Nectarine/Pch.h"
#include "NectarineRenderer.h"

#include "Nectarine/Core/Timer.h"
#include "Nectarine/Core/Profiler.h"
#include "Nectarine/RHI/Context.h"

#include "DirectXMath.h"
#include "DirectXColors.h"

#include "MeshLoader.h"

#include <imgui.h>

NectarineRenderer::NectarineRenderer()
{
}

NectarineRenderer::~NectarineRenderer()
{
}

void NectarineRenderer::Initialize()
{
	using namespace DirectX;
	auto device = mDevice->GetDevice();

	int width = mWindow.GetWidth();
	int height = mWindow.GetHeight();
	float aspect = (float)width / height;

	{
		mMainView.Camera.SetProjection(45, aspect, 0.1f, 1000.0f);

		ManipulatorSettings man;
		man.Position = Vector3(0.0f, 1.25f, -10.0f);
		mFreeFlightMan = new FreeFlightManipulator(man);

		OrbitSettings orbit;
		orbit.Position = Vector3(0.0f, 1.25f, -10.0f);
		mOrbitMan = new OrbitManipulator(orbit);
	}

	// Load world
	mWorld = {};
	{
		MeshLoader loader(mDevice, mWorld);
		loader.Load("Assets/Models/bunny/bunny.obj");
	}
	mWorld.Textures.push_back(mDevice->CreateTextureFromFile("Assets/Textures/Grid.png", "Grid Texture", true));

	mWorld.Sunlight.Type = LightType::Directional;
	mWorld.Sunlight.Direction = Vector3(1.0f, 1.0f, -1.0f);
	mWorld.Sunlight.Direction.Normalize();
	mWorld.Sunlight.Color = Colors::Lavender;
	mWorld.Sunlight.Intensity = 1.0f;

	// Create root signature
	{
		mRootSignature = new RootSignature(mDevice);
		mRootSignature->AddRootCBV(0, 0); // Per instance
		mRootSignature->AddRootCBV(1, 0); // Per pass
		mRootSignature->AddRootSRV(2, 0); // Per view
		mRootSignature->Bake("Main Root Signature");

		mCompositeRS = new RootSignature(mDevice);
		mCompositeRS->AddRootCBV(0, 0);
		mCompositeRS->Bake("Composite RS");
	}

	// Compile shaders
	{
		mVSByteCode = mDevice->CompileShader("Assets/Shaders/Basic.hlsl", "VSMain", EShaderType::Vertex);
		mMSByteCode = mDevice->CompileShader("Assets/Shaders/Basic.hlsl", "MSMain", EShaderType::Mesh);
		mPSByteCode = mDevice->CompileShader("Assets/Shaders/Basic.hlsl", "PSMain", EShaderType::Pixel);
	}

	// Create pipeline state
	{
		{
			D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
			desc.pRootSignature = mRootSignature->GetRootSignature();
			desc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
			desc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
			desc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
			desc.SampleMask = UINT_MAX;
			desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
			desc.NumRenderTargets = 1;
			desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
			desc.SampleDesc.Count = 1;
			desc.SampleDesc.Quality = 0;
			desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;

			desc.VS = { reinterpret_cast<uint8_t*>(mVSByteCode->GetBufferPointer()), mVSByteCode->GetBufferSize() };
			desc.PS = { reinterpret_cast<uint8_t*>(mPSByteCode->GetBufferPointer()), mPSByteCode->GetBufferSize() };
			NCR_DX12(device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&mPSOStandard)));
			NCR_DX12(mPSOStandard->SetName(L"Pipeline State Standard"));
		}

		{
			D3DX12_MESH_SHADER_PIPELINE_STATE_DESC mesh_desc = {};
			mesh_desc.pRootSignature = mRootSignature->GetRootSignature();
			mesh_desc.MS = { reinterpret_cast<uint8_t*>(mMSByteCode->GetBufferPointer()), mMSByteCode->GetBufferSize() };
			mesh_desc.PS = { reinterpret_cast<uint8_t*>(mPSByteCode->GetBufferPointer()), mPSByteCode->GetBufferSize() };
			mesh_desc.NumRenderTargets = 1;
			mesh_desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
			mesh_desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
			mesh_desc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);    // CW front; cull back
			mesh_desc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);         // Opaque
			mesh_desc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT); // Less-equal depth test w/ writes; no stencil
			mesh_desc.SampleMask = UINT_MAX;
			mesh_desc.SampleDesc = DefaultSampleDesc();

			auto pso_stream = CD3DX12_PIPELINE_MESH_STATE_STREAM(mesh_desc);

			D3D12_PIPELINE_STATE_STREAM_DESC stream_desc;
			stream_desc.pPipelineStateSubobjectStream = &pso_stream;
			stream_desc.SizeInBytes = sizeof(pso_stream);

			NCR_DX12(device->CreatePipelineState(&stream_desc, IID_PPV_ARGS(&mPSOMesh)));
			NCR_DX12(mPSOMesh->SetName(L"Pipeline State Mesh"));
		}

		D3D12_COMPUTE_PIPELINE_STATE_DESC compute_pso = {};
		ComPtr<ID3DBlob> compute_shader = mDevice->CompileShader("Assets/Shaders/Composite.hlsl", "CSMain", EShaderType::Compute);
		compute_pso.CS = { reinterpret_cast<uint8_t*>(compute_shader->GetBufferPointer()), compute_shader->GetBufferSize() };
		compute_pso.pRootSignature = mCompositeRS->GetRootSignature();
		compute_pso.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
		NCR_DX12(device->CreateComputePipelineState(&compute_pso, IID_PPV_ARGS(&mCompositePSO)));
		NCR_DX12(mCompositePSO->SetName(L"Composite PSO"));
	}

	mPassConstants.AmbientLight = Vector3(0.2f);
	mPassConstants.NumLights = 1;
	mPassConstants.GridTexureSRV = mWorld.Textures[0]->GetSRV();
}

void NectarineRenderer::Shutdown()
{
	delete mFreeFlightMan;
	delete mOrbitMan;
}

void NectarineRenderer::Update()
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
			if (ImGui::MenuItem("Copy", "Ctrl+C")) {}
			if (ImGui::MenuItem("Paste", "Ctrl+V")) {}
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

	ImGui::Checkbox("Wireframe", (bool*)(&mWireframe));

	ImGui::ColorEdit3("Ambient Light", &mPassConstants.AmbientLight.x);

	if (ImGui::CollapsingHeader("Atmosphere"))
	{
		ImGui::SliderFloat("Sun Azimuth", &mSunAzimuth, 0.0f, 360.0f);
		ImGui::SliderFloat("Sun Elevation", &mSunElevation, -90.0f, 90.0f);

		using namespace DirectX;
		mWorld.Sunlight.Direction = Math::SphericalToCartesian(XMConvertToRadians(mSunAzimuth), XMConvertToRadians(mSunElevation));
		ImGui::ColorEdit3("Sun Color", &mWorld.Sunlight.Color.x);
		ImGui::DragFloat("Sun Intensity", &mWorld.Sunlight.Intensity, 0.1f, 0.0f, 100.0f, "%.1f");
	}

	ImGui::ColorEdit3("Tint", &mTintColor.x);
	ImGui::Checkbox("Fast SRGB", &mFastSRGB);

	ImGui::End();

	if (mKeyboard.IsKeyDown(EKey::Alt))
		mOrbitMan->Update(mKeyboard, mMouse, Time::DeltaTime());
	mOrbitMan->SetCameraWorldMatrix(mMainView.Camera);
}

void NectarineRenderer::Render()
{
	NCR_PROFILE_CPU_SCOPE("Render");

	{
		CommandContext* context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);
		UploadWorldData(*context);
		UploadViewConstants(*context, mMainView);
		mDevice->SubmitContextWork(context);
	}

	CommandContext* context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);

	{
		NCR_PROFILE_GPU_SCOPE("GPU Frame", *context);

		{
			NCR_PROFILE_GPU_SCOPE("Render Opaque RI", *context);

			// Render scene
			context->AddBarrier(mRenderTarget, D3D12_RESOURCE_STATE_RENDER_TARGET);

			RenderPassSettings render_pass(mRenderTarget, ERenderPassColorFlags::Clear, mDepthBuffer, ERenderPassDepthFlags::ClearDepth);
			context->BeginRenderPass(render_pass);

			context->SetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

			context->SetGraphicsRootSignature(mRootSignature);

			mPassConstants.NumLights = mLightBuffer->GetSettings().NumElements();
			context->SetRootCBV(MainPass_PerPass, mPassConstants);
			context->SetRootSRV(MainPass_PerView, mMainView.ViewBuffer->GetGPUAddress());

			// Draw all opaque render items
			context->SetPipelineState(mWireframe ? mPSOWireframe.Get() : mPSOSolid.Get());

			for (const Mesh& mesh : mWorld.Meshes)
			{
				context->SetRootCBV(MainPass_PerInstance, 0);
				if (mUseMeshShaders)
				{
					context->DispatchMesh();
				}
				else
				{
					D3D12_INDEX_BUFFER_VIEW view;
					view.BufferLocation = mesh.Indices.Address;
					view.Format = mesh.Indices.Format; // ??
					view.SizeInBytes = mesh.Indices.NumElements * sizeof(uint32_t); // Indices are uint32
					context->SetIndexBuffer(view);

					context->DrawIndexedInstanced(mesh.Indices.NumElements, 1, 0, 0, 0);
				}
			}
		}

		context->EndRenderPass();

		//====== Compositing ============================================================
		{
			NCR_PROFILE_GPU_SCOPE("Composite", *context);

			context->AddBarrier(mRenderTarget, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
			context->AddBarrier(mCompositeTarget, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

			context->SetPipelineState(mCompositePSO.Get());
			context->SetComputeRootSignature(mCompositeRS);

			struct CompositeConstants
			{
				Vector4 TintColor;

				uint32_t InputSRV;
				uint32_t OutputUAV;
				uint32_t FastSRGB;
			} constants;
			constants.TintColor = mTintColor;
			constants.InputSRV = mRenderTarget->GetSRV();
			constants.OutputUAV = mCompositeTarget->GetUAV();
			constants.FastSRGB = mFastSRGB;
			context->SetRootCBV(0, constants);

			context->Dispatch(Math::NumberOfThreadGroups(mCompositeTarget->GetWidth(), 16, mCompositeTarget->GetHeight(), 16));
		}

		//====== Copy into back buffer ============================================================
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

void NectarineRenderer::AfterResize()
{
	uint32_t width = mWindow.GetWidth();
	uint32_t height = mWindow.GetHeight();

	mMainView.Resize(width, height);
	CreateRenderTargets(width, height);
}

void NectarineRenderer::CreateRenderTargets(uint32_t inWidth, uint32_t inHeight)
{
	DXGI_FORMAT format = mDevice->GetSwapChain()->cBackBufferFormat;
	mRenderTarget = mDevice->CreateTexture(
		TextureSettings::Create2D(inWidth, inHeight, format, 1, ETextureFlags::RenderTarget | ETextureFlags::ShaderResource,
			Color(0.0075f, 0.0086f, 0.4179f)), "Main Target");

	mDepthBuffer = mDevice->CreateTexture(
		TextureSettings::Create2D(inWidth, inHeight, DXGI_FORMAT_D32_FLOAT, 1, ETextureFlags::DepthStencil, TextureClearValue(1.0f, 0)),
		"Main Depth Buffer");

	mCompositeTarget = mDevice->CreateTexture(
		TextureSettings::Create2D(inWidth, inHeight, format, 1, ETextureFlags::UnorderedAccess), "Composite Target");
}

void NectarineRenderer::UploadWorldData(CommandContext& inContext)
{
	auto UploadBufferData = [&](const void* inSource, uint32_t inStride, uint32_t inNumElements, Ref<Buffer>& inTarget, const char* inName)
		{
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

		{
			// TODO: Place instances inside world. Something akin the render items
			SharedWithShaders::InstanceData instance = instances.emplace_back();
			instance.LocalToWorld = Matrix::Identity;
			instance.MeshIdx = 0;
		}
		UploadBufferData(instances.data(), sizeof(SharedWithShaders::InstanceData), (uint32_t)instances.size(), mInstanceBuffer, "Instances Buffer");
	}

	// Meshes
	{
		std::vector<SharedWithShaders::MeshData> meshes;
		meshes.reserve(mWorld.Meshes.size());
		for (const Mesh& mesh : mWorld.Meshes)
		{
			SharedWithShaders::MeshData& mesh_data = meshes.emplace_back();
			mesh_data.DataBuffer = mesh.Buffer->GetSRV();
			mesh_data.PositionsOffset = mesh.PositionsStream.Offset;
			mesh_data.NormalsOffset = mesh.NormalsStream.Offset;
			mesh_data.UVsOffset = mesh.UVsStream.Offset;
			mesh_data.IndicesOffset = mesh.Indices.Offset;

			mesh_data.MeshletsOffset = mesh.MeshletsLocation;
			mesh_data.MeshletVerticesOffset = mesh.MeshletVerticesLocation;
			mesh_data.MeshletTrianglesOffset = mesh.MeshletTrianglesLocation;
			mesh_data.MeshletCount = mesh.NumMeshlets;
		}
		UploadBufferData(meshes.data(), sizeof(SharedWithShaders::MeshData), (uint32_t)meshes.size(), mMeshBuffer, "Meshes Buffer");
	}

	// Lights
	{
		std::vector<SharedWithShaders::Light> lights;
		lights.reserve(mWorld.Lights.size() + 1);

		// Place sun light
		{
			SharedWithShaders::Light& light_data = lights.emplace_back();
			light_data.Intensity = mWorld.Sunlight.Intensity;
			light_data.Direction = mWorld.Sunlight.Direction;
			light_data.Color = mWorld.Sunlight.Color;
			light_data.Type = (uint32_t)mWorld.Sunlight.Type;
		}

		for (const Light& light : mWorld.Lights)
		{
			SharedWithShaders::Light& light_data = lights.emplace_back();
			light_data.Direction = light.Direction;
		}
		UploadBufferData(lights.data(), sizeof(SharedWithShaders::Light), (uint32_t)lights.size(), mLightBuffer, "Lights Buffer");
	}
}

void NectarineRenderer::UploadViewConstants(CommandContext& inContext, RenderView& inView)
{
	TempBuffer temp_buffer = inContext.AllocateTempBuffer(sizeof(SharedWithShaders::ViewConstants));
	SharedWithShaders::ViewConstants& constants = *static_cast<SharedWithShaders::ViewConstants*>(temp_buffer.MappedMemory);
	GetViewConstants(constants, inView);

	if (inView.ViewBuffer == nullptr)
	{
		BufferSettings settings = {
			.Size = sizeof(SharedWithShaders::ViewConstants),
			.ElementSize = sizeof(SharedWithShaders::ViewConstants)
		};
		inView.ViewBuffer = mDevice->CreateBuffer(settings, "View Constants");
	}
	inContext.CopyBuffer(inView.ViewBuffer, 0, temp_buffer.BackingResource, temp_buffer.Offset, temp_buffer.Size);
}

void NectarineRenderer::GetViewConstants(SharedWithShaders::ViewConstants& outConstants, const RenderView& inView)
{
	outConstants.WorldToView = inView.Camera.GetViewMatrix();
	outConstants.ViewToWorld = inView.Camera.GetWorldMatrix();
	outConstants.ViewToClip = inView.Camera.GetProjectionMatrix();
	outConstants.ClipToView = inView.Camera.GetProjectionMatrix().Invert();
	outConstants.WorldToClip = inView.Camera.GetViewProjectionMatrix();
	outConstants.ClipToWorld = inView.Camera.GetViewProjectionMatrix().Invert();

	outConstants.CameraPosition = inView.Camera.GetPosition();
	outConstants.ViewDimensions = Vector2(inView.ViewportDimensions);
	outConstants.ViewDimensionsInv = 1.0f / outConstants.ViewDimensions;

	outConstants.NearPlane = inView.Camera.GetNear();
	outConstants.FarPlane = inView.Camera.GetFar();

	outConstants.InstancesBuffer = mInstanceBuffer->GetSRV();
	outConstants.MeshesBuffer = mMeshBuffer->GetSRV();
	outConstants.LightsBuffer = mLightBuffer->GetSRV();
}

/*
void NectarineRenderer::CreateShapeGeometry()
{
	// Generate box and cylinder mesh data
	PrimitiveMeshData cube = PrimitiveMeshGenerator::CreateCube(2.0f, 1.0f, 2.0f, 1);
	// TODO: Subdivisions are really weird - 1x1 creates nothing and 2x2 is one face
	PrimitiveMeshData plane = PrimitiveMeshGenerator::CreatePlane(10.0f, 10.0f, 2, 2);
	PrimitiveMeshData cylinder = PrimitiveMeshGenerator::CreateCylinder(0.5f, 0.3f, 3.0f, 20, 20);

	PrimitiveMeshData composite_mesh;
	SubmeshGeometry cube_submesh = composite_mesh.AppendSubmesh(cube);
	SubmeshGeometry plane_submesh = composite_mesh.AppendSubmesh(plane);
	SubmeshGeometry cylinder_submesh = composite_mesh.AppendSubmesh(cylinder);

	// Store submeshes that will be stored in the buffer
	mSubmeshes["Cube"] = cube_submesh;
	mSubmeshes["Plane"] = plane_submesh;
	mSubmeshes["Cylinder"] = cylinder_submesh;

	// Create the buffer resources
	mVertexBuffer = mDevice->CreateBuffer(BufferSettings::CreateVertexBuffer(composite_mesh.Vertices.size(), 
		sizeof(PrimitiveMeshVertex)), "Vertex Buffer", composite_mesh.Vertices.data());

	BufferSettings idx_buffer_settings = {
			.Size = composite_mesh.Indices.size() * sizeof(uint32_t),
			.ElementSize = sizeof(uint32_t),
			.Format = DXGI_FORMAT_R32_UINT
	};
	mIndexBuffer = mDevice->CreateBuffer(idx_buffer_settings, "Index Buffer", composite_mesh.Indices.data());
}

void NectarineRenderer::CreateRenderItems()
{
	auto cube_ri = std::make_unique<RenderItem>();
	cube_ri->Submesh = mSubmeshes["Cube"];
	cube_ri->ObjectCB.World = Matrix::CreateTranslation(Vector3(0.0f, 0.5f, 0.0f));
	mAllRenderItems.push_back(std::move(cube_ri));

	auto floor_ri = std::make_unique<RenderItem>();
	floor_ri->Submesh = mSubmeshes["Plane"];
	mAllRenderItems.push_back(std::move(floor_ri));

	const float distance = 4.0f;
	const float height = 1.5f;

	auto cylinder_ri = std::make_unique<RenderItem>();
	cylinder_ri->Submesh = mSubmeshes["Cylinder"];
	cylinder_ri->ObjectCB.World = Matrix::CreateTranslation(Vector3(distance, height, distance));
	mAllRenderItems.push_back(std::move(cylinder_ri));

	cylinder_ri = std::make_unique<RenderItem>();
	cylinder_ri->Submesh = mSubmeshes["Cylinder"];
	cylinder_ri->ObjectCB.World = Matrix::CreateTranslation(Vector3(-distance, height, -distance));
	mAllRenderItems.push_back(std::move(cylinder_ri));

	cylinder_ri = std::make_unique<RenderItem>();
	cylinder_ri->Submesh = mSubmeshes["Cylinder"];
	cylinder_ri->ObjectCB.World = Matrix::CreateTranslation(Vector3(-distance, height, distance));
	mAllRenderItems.push_back(std::move(cylinder_ri));

	cylinder_ri = std::make_unique<RenderItem>();
	cylinder_ri->Submesh = mSubmeshes["Cylinder"];
	cylinder_ri->ObjectCB.World = Matrix::CreateTranslation(Vector3(distance, height, -distance));
	mAllRenderItems.push_back(std::move(cylinder_ri));

	// All the render items are opaque.
	for (auto& e : mAllRenderItems)
		mOpaqueRenderItems.push_back(e.get());
}
*/

ENTRY_POINT(NectarineRenderer)
