#pragma once

#ifdef __cplusplus
namespace SWS {
	using float2 = Vector2;
	using float3 = Vector3;
	using float4 = Vector4;
	using uint = uint32_t;
	using float4x4 = Matrix;
#endif

	struct FrameConstants
	{
		float4x4 ClipToView;
		float4x4 ViewToWorld;
		float3 CameraPosition;
		uint Padding;
		float2 Resolution;    // Viewport resolution in pixels
		float2 ResolutionInv; // (1 / Resolution)
		float3 SphereColor;
		float Time;
		uint FrameIndex;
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