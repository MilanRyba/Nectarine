#pragma once

#include "Nectarine/Core/Reference.h"
#include "Nectarine/RHI/RHI.h"
#include "Nectarine/Math/MathTypes.h"

class CommandContext;
struct RenderView;
struct FrameContext;

class Froxelizer
{
public:
	void Initialize(Device* inDevice, RootSignature* inCommonRootSignature);

	/// Divide frustum into froxels and store their AABB's into a buffer.
	/// These AABB's are defined in view space so they only need to be recomputed 
	/// when the size of the froxel grid or the screen dimensions change.
	/// @param inContext Context for recording commands.
	/// @param inView The render view that was used in the last call to UploadViewConstants().
	/// TODO: What if we want to use a different render view...
	void FroxelizeFrustum(CommandContext& inContext, const FrameContext& inFrameContext, const RenderView& inView);

	void AssignLightsToFroxels(CommandContext& inContext, const FrameContext& inFrameContext, const RenderView& inView);

private:
	Uint3 GetFroxelGridDimensions(const RenderView& inView) const;

	Device* mDevice = nullptr;
	RootSignature* mCommonRootSignature = nullptr;

	uint32_t mFroxelScreenSize = 64; ///< Screen block size in pixels of a single froxel.
	uint32_t mNumFroxelsZ = 32;      ///< Number of froxels along the Z axis.

	const uint32_t cMaxFroxelLightCount = 64; ///< Maximum number of lights that will be assigned to a froxel.
	                                          ///< (Must match MAX_FROXEL_LIGHT_COUNT in shader)

	Ref<PipelineState> mPSOFroxelizeFrustum;
	Ref<Buffer> mFroxelAABBs;

	Ref<PipelineState> mPSOAssignLights;
	Ref<Buffer> mLightIndexBuffer; ///< Contains indices of visible lights for each froxel.
	                               ///< There are cMaxFroxelLightCount indices reserved for each froxel.
	Ref<Buffer> mFroxelLightCounts; ///< Stores the number of visible lights in each froxel.
};
