#pragma once

#ifdef __cplusplus
namespace SharedWithShaders {
	using float2 = Vector2;
	using float3 = Vector3;
	using float4 = Vector4;
	using uint = uint32_t;
	using float4x4 = Matrix;
#endif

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

	// struct Material
	// {
	// 	Vector3 DiffuseColor = Vector3::One;
	// 	float Roughness = 0.25f;
	// 	Vector3 FresnelR0 = Vector3(0.1f, 0.1f, 0.1f);
	// 	float Padding = 0.0f;
	// };

#ifdef __cplusplus
}
#endif