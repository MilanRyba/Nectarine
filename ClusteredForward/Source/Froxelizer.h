#pragma once

#include "Nectarine/Core/Reference.h"
#include "Nectarine/RHI/RHI.h"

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

	void AssignLightsToFroxels(CommandContext* inContext);

private:
	Device* mDevice = nullptr;
	RootSignature* mCommonRootSignature = nullptr;

	uint32_t mFroxelScreenSize = 64; ///< Screen block size in pixels of a single froxel.
	uint32_t mNumFroxelsZ = 32; ///< Number of froxels along the Z axis.

	Ref<PipelineState> mPSOFroxelizeFrustum;

	Ref<Buffer> mFroxelAABBs;
};
