#pragma once

#include "SimpleMath.h"

#include "MathTypes.h"

using namespace DirectX::SimpleMath;

namespace Math {

	constexpr float Pi = 3.14159265358979323846f;
	constexpr float PiDiv2 = 1.57079632679489661923f;
	constexpr float Pi2 = 6.28318530717958647692f;

	template<typename T>
	constexpr T Max(const T& inA, const T& inB)
	{
		return inA > inB ? inA : inB;
	}

	template<typename T>
	constexpr T Min(const T& inA, const T& inB)
	{
		return inA < inB ? inA : inB;
	}

	template<typename T>
	constexpr T Clamp(const T& inV, const T& inMin, const T& inMax)
	{
		return Max(Min(inV, inMax), inMin);
	}

	template<typename T>
	bool IsPowerOf2(T inV)
	{
		return (inV & (inV - 1)) == 0;
	}

	/// Shift the given value upwards if/as necessary to ensure it is aligned to the given number of bytes.
	template<typename T>
	T AlignUp(T inV, T inAlignment)
	{
		NCR_ASSERT_MSG(IsPowerOf2(inAlignment), "inAlignment is not a power of 2");
		return (inV + (inAlignment - 1)) & ~(inAlignment - 1);
	}

	/// Shift the given value downwards if/as necessary to ensure it is aligned to the given number of bytes.
	template<typename T>
	T AlignDown(T inV, T inAlignment)
	{
		NCR_ASSERT_MSG(IsPowerOf2(inAlignment), "inAlignment is not a power of 2");
		return inV & ~(inAlignment - 1);
	}

	/// Function to remap a value from one range to another.
	inline float Remap(float inValue, float inOldMin, float inOldMax, float inMin, float inMax)
	{
		return inMin + (((inValue - inOldMin) / (inOldMax - inOldMin)) * (inMax - inMin));
	}

	uint32_t DivideAndRoundUp(uint32_t inNominator, uint32_t inDenominator);

	uint32_t NumberOfMipmapLevels(uint32_t inWidth, uint32_t inHeight);

	Uint3 NumberOfThreadGroups(uint32_t inThreadsX = 1, uint32_t inGroupSizeX = 1,
							   uint32_t inThreadsY = 1, uint32_t inGroupSizeY = 1, 
							   uint32_t inThreadsZ = 1, uint32_t inGroupSizeZ = 1);
	Uint3 NumberOfThreadGroups(const Uint3& inNumThreads, const Uint3& inThreadGroupSize);

	Matrix CreatePerspectiveMatrix(float inFOV, float inAspectRatio, float inNearPlane, float inFarPlane);
	Matrix CreatePerspectiveOffCenterMatrix(float inLeft, float inRight, float inBottom, float inTop, float inNearPlane, float inFarPlane);
	Matrix CreateOrthographicMatrix(float inWidth, float inHeight, float inNearPlane, float inFarPlane);
	Matrix CreateOrthographicOffCenterMatrix(float inLeft, float inRight, float inBottom, float inTop, float inNearPlane, float inFarPlane);

	Matrix CreateLookAtMatrix(const Vector3& inPosition, const Vector3& inTarget, const Vector3& inUp);
	Matrix CreateLookToMatrix(const Vector3& inPosition, const Vector3& inDirection, const Vector3& inUp);

	Matrix CreateWorldLookAtMatrix(const Vector3& inPosition, const Vector3& inTarget, const Vector3& inUp);

	/// Inverse a rigid transformation matrix (translation and rotation only)
	/// @param inMat The matrix to be inversed
	/// @return The inversed matrix
	Matrix InverseRigidTransform(const Matrix& inMat);

	/// Convert angle in radians to the range [-PI, PI]
	inline float ModAngle(float inAngle)
	{
		// Normalize the range from 0.0 to (PI * 2)
		inAngle += Pi;

		float temp = std::fabs(inAngle);
		temp = temp - (Pi2 * static_cast<float>(static_cast<int32_t>(temp / Pi2)));

		// Restore the number to the range of -PI to PI
		temp -= Pi;

		if (inAngle < 0.0f)
			temp = -temp;

		return temp;
	}

	inline Vector2 CartesianToSpherical(const Vector3& inXYZ)
	{
		float elevation = DirectX::XMScalarASin(inXYZ.y);

		float azimuth = Vector2(DirectX::XMVectorATan2(Vector2(inXYZ.z), Vector2(inXYZ.x))).x;
		if (azimuth < 0.0f)
			azimuth = Pi2 + azimuth;

		return Vector2(azimuth, elevation);
	}

	inline Vector3 SphericalToCartesian(float inAzimuth, float inElevation)
	{
		using namespace DirectX;

		Vector3 xyz;
		xyz.x = XMScalarCos(inAzimuth) * XMScalarCos(inElevation);
		xyz.y = XMScalarSin(inElevation);
		xyz.z = XMScalarSin(inAzimuth) * XMScalarCos(inElevation);
		return xyz;
	}
}
