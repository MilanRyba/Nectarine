#pragma once

#include "Nectarine/Core/Application.h"
#include "Nectarine/Core/Delegates.h"

#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/Texture.h"
#include "Nectarine/RHI/RootSignature.h"

#include "Nectarine/Graphics/Camera/Camera.h"
#include "Nectarine/Graphics/Camera/FreeFlightManipulator.h"
#include "Nectarine/Graphics/Camera/OrbitManipulator.h"
#include "Nectarine/Graphics/PrimitiveGenerator.h"

#include "Assets/Shaders/SharedWithShaders.h"

#include "World.h"

enum MainPass_RootParameters
{
	MainPass_PerInstance = 0,
	MainPass_PerPass,
	MainPass_PerView,

	NumMainPassRootParameters
};

struct RenderView
{
	Camera Camera;
	Uint2 ViewportDimensions;
	Ref<Buffer> ViewBuffer; ///< GPU buffer that holds data for a view.

	void Resize(uint32_t inWidth, uint32_t inHeight)
	{
		Camera.SetAspect((float)inWidth / inHeight);
		ViewportDimensions = Uint2(inWidth, inHeight);
	}
};

struct PassConstants
{
	uint32_t GridTexureSRV;
	Vector3 AmbientLight = Vector3::Zero;
	uint32_t NumLights = 0;
};

class NectarineRenderer : public Application
{
public:
	NectarineRenderer();
	~NectarineRenderer();

private:
	void Initialize() override;
	void Shutdown() override;

	void Update() override;
	void Render() override;

	void AfterResize() override;

	void CreateRenderTargets(uint32_t inWidth, uint32_t inHeight);

	// void CreateShapeGeometry();
	// void CreateRenderItems();

	void ViewportResized(uint32_t inWidth, uint32_t inHeight);

	void UploadWorldData(CommandContext& inContext);

	/// Convert contents of a RenderView into ViewContents and copy them into a GPU buffer.
	void UploadViewConstants(CommandContext& inContext, RenderView& inView);
	void GetViewConstants(SharedWithShaders::ViewConstants& outConstants, const RenderView& inView);

	RenderView mMainView;
	FreeFlightManipulator* mFreeFlightMan;
	OrbitManipulator* mOrbitMan;

	World mWorld;
	Ref<Buffer> mInstanceBuffer;
	Ref<Buffer> mMeshBuffer;
	Ref<Buffer> mMaterialBuffer;
	Ref<Buffer> mLightBuffer;

	// Vertex and index buffer containing mesh geometries
	// Ref<Buffer> mVertexBuffer;
	// Ref<Buffer> mIndexBuffer;

	// Map of submeshes contained in the GPU buffers
	// std::unordered_map<std::string, SubmeshGeometry> mSubmeshes;

	// Container with all render items
	// std::vector<std::unique_ptr<RenderItem>> mAllRenderItems;

	// Render items sorted by PSO
	// std::vector<RenderItem*> mOpaqueRenderItems;
	// std::vector<RenderItem*> mTransparentRenderItems;

	Ref<RootSignature> mRootSignature;
	ComPtr<ID3D12PipelineState> mPSOStandard;
	ComPtr<ID3D12PipelineState> mPSOMesh;
	Ref<Texture> mRenderTarget;
	Ref<Texture> mDepthBuffer;

	Ref<RootSignature> mCompositeRS;
	ComPtr<ID3D12PipelineState> mCompositePSO;
	Ref<Texture> mCompositeTarget;

	Vector4 mTintColor = Vector4::One;

	// Use solid or wireframe rendering
	int mWireframe = 0;

	ComPtr<ID3DBlob> mVSByteCode;
	ComPtr<ID3DBlob> mMSByteCode;
	ComPtr<ID3DBlob> mPSByteCode;

	PassConstants mPassConstants;

	float mSunAzimuth = 0.0f;
	float mSunElevation = 45.0f;
	bool mFastSRGB = false;
	bool mUseMeshShaders = true;
};