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

struct ClusteredForwardSettings
{
	static const uint32_t cMaxLightCount = 1024; ///< The maximum number of lights that can be in a scene

	uint32_t NumPointLights = 1024;

	// World-space position bounds
	DirectX::BoundingBox Bounds;

	float MinRange = 2.9f;
	float MaxRange = 3.1f;

	// Reproducible random generation
	uint32_t RandomSeed = 12345;
};

struct MainPassConstants
{
	Uint3 FroxelGridDim; // Dimensions of the froxel grid
	uint32_t FroxelRecordsSRV;
	Uint2 FroxelSize; // Size in pixels of a froxel in screen space
	Vector2 FroxelGridParams; // X = scale, Y = bias for calculating the a slice from depth. See Froxelizer.

	uint32_t FroxelLightIndicesSRV;
	uint32_t EnableFroxelViz = false;
	uint32_t EnableClusteredForward = true;
};

class ClusteredForwardApp : public Application
{
public:
	ClusteredForwardApp();
	~ClusteredForwardApp();

private:
	void Initialize() override;
	void Shutdown() override;

	void Update() override;
	void Render() override;

	void AfterResize() override;

	void CreateRenderTargets(uint32_t inWidth, uint32_t inHeight);

	void RenderScene(CommandContext& inContext);

	void UploadWorldData(CommandContext& inContext);

	/// Upload contents of the mMainView and FrameConstants into a GPU buffer.
	void UploadViewsAndFrameContext(CommandContext& inContext);

	Vector3 GetSunDirection() const;

	void GeneratePointLights();
	void DrawGenerateLightsSettings();

	RenderView mMainView;
	FreeFlightManipulator mFreeFlightMan;

	World mWorld;
	Ref<Buffer> mInstanceBuffer;
	Ref<Buffer> mMeshBuffer;
	Ref<Buffer> mMaterialBuffer;
	Ref<Buffer> mLightBuffer;

	FrameContext mFrameContext;

	std::vector<Renderable> mRenderables;

	Froxelizer mFroxelizer;

	Ref<RootSignature> mRootSignature;

	Ref<PipelineState> mPSODepthPrepass;

	Ref<PipelineState> mPSOForward;
	Ref<PipelineState> mPSOForwardDepthPrepass;

	Ref<Texture> mRenderTarget;
	Ref<Texture> mDepthBuffer;

	DXGI_FORMAT mRTFormat[1] = { DXGI_FORMAT_R16G16B16A16_FLOAT };
	DXGI_FORMAT mDepthFormat = DXGI_FORMAT_D32_FLOAT;

	Ref<PipelineState> mPSOComposite;
	Ref<Texture> mCompositeTarget;

	ClusteredForwardSettings mSettings;
	MainPassConstants mMainPassConstants;

	float mSunAzimuth = 45.0f;
	float mSunElevation = 45.0f;
	float mExposure = 2.0f;
	bool mDepthPrepass = false;
};
