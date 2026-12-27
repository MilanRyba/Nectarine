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
	void FroxelizeFrustum(CommandContext& inContext, const FrameContext& inFrameContext);

	void AssignLightsToFroxels(CommandContext& inContext, const FrameContext& inFrameContext);

	void DrawUI();

	Buffer* GetLightIndexBuffer() const { return mLightIndexBuffer; }
	Buffer* GetFroxelRecords() const { return mFroxelRecords; }

	Uint2 GetFroxelScreenSize() const { return Uint2(mFroxelScreenSize, mFroxelScreenSize); }
	Uint3 GetFroxelGridDim() const { return mFroxelGridDim; }
	Vector2 GetFroxelGridParams() const;

private:
	Device* mDevice = nullptr;
	RootSignature* mCommonRootSignature = nullptr;
	const RenderView* mView;

	int mFroxelScreenSize = 64; ///< Screen block size in pixels of a single froxel.
	int mNumFroxelsZ = 32;      ///< Number of froxels along the Z axis.

	const uint32_t cAverageNumLightsPerFroxel = 64; ///< An estimate of the average number of intersecting lights per froxel's AABB.

	Uint3 mFroxelGridDim = {};
	uint32_t mNumFroxels = 0;

	Ref<PipelineState> mPSOFroxelizeFrustum;
	Ref<Buffer> mFroxelAABBs;

	struct FroxelRecord
	{
		uint32_t Offset;
		uint32_t NumLights;
	};

	Ref<PipelineState> mPSOAssignLights;
	Ref<Buffer> mLightIndexBuffer; ///< Contains indices of visible lights for each froxel.
	Ref<Buffer> mFroxelRecords; //< Stores the number of visible lights in each froxel.
	Ref<Buffer> mLightListIndexCounter;
};
