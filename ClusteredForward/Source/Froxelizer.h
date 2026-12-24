#pragma once

#include "Nectarine/Core/Reference.h"
#include "Nectarine/RHI/RHI.h"
#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/Math/MathTypes.h"

class CommandContext;
struct RenderView;
struct FrameContext;

class Froxelizer
{
public:
	void Initialize(Device* inDevice, RootSignature* inCommonRootSignature, const RenderView* inView);

	void Update();

	/// Divide frustum into froxels and store their AABB's into a buffer.
	/// These AABB's are defined in view space so they only need to be recomputed 
	/// when the size of the froxel grid or the screen dimensions change.
	/// @param inContext Context for recording commands.
	/// @param inView The render view that was used in the last call to UploadViewConstants().
	/// TODO: What if we want to use a different render view...
	void FroxelizeFrustum(CommandContext& inContext, const FrameContext& inFrameContext);

	void AssignLightsToFroxels(CommandContext& inContext, const FrameContext& inFrameContext);

	uint32_t GetLightIndexBufferSRV() const { return mLightIndexBuffer->GetSRV(); }
	uint32_t GetFroxelLightCountsSRV() const { return mFroxelLightCounts->GetSRV(); }

	Uint2 GetFroxelScreenSize() const { return Uint2(mFroxelScreenSize, mFroxelScreenSize); }
	Uint3 GetFroxelGridDim() const { return mFroxelGridDim; }
	Vector2 GetFroxelGridParams() const;

private:
	Device* mDevice = nullptr;
	RootSignature* mCommonRootSignature = nullptr;
	const RenderView* mView;

	uint32_t mFroxelScreenSize = 64; ///< Screen block size in pixels of a single froxel.
	uint32_t mNumFroxelsZ = 32;      ///< Number of froxels along the Z axis.

	const uint32_t cMaxFroxelLightCount = 64; ///< Maximum number of lights that will be assigned to a froxel.
	                                          ///< (Must match MAX_FROXEL_LIGHT_COUNT in shader)

	Uint3 mFroxelGridDim = {};
	uint32_t mNumFroxels = 0;

	Ref<PipelineState> mPSOFroxelizeFrustum;
	Ref<Buffer> mFroxelAABBs;

	Ref<PipelineState> mPSOAssignLights;
	Ref<Buffer> mLightIndexBuffer; ///< Contains indices of visible lights for each froxel.
	                               ///< There are cMaxFroxelLightCount indices reserved for each froxel.
	Ref<Buffer> mFroxelLightCounts; ///< Stores the number of visible lights in each froxel.
};
