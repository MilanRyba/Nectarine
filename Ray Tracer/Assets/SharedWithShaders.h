#pragma once

#ifdef __cplusplus
namespace SWS {
	using float2 = Vector2;
	using float3 = Vector3;
	using float4 = Vector4;
	using uint = uint32_t;
	using uint2 = UInt2;
	using uint3 = UInt3;
	using uint4 = UInt4;
	using int2 = Int2;
	using int3 = Int3;
	using int4 = Int4;
	using float4x4 = Matrix;
#endif

	struct FrameConstants
	{
		float4x4 ClipToView;
		float4x4 ViewToWorld;
		float3 CameraPosition;
		uint FrameIndex;

		float2 Resolution;    // Viewport resolution in pixels
		float2 ResolutionInv; // (1 / Resolution)

		uint NumBounces;
		uint NumSamples;
		float FOV;
		uint LambertianDiffuse;
		uint OutputUAV;
		uint SphereBufferSRV;
		uint MaterialBufferSRV;
	};

	struct Sphere
	{
		float3 mCenter;
		float mRadius;
		uint mMaterialIdx;
	};

	struct Material
	{
		float3 mAlbedo;
		float mEmissiveStrength;
		float3 mEmissive;
	};

#ifdef __cplusplus
}
#endif