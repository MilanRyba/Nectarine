#include "Pch.h"
#include "FirstTriangle.h"

#include "Nectarine/Core/Timer.h"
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
		CD3DX12_ROOT_PARAMETER root_params[NumMainPassRootParameters] = {};
		root_params[MainPass_ObjectCBV].InitAsConstantBufferView(0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
		root_params[MainPass_PassCBV].InitAsConstantBufferView(1, 0, D3D12_SHADER_VISIBILITY_ALL);

		D3D12_STATIC_SAMPLER_DESC static_samplers[1] = {};
		static_samplers[0].Filter = D3D12_FILTER_ANISOTROPIC;
		static_samplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		static_samplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		static_samplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		static_samplers[0].MipLODBias = 0.0f;
		static_samplers[0].MaxAnisotropy = 8;
		static_samplers[0].ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
		static_samplers[0].BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_BLACK;
		static_samplers[0].MinLOD = 0.0f;
		static_samplers[0].MaxLOD = FLT_MAX;
		static_samplers[0].ShaderRegister = 0;
		static_samplers[0].RegisterSpace = 0;
		static_samplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

		// TODO: Use root signature 1.1
		CD3DX12_ROOT_SIGNATURE_DESC root_sig_desc(NumMainPassRootParameters, root_params, 1, static_samplers, 
			D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT | D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);
		ComPtr<ID3DBlob> serialized_root_sig = nullptr;
		ComPtr<ID3DBlob> error_blob = nullptr;
		HRESULT hr = D3D12SerializeRootSignature(&root_sig_desc, D3D_ROOT_SIGNATURE_VERSION_1, &serialized_root_sig, &error_blob);

		if (error_blob)
			NCR_ERROR((char*)error_blob->GetBufferPointer());
		NCR_DX12(hr);

		NCR_DX12(device->CreateRootSignature(
			0, serialized_root_sig->GetBufferPointer(), serialized_root_sig->GetBufferSize(), IID_PPV_ARGS(&mRootSignature)));
	}

	// Compile shaders
	{
		mVSByteCode = mDevice->CompileShader("Shaders/Basic.hlsl", "BasicVS", EShaderType::Vertex);
		mPSByteCode = mDevice->CompileShader("Shaders/Basic.hlsl", "BasicPS", EShaderType::Pixel);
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
		desc.pRootSignature = mRootSignature.Get();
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
	}

	CreateRenderTargets();

	mTexture = mDevice->CreateTextureFromFile("Textures/Grid.png", "Grid Texture", true);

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
	mCamera.Update(mKeyboard, mMouse, Time::DeltaTime());

	ImGui::Begin("Settings");

	ImGui::Checkbox("Wireframe", (bool*)(&mWireframe));

	ImGui::ColorEdit3("Ambient Light", &mPassConstants.AmbientLight.x);

	ImGui::SliderFloat("Sun Azimuth", &mSunAzimuth, 0.0f, 360.0f);
	ImGui::SliderFloat("Sun Elevation", &mSunElevation, -90.0f, 90.0f);
	ImGui::ColorEdit3("Sun Color", &mPassConstants.Lights[0].Color.x);
	ImGui::DragFloat("Sun Intensity", &mPassConstants.Lights[0].Intensity, 0.1f, 0.0f, 100.0f, "%.1f");

	ImGui::End();

	using namespace DirectX;

	// Update pass constants for this frame
	mPassConstants.ViewProj = mCamera.GetViewProjectionMatrix();
	mPassConstants.CameraPosition = mCamera.GetPosition();
	mPassConstants.Lights[0].Direction = Math::SphericalToCartesian(XMConvertToRadians(mSunAzimuth), XMConvertToRadians(mSunElevation));
}

void FirstTriangleApp::Render()
{
	// Get new command context, ready for recording commands
	CommandContext* context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);

	// Render scene
	context->AddBarrier(mRenderTarget, D3D12_RESOURCE_STATE_RENDER_TARGET);

	RenderPassSettings render_pass(mRenderTarget, ERenderPassColorFlags::Clear, mDepthBuffer, ERenderPassDepthFlags::ClearDepth);
	context->BeginRenderPass(render_pass);

	context->SetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	context->SetVertexBuffers(mVertexBuffer->GetVertexBufferView());
	context->SetIndexBuffer(mIndexBuffer->GetIndexBufferView());

	context->SetRootSignature(mRootSignature.Get());
	context->SetRootCBV(MainPass_PassCBV, mPassConstants);

	// Draw all opaque render items
	context->SetPipelineState(mWireframe ? mPSOWireframe.Get() : mPSOSolid.Get());

	for (auto ri : mOpaqueRenderItems)
	{
		context->SetRootCBV(MainPass_ObjectCBV, ri->ObjectCB);

		SubmeshGeometry& submesh = ri->Submesh;
		context->DrawIndexedInstanced(submesh.IndexCount, 1, submesh.StartIndexLocation, submesh.BaseVertexLocation, 0);
	}

	// Render ImGui - this should be a separate render pass but for now we can render it alongside the scene
	ImGuiHelper::Render(context->GetCommandList());

	context->EndRenderPass();

	Texture* back_buffer = mDevice->GetSwapChain()->GetCurrentBackBuffer();

	context->AddBarrier(mRenderTarget, D3D12_RESOURCE_STATE_COPY_SOURCE);
	context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_COPY_DEST);

	context->CopyResource(back_buffer, mRenderTarget);

	context->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_PRESENT);
	context->FlushBarriers();

	// Submit the context on the appropriate queue
	mDevice->SubmitContextWork(context);



	// TODO: TEST IF THE CURRENT CONTEXT IS STILL 'VALID', CAN WE RECORD COMMANDS
	// TRY TO ALLOCATE NEW COMMAND CONTEXT AND SEE IF THEY ARE THE SAME (AFTER THE CALL TO SUBMISSION)
}

void FirstTriangleApp::AfterResize()
{
	CreateRenderTargets();
}

void FirstTriangleApp::CreateRenderTargets()
{
	int width = mWindow.GetWidth();
	int height = mWindow.GetHeight();

	DXGI_FORMAT format = mDevice->GetSwapChain()->cBackBufferFormat;
	mRenderTarget = mDevice->CreateTexture(
		TextureSettings::Create2D(width, height, format, 1, ETextureFlags::RenderTarget, Color(0.082f, 0.09f, 0.678f, 1.0f)), "Main Target");

	mDepthBuffer = mDevice->CreateTexture(
		TextureSettings::Create2D(width, height, DXGI_FORMAT_D32_FLOAT, 1, ETextureFlags::DepthStencil, TextureClearValue(1.0f, 0)), 
		"Main Depth Buffer");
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
