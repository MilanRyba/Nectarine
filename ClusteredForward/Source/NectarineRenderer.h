#pragma once

#include "Nectarine/Core/Application.h"

#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/Texture.h"
#include "Nectarine/RHI/RootSignature.h"
#include "Nectarine/RHI/PipelineState.h"
#include "Nectarine/RHI/RHI.h"
#include "Nectarine/RHI/Device.h"

#include "Nectarine/Graphics/Camera/FreeFlightManipulator.h"
#include "Nectarine/Graphics/Camera/OrbitManipulator.h"

#include "Assets/Shaders/SharedWithShaders.h"

#include "World.h"

#include "GraphicsCommon.h"
#include "Froxelizer.h"

struct PassConstants
{
	uint32_t EnableNormalMaps = 1;
	int32_t VisibilityTerm = 0;
	int BRDF_DIFFUSE = 2;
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

	void UploadWorldData(CommandContext& inContext);

	/// Upload contents of the mMainView and FrameConstants into a GPU buffer.
	void UploadViewsAndFrameContext(CommandContext& inContext);

	Vector3 GetSunDirection() const;

	RenderView mMainView;
	FreeFlightManipulator* mFreeFlightMan;
	OrbitManipulator* mOrbitMan;

	World mWorld;
	Ref<Buffer> mInstanceBuffer;
	Ref<Buffer> mMeshBuffer;
	Ref<Buffer> mMaterialBuffer;
	Ref<Buffer> mLightBuffer;

	FrameContext mFrameContext;

	std::vector<Renderable> mRenderables;

	Froxelizer mFroxelizer;

	Ref<RootSignature> mRootSignature;
	Ref<PipelineState> mPSOStandard;
	Ref<PipelineState> mPSOMesh;
	Ref<Texture> mRenderTarget;
	Ref<Texture> mDepthBuffer;

	DXGI_FORMAT mRTFormat[1] = { DXGI_FORMAT_R16G16B16A16_FLOAT };

	Ref<PipelineState> mPSOComposite;
	Ref<Texture> mCompositeTarget;

	PassConstants mPassConstants;

	float mSunAzimuth = 45.0f;
	float mSunElevation = 45.0f;
	float mExposure = 1.69f;
	bool mFastSRGB = false;
	bool mUseMeshShaders = true;
};
