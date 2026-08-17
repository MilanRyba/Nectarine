#include "Nectarine/Pch.h"
#include "FirstTriangle.h"

#include "Nectarine/Core/Timer.h"
#include "Nectarine/Core/Profiler.h"
#include "Nectarine/RHI/Context.h"
#include "Nectarine/Graphics/ImGuiHelper.h"

#include "DirectXMath.h"
#include "DirectXColors.h"

#include <imgui.h>

FirstTriangleApp::FirstTriangleApp()
{
}

FirstTriangleApp::~FirstTriangleApp()
{
}

void FirstTriangleApp::Initialize()
{
	using namespace DirectX;
	auto device = mDevice->GetDevice();

	int width = mWindow.GetWidth();
	int height = mWindow.GetHeight();
	float aspect_ratio = (float)width / height;
	mCamera.Initialize(aspect_ratio, 45.0f, 0.1f, 1000.0f);
	mCamera.SetPosition(Vector3(0.0f, 1.25f, -10.0f));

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

	CreateRenderTargets();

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

void FirstTriangleApp::Shutdown()
{
}

void FirstTriangleApp::Update()
{
	PROFILE_CPU_SCOPE("Update");

	mCamera.Update(mKeyboard, mMouse, Time::DeltaTime());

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

	using namespace DirectX;

	{
		PROFILE_CPU_SCOPE("Update pass constants");

		// Update pass constants for this frame
		mPassConstants.ViewProj = mCamera.GetViewProjectionMatrix();
		mPassConstants.CameraPosition = mCamera.GetPosition();
		mPassConstants.Lights[0].Direction = Math::SphericalToCartesian(XMConvertToRadians(mSunAzimuth), XMConvertToRadians(mSunElevation));
	}
}

void FirstTriangleApp::Render()
{
	PROFILE_CPU_SCOPE("Render");

	// Testing if the result from profiler is correct
	uint64_t start = 0;
	QueryPerformanceCounter((LARGE_INTEGER*)&start);

	// Get new command context, ready for recording commands
	CommandContext* context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);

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

	{
		PROFILE_CPU_SCOPE("Render Opaque Render Items");

		for (auto ri : mOpaqueRenderItems)
		{
			context->SetRootCBV(MainPass_ObjectCBV, ri->ObjectCB);

			SubmeshGeometry& submesh = ri->Submesh;
			context->DrawIndexedInstanced(submesh.IndexCount, 1, submesh.StartIndexLocation, submesh.BaseVertexLocation, 0);
		}
	}

	// Render ImGui - this should be a separate render pass but for now we can render it alongside the scene
	ImGuiHelper::Render(context->GetCommandList());

	context->EndRenderPass();

	//====== Compositing ============================================================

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

	const uint32_t num_thread_groups = 16;
	uint32_t num_threads_x = (mCompositeTarget->GetWidth() + num_thread_groups - 1) / (num_thread_groups);
	uint32_t num_threads_y = (mCompositeTarget->GetHeight() + num_thread_groups - 1) / (num_thread_groups);
	context->Dispatch(num_threads_x, num_threads_y);

	//====== Copying into back buffer ============================================================

	Texture* back_buffer = mDevice->GetSwapChain()->GetCurrentBackBuffer();

	context->AddBarrier(mCompositeTarget, D3D12_RESOURCE_STATE_COPY_SOURCE);
	context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_COPY_DEST);

	context->CopyResource(back_buffer, mCompositeTarget);

	context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_PRESENT);
	context->FlushBarriers();

	// Submit the context on the appropriate queue
	mDevice->SubmitContextWork(context);

	uint64_t end = 0;
	QueryPerformanceCounter((LARGE_INTEGER*)&end);

	uint64_t frequency = 0;
	QueryPerformanceFrequency((LARGE_INTEGER*)&frequency);
	const float TicksToMs = 1000.0f / frequency;

	NCR_INFO("{:.3f} ms", (float)(end - start) * TicksToMs);
}

void FirstTriangleApp::AfterResize()
{
	float width = mWindow.GetWidth();
	float height = mWindow.GetHeight();

	mCamera.SetAspectRatio(width / height);
	CreateRenderTargets();
}

void FirstTriangleApp::CreateRenderTargets()
{
	int width = mWindow.GetWidth();
	int height = mWindow.GetHeight();

	DXGI_FORMAT format = mDevice->GetSwapChain()->cBackBufferFormat;
	mRenderTarget = mDevice->CreateTexture(
		TextureSettings::Create2D(width, height, format, 1, ETextureFlags::RenderTarget | ETextureFlags::ShaderResource, 
			Color(0.0075f, 0.0086f, 0.4179f)), "Main Target");

	mDepthBuffer = mDevice->CreateTexture(
		TextureSettings::Create2D(width, height, DXGI_FORMAT_D32_FLOAT, 1, ETextureFlags::DepthStencil, TextureClearValue(1.0f, 0)), 
		"Main Depth Buffer");

	mCompositeTarget = mDevice->CreateTexture(
		TextureSettings::Create2D(width, height, format, 1, ETextureFlags::UnorderedAccess), "Composite Target");
}

void FirstTriangleApp::CreateShapeGeometry()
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

void FirstTriangleApp::CreateRenderItems()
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
