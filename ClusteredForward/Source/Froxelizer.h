#pragma once

#include "Nectarine/Core/Reference.h"
#include "Nectarine/RHI/RHI.h"
#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/Fence.h"
#include "Nectarine/Math/MathTypes.h"

class CommandContext;
struct RenderView;
struct FrameContext;

class Froxelizer
{
public:
	void Initialize(Device* inDevice, RootSignature* inCommonRootSignature, const RenderView* inView);

	/// Create Froxelizer's resources. These are actually created if and only if the number of froxels has changed.
	void UpdateResources();

	/// Divide frustum into froxels and store their AABB's into a buffer.
	/// These AABB's are defined in view space so they only need to be recomputed 
	/// when the size of the froxel grid or the screen dimensions change.
	/// @param inContext Context for recording commands.
	void FroxelizeFrustum(CommandContext& inContext, const FrameContext& inFrameContext);

	/// Build a light index buffer containing indices for all visible lights per froxel.
	/// @param inContext Context for recording commands.
	void AssignLightsToFroxels(CommandContext& inContext, const FrameContext& inFrameContext);

	/// Stash sync point for when the current readback operation completes.
	/// @param inSyncPoint Synchronization point that is singaled after the most recent readback is completed.
	void StashReadbackSync(const SyncPoint& inSyncPoint);

	void DrawUI();

	Buffer* GetLightIndexBuffer() const { return mLightIndexBuffer; }
	Buffer* GetFroxelRecords() const { return mFroxelRecords; }

	Uint2 GetFroxelScreenSize() const { return Uint2(mFroxelScreenSize, mFroxelScreenSize); }
	Uint3 GetFroxelGridDim() const { return mFroxelGridDim; }
	Vector2 GetFroxelGridParams() const;

private:
	/// Go through any pending buffers that have their readbacks finished and gather statistics.
	void GatherStatistics();

	Device* mDevice = nullptr;
	RootSignature* mCommonRootSignature = nullptr;
	const RenderView* mView;

	int mFroxelScreenSize = 64; ///< Screen block size in pixels of a single froxel.
	int mNumFroxelsZ = 32;      ///< Number of froxels along the Z axis.

	static const uint32_t cAverageNumLightsPerFroxel = 32; ///< An estimate of the average number of intersecting lights per froxel's AABB.
	static const uint32_t cMaxLightsPerFroxel = 256; ///< The maximum number of lights any froxel can write. See MAX_FROXEL_LIGHT_COUNT in AssignLights.hlsl.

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

	static const int cFrameLatency = 2;

	bool mReadbackFroxelRecords = true;

	struct FroxelReadbackSlot
	{
		Ref<Buffer> ReadbackBuffer;
		SyncPoint Sync;
	};
	FroxelReadbackSlot mReadbackSlots[cFrameLatency];
	uint32_t mCurrentSlot = 0;
	uint32_t mSlotToReadback = 0;

	struct Statistics
	{
		std::vector<float> Histogram;

		uint32_t TotalLightIndices = 0;
		uint32_t TotalLightIndicesUsed = 0;

		float AverageLightsPerFroxel = 0.0f;
		uint32_t MaxLightsInFroxel = 0;
		uint32_t EmptyFroxels = 0;
	};
	Statistics mStats;

	int mNumHistogramBins = 64;
};
