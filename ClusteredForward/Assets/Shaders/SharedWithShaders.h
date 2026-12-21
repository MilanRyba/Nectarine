#pragma once

#ifdef __cplusplus
namespace SharedWithShaders {
	using float2 = Vector2;
	using float3 = Vector3;
	using float4 = Vector4;
	using uint = uint32_t;
	using float4x4 = Matrix;

	template<typename StorageType> using StructuredBufferHandle = ResourceView;
	using RawBufferHandle = ResourceView;
	template<typename StorageType> using Texture2DHandle = ResourceView;
#endif

	static const uint cMeshletMaxVertices = 64;
	static const uint cMeshletMaxTriangles = 126;

	struct InstanceData
	{
		float4x4 LocalToWorld;
		uint MeshIdx; ///< Index into MeshesBuffer
		uint MaterialIdx;
	};

	struct MaterialData
	{
		float4 BaseColorFactor;
		float RoughnessFactor;
		float MetalnessFactor;
		float AlphaCutoff;
		Texture2DHandle<float4> AlbedoTexture;
		Texture2DHandle<float3> NormalTexture;
		Texture2DHandle<float4> RoughnessMetalnessTexture;
	};

	struct MeshData
	{
		RawBufferHandle DataBuffer;
		uint PositionsOffset;
		uint NormalsOffset;
		uint TangentsOffset;
		uint UVsOffset;
		uint IndicesOffset;

		uint MeshletsOffset;
		uint MeshletVerticesOffset;
		uint MeshletTrianglesOffset;
		uint MeshletCount;
	};

	struct Meshlet
	{
		uint VertexOffset;
		uint TriangleOffset;
		uint VertexCount;
		uint TriangleCount;

		struct Triangle
		{
			uint V0 : 10;
			uint V1 : 10;
			uint V2 : 10;
			uint : 2;
		};
	};

	struct Light
	{
		float3 Position;
		float Intensity;
		float3 Direction;
		float Range;
		float3 Color;
		float2 SpotLightAngles;
		bool IsPoint : 1;
		bool IsSpot : 1;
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
		float Pad0;
		float2 ViewDimensions;
		float2 ViewDimensionsInv;

		float NearPlane;
		float FarPlane;
		float2 Pad1;
	};

	struct FrameConstants
	{
		float3 LightDirection;
		float LightIntensity;
		float3 LightColor;

		uint NumLights;

		StructuredBufferHandle<InstanceData> InstancesBuffer;
		float3 Pad0;
		StructuredBufferHandle<MeshData> MeshesBuffer;
		float3 Pad1;
		StructuredBufferHandle<MaterialData> MaterialsBuffer;
		float3 Pad2;
		StructuredBufferHandle<Light> LightsBuffer;
		float3 Pad3;
	};

#ifdef __cplusplus
}
#endif