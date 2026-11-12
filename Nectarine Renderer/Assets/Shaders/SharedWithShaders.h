#pragma once

#ifdef __cplusplus
namespace SharedWithShaders {
	using float2 = Vector2;
	using float3 = Vector3;
	using float4 = Vector4;
	using uint = uint32_t;
	using float4x4 = Matrix;
#endif

	struct InstanceData
	{
		float4x4 LocalToWorld;
		uint MeshIdx; ///< Index into MeshesBuffer
	};

	struct MeshData
	{
		uint BufferSRV;
		uint PositionsOffset;
		uint NormalsOffset;
		uint UVsOffset;
		uint IndicesOffset;
	};

	struct ViewConstants
	{
		float4x4 WorldToView;
		float4x4 ViewToWorld;
		float4x4 ViewToClip;
		float4x4 ClipToView;
		float4x4 WorldToClip;
		float4x4 ClipToWorld;

		float3 CameraPosition;
		float2 ViewDimensions;
		float2 ViewDimensionsInv;

		float NearPlane;
		float FarPlane;

		uint InstancesBufferSRV;
		uint MeshesBufferSRV;
		uint LightsBufferSRV;

		// Perform frustum culling on instances in a compute shader
		//   Build indirect args buffer and dispatch mesh shaders indirectly
		//1Render meshes with Mesh shaders
		//  2Use amplification shaders to frustum cull meshlets and 
		//   (optionally) backface cull meslets
		// (Use only one pipeline state)
	};

	struct Light
	{
		float3 Position;
		float Intensity;
		float3 Direction;
		float Range;
		float3 Color;
		uint Type; // 0 = Directional, 1 = Point, 2 = Spot
		float2 SpotLightAngles;
	};

#ifdef __cplusplus
}
#endif