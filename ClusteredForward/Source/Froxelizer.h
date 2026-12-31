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
	void FroxelizeFrustum(CommandContext& inContext, const FrameContext& inFrameContext) const;

	/// Build a light index buffer containing indices for all visible lights per froxel.
	/// @param inContext Context for recording commands.
	/// @param inDepthBuffer Depth buffer created from a depth prepass. If nullptr is passed in, then a standard light assignment
	///                      over all froxels is performed. Otherwise, the froxelizer performs additional passes
	///                      to find active froxels to speed up the subsequent assignment.
	void CullLights(CommandContext& inContext, const FrameContext& inFrameContext, Texture* inDepthBuffer) const;

	/// Adds barriers for transitioning light index and froxel records buffer to pixel shader resources.
	/// @return SRV of the froxelizer buffer. This buffer is used to access anything Froxelizer related.
	uint32_t PrepareForShading(CommandContext& inContext) const;

	/// Stash sync point for when the current readback operation completes.
	/// @param inSyncPoint Synchronization point that is singaled after the most recent readback is completed.
	void StashReadbackSync(const SyncPoint& inSyncPoint);

	void DrawUI();

private:
	void DetermineActiveFroxels(CommandContext& inContext, const FrameContext& inFrameContext, Texture* inDepthBuffer) const;

	void AssignLightsToFroxels(CommandContext& inContext, const FrameContext& inFrameContext, bool inAssignToActiveFroxels) const;

	/// Go through any pending buffers that have their readbacks finished and gather statistics.
	void GatherStatistics();

	/// Helper function for computing froxel grid params
	Vector2 GetFroxelGridParams() const;

	Device* mDevice = nullptr;
	RootSignature* mCommonRootSignature = nullptr;
	const RenderView* mView;

	int mFroxelScreenSize = 64; ///< Screen block size in pixels of a single froxel.
	int mNumFroxelsZ = 32;      ///< Number of froxels along the Z axis.

	static const uint32_t cAverageNumLightsPerFroxel = 32; ///< An estimate of the average number of intersecting lights per froxel's AABB.
	static const uint32_t cMaxLightsPerFroxel = 256;       ///< The maximum number of lights any froxel can write.
	                                                       ///< See MAX_FROXEL_LIGHT_COUNT in AssignLights.hlsl.

	/// Structure housing all data related to froxelizer in one place. This is a convenience for writing shader, 
	/// since now we only need to send one SRV and the shader can simply retrieve whatever resource it needs.
	struct FroxelizerParams
	{
		Uint3 GridDimensions;    ///< Dimensions of the froxel grid
		uint32_t NumFroxels;     ///< Total number of froxels
		Uint2 FroxelSize;        ///< Size in pixels of a froxel in screen space
		Vector2 GridParams;      ///< X = scale, Y = bias for calculating a froxel slice from depth

		/// Buffer containing AABB's for each froxel as a result of froxelization.
		/// (RW)StructuredBuffer<AABB>
		uint32_t FroxelAABBsSRV;
		uint32_t FroxelAABBsUAV;

		/// Buffer with flags for each froxel determining if it is active this frame.
		/// Only active froxels will be considered for light assignment.
		/// (RW)ByteAddressBuffer
		uint32_t ActiveFroxelFlagsSRV;
		uint32_t ActiveFroxelFlagsUAV;

		/// After DetectActiveFroxelsCS, ActiveFroxelFlags buffer contains information about 
		/// which froxels in the scene are currentlu active.
		/// This buffer serves as a compacted list housing 1D indices of these active froxels.
		/// (RW)StructuredBuffer<uint>
		uint32_t ActiveFroxelIndicesSRV;
		uint32_t ActiveFroxelIndicesUAV;

		/// Buffer holding the arguments for an indirect dispatch, populated in CompactActiveFroxelsCS.
		/// We use indirect dispatch to launch as many thread groups as there are active froxels.
		/// X = Number of active froxels, Y = Z = 1.
		/// RWByteAddressBuffer
		uint32_t DispatchArgsUAV;

		/// Buffer for storing indices of visible lights. Each froxel builds it's own list and writes it here.
		/// (RW)StructuredBuffer<uint>
		uint32_t LightIndicesSRV;
		uint32_t LightIndicesUAV;

		/// Buffer of froxel records. Used during rendering to find light indices corresponding to a particular froxel.
		/// (RW)StructuredBuffer<FroxelRecord>
		uint32_t FroxelRecordsSRV;
		uint32_t FroxelRecordsUAV;

		/// Buffer with only a single uint serving as a counter.
		/// Used during light assignment pass to determine the offset for writing light indices.
		/// RWByteAddressBuffer
		uint32_t LightListIndexCounterUAV;
	} mParams;
	Ref<Buffer> mFroxelizerBuffer;

	struct FroxelRecord
	{
		uint32_t Offset;
		uint32_t NumLights;
	};

	/// Pipeline states
	Ref<PipelineState> mPSOFroxelizeFrustum;
	Ref<PipelineState> mPSODetectActiveFroxels;
	Ref<PipelineState> mPSOCompactActiveFroxels;
	Ref<PipelineState> mPSOAssignLights;
	Ref<PipelineState> mPSOAssignLightsActive;

	/// Buffers. See FroxelizerParams above for more details.
	Ref<Buffer> mFroxelAABBs;
	Ref<Buffer> mActiveFroxelFlags;
	Ref<Buffer> mActiveFroxelIndices;
	Ref<Buffer> mDispatchArguments;
	Ref<Buffer> mLightIndices;
	Ref<Buffer> mFroxelRecords;
	Ref<Buffer> mLightListIndexCounter;

	/// Statistics and their readback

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

		uint32_t TotalNumFroxels = 0;

		uint32_t TotalLightIndices = 0;
		uint32_t TotalLightIndicesUsed = 0;

		float AverageLightsPerFroxel = 0.0f;
		uint32_t MaxLightsInFroxel = 0;
		uint32_t EmptyFroxels = 0;

		Uint3 DispatchArgs = Uint3(0u);
	};
	Statistics mStats;

	int mNumHistogramBins = 64;
};
