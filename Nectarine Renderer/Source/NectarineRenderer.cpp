#include "Nectarine/Pch.h"
#include "Nectarine/Core/EntryPoint.h"
#include "NectarineRenderer.h"

#include "Nectarine/Core/Timer.h"
#include "Nectarine/Core/Profiler.h"
#include "Nectarine/RHI/Context.h"

#include "DirectXMath.h"
#include "DirectXColors.h"

#include <imgui.h>

#include "tiny_obj_loader.h"

NectarineRenderer::NectarineRenderer()
{
}

NectarineRenderer::~NectarineRenderer()
{
}

void NectarineRenderer::Initialize()
{
	tinyobj::ObjReader reader;

	// if (!reader.ParseFromFile("Masemeno Nasaku"))
	// {
	// 	if (!reader.Error().empty())
	// 	{
	// 		NCR_ERROR("TinyObjReader: {}", reader.Error());
	// 	}
	// 	exit(1);
	// }

	using namespace DirectX;
	auto device = mDevice->GetDevice();

	int width = mWindow.GetWidth();
	int height = mWindow.GetHeight();
	float aspect = (float)width / height;

	mCamera = new Camera;
	mCamera->SetProjection(45, aspect, 0.1f, 1000.0f);

	ManipulatorSettings man;
	man.Position = Vector3(0.0f, 1.25f, -10.0f);
	mFreeFlightMan = new FreeFlightManipulator(man);

	OrbitSettings orbit;
	orbit.Position = Vector3(0.0f, 1.25f, -10.0f);
	mOrbitMan = new OrbitManipulator(orbit);

	CreateShapeGeometry();
	CreateRenderItems();

	// Create root signature
	{
		mRootSignature = new RootSignature(mDevice);
		mRootSignature->AddRootCBV(0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
		mRootSignature->AddRootCBV(1, 0, D3D12_SHADER_VISIBILITY_ALL);
		mRootSignature->Bake("Main Root Signature", D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

		mCompositeRS = new RootSignature(mDevice);
		mCompositeRS->AddRootCBV(0, 0);
		mCompositeRS->Bake("Composite RS");
	}

	// Compile shaders
	{
		mVSByteCode = mDevice->CompileShader("Assets/Shaders/Basic.hlsl", "BasicVS", EShaderType::Vertex);
		mPSByteCode = mDevice->CompileShader("Assets/Shaders/Basic.hlsl", "BasicPS", EShaderType::Pixel);
	}

	// Create pipeline state
	{
		std::array<D3D12_INPUT_ELEMENT_DESC, 4> elements;
		elements[0] = { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
		elements[1] = { "UV", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0, };
		elements[2] = { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0, };
		elements[3] = { "TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 32, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0, };

		D3D12_INPUT_LAYOUT_DESC layout_desc = {};
		layout_desc.pInputElementDescs = elements.data();
		layout_desc.NumElements = static_cast<uint32_t>(elements.size());

		D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
		desc.InputLayout = layout_desc;
		desc.pRootSignature = mRootSignature->GetRootSignature();
		desc.VS = { reinterpret_cast<uint8_t*>(mVSByteCode->GetBufferPointer()), mVSByteCode->GetBufferSize() };
		desc.PS = { reinterpret_cast<uint8_t*>(mPSByteCode->GetBufferPointer()), mPSByteCode->GetBufferSize() };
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
		NCR_DX12(device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&mPSOSolid)));
		NCR_DX12(mPSOSolid->SetName(L"Pipeline State Opaque"));

		desc.RasterizerState.FillMode = D3D12_FILL_MODE_WIREFRAME;
		NCR_DX12(device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&mPSOWireframe)));
		NCR_DX12(mPSOSolid->SetName(L"Pipeline State Wireframe"));


		D3D12_COMPUTE_PIPELINE_STATE_DESC compute_pso = {};
		ComPtr<ID3DBlob> compute_shader = mDevice->CompileShader("Assets/Shaders/Composite.hlsl", "CSMain", EShaderType::Compute);
		compute_pso.CS = { reinterpret_cast<uint8_t*>(compute_shader->GetBufferPointer()), compute_shader->GetBufferSize() };
		compute_pso.pRootSignature = mCompositeRS->GetRootSignature();
		compute_pso.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
		NCR_DX12(device->CreateComputePipelineState(&compute_pso, IID_PPV_ARGS(&mCompositePSO)));
		NCR_DX12(mCompositePSO->SetName(L"Composite PSO"));
	}

	mTexture = mDevice->CreateTextureFromFile("Assets/Textures/Grid.png", "Grid Texture", true);

	mPassConstants.AmbientLight = Vector3(0.2f);
	mPassConstants.NumLights = 1;
	mPassConstants.Lights[0].Type = 0; // Directional
	mPassConstants.Lights[0].Direction = Vector3(1.0f, 1.0f, -1.0f);
	mPassConstants.Lights[0].Direction.Normalize();
	mPassConstants.Lights[0].Color = Colors::Lavender;
	mPassConstants.Lights[0].Intensity = 1.0f;
	mPassConstants.GridTexureSRV = mTexture->GetSRV();
}

