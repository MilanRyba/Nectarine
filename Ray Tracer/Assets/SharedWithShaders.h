#pragma once

#ifdef __cplusplus
namespace SWS {
	using float2 = Vector2;
	using float3 = Vector3;
	using float4 = Vector4;
	using uint = uint32_t;
	using uint2 = Uint2;
	using uint3 = Uint3;
	using uint4 = Uint4;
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
		uint AccumulatedFrames;

		float2 Resolution;    // Viewport resolution in pixels
		float2 ResolutionInv; // (1 / Resolution)

		float FOV;
		uint NumBounces;
		uint EnvironmentEnabled;
		uint OutputUAV;

		float3 HorizonColor;
		uint SphereBufferSRV;
		float3 ZenithColor;
		uint TriangleBufferSRV;
		float3 GroundColor;
		uint MaterialBufferSRV;

		uint NumSpheres;
		uint NumTriangles;
		bool UseMatrices;
	};

	struct CompositeConstants
	{
		uint ColorSRV;
		uint OutputUAV;
		uint UseSRGB;
		uint Tonemapper;
		float Exposure;
	};

	struct Sphere
	{
		float3 mCenter;
		float mRadius;
		uint mMaterialIdx;

#ifdef __cplusplus
		Sphere() = default;

		Sphere(float3 inCenter, float inRadius, uint inMaterialIdx)
			: mCenter(inCenter), mRadius(inRadius), mMaterialIdx(inMaterialIdx) {}
#endif
	};

	struct Triangle
	{
		float3 mA;
		float3 mB;
		float3 mC;

		float3 mNormalA;
		float3 mNormalB;
		float3 mNormalC;

		uint mMaterialIdx;

#ifdef __cplusplus
		Triangle(float3 inA, float3 inB, float3 inC, float3 inNormalA, float3 inNormalB, float3 inNormalC, uint inMaterialIdx)
			: mA(inA), mB(inB), mC(inC), mNormalA(inNormalA), mNormalB(inNormalB), mNormalC(inNormalC), mMaterialIdx(inMaterialIdx)
		{}

		Triangle(float3 inA, float3 inB, float3 inC, float3 inNormal, uint inMaterialIdx)
			: mA(inA), mB(inB), mC(inC), mNormalA(inNormal), mNormalB(inNormal), mNormalC(inNormal), mMaterialIdx(inMaterialIdx)
		{}
#endif
	};

	struct Material
	{
		float3 mAlbedo;
		float mRoughness;
		float3 mSpecularColor;
		float mSpecularProbability;
		float3 mEmissive;
		float mEmissiveStrength;

#ifdef __cplusplus
		Material() = default;

		static Material Diffuse(float3 inAlbedo)
		{
			Material mat;
			mat.mAlbedo = inAlbedo;
			mat.mRoughness = 1.0f;
			mat.mSpecularColor = float3::Zero;
			mat.mSpecularProbability = 0.0f;
			mat.mEmissive = float3::Zero;
			mat.mEmissiveStrength = 0.0f;
			return mat;
		}

		static Material Specular(float3 inAlbedo, float inSpecularProbability, float3 inSpecularColor, float inRoughness)
		{
			Material mat;
			mat.mAlbedo = inAlbedo;
			mat.mRoughness = inRoughness;
			mat.mSpecularColor = inSpecularColor;
			mat.mSpecularProbability = inSpecularProbability;
			mat.mEmissive = float3::Zero;
			mat.mEmissiveStrength = 0.0f;
			return mat;
		}

		static Material Emissive(float3 inEmissive, float inEmissiveStrength)
		{
			Material mat;
			mat.mAlbedo = float3::Zero;
			mat.mRoughness = 0.0f;
			mat.mSpecularColor = float3::Zero;
			mat.mSpecularProbability = 0.0f;
			mat.mEmissive = inEmissive;
			mat.mEmissiveStrength = inEmissiveStrength;
			return mat;
		}
#endif
	};

#ifdef __cplusplus
}
#endif