void NectarineRenderer::Shutdown()
{
	delete mCamera;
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
		mCamera->DrawUI();

	if (sShowOrbitSettings)
		mOrbitMan->DrawUI();

	if (sShowFreeFlightSettings)
		mFreeFlightMan->DrawUI();

	ImGui::Begin("Settings");

	ImGui::Checkbox("Wireframe", (bool*)(&mWireframe));

	ImGui::ColorEdit3("Ambient Light", &mPassConstants.AmbientLight.x);

	ImGui::SliderFloat("Sun Azimuth", &mSunAzimuth, 0.0f, 360.0f);
	ImGui::SliderFloat("Sun Elevation", &mSunElevation, -90.0f, 90.0f);
	ImGui::ColorEdit3("Sun Color", &mPassConstants.Lights[0].Color.x);
	ImGui::DragFloat("Sun Intensity", &mPassConstants.Lights[0].Intensity, 0.1f, 0.0f, 100.0f, "%.1f");

	ImGui::Separator();

	ImGui::ColorEdit3("Tint", &mTintColor.x);
	ImGui::Checkbox("Fast SRGB", &mFastSRGB);

	ImGui::End();

	if (mKeyboard.IsKeyDown(EKey::Alt))
		mOrbitMan->Update(mKeyboard, mMouse, Time::DeltaTime());
	mOrbitMan->SetCameraWorldMatrix(mCamera);

	{
		using namespace DirectX;

		// Update pass constants for this frame
		mPassConstants.ViewProj = mCamera->GetViewMatrix() * mCamera->GetProjectionMatrix();
		mPassConstants.CameraPosition = mCamera->GetPosition();
		mPassConstants.Lights[0].Direction = Math::SphericalToCartesian(XMConvertToRadians(mSunAzimuth), XMConvertToRadians(mSunElevation));
	}
}

void NectarineRenderer::Render()
{
	NCR_PROFILE_CPU_SCOPE("Render");

	// Get new command context, ready for recording commands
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
			context->SetVertexBuffers(mVertexBuffer->GetVertexBufferView());
			context->SetIndexBuffer(mIndexBuffer->GetIndexBufferView());

			context->SetGraphicsRootSignature(mRootSignature);
			context->SetRootCBV(MainPass_PassCBV, mPassConstants);

			// Draw all opaque render items
			context->SetPipelineState(mWireframe ? mPSOWireframe.Get() : mPSOSolid.Get());

			for (auto ri : mOpaqueRenderItems)
			{
				context->SetRootCBV(MainPass_ObjectCBV, ri->ObjectCB);

				SubmeshGeometry& submesh = ri->Submesh;
				context->DrawIndexedInstanced(submesh.IndexCount, 1, submesh.StartIndexLocation, submesh.BaseVertexLocation, 0);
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
	float width = mWindow.GetWidth();
	float height = mWindow.GetHeight();

	mCamera->SetAspect(width / height);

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

ENTRY_POINT(NectarineRenderer)
