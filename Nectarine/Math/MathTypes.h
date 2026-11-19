#pragma once

#include "SimpleMath.h"

using namespace DirectX::SimpleMath;

template<typename T>
struct TVector2
{
	union
	{
		struct
		{
			T x, y;
		};
		T Values[2];
	};

	constexpr TVector2() : x(0), y(0) {}
	constexpr TVector2(T inV) : x(inV), y(inV) {}
	constexpr TVector2(T inX, T inY) : x(inX), y(inY) {}
	constexpr TVector2(const T* inData) : x(inData[0]), y(inData[1]) {}
	constexpr TVector2(const Vector2& inV) : x((T)inV.x), y((T)inV.y) {}

	const T& operator [] (uint32_t inIndex) const { return Values[inIndex]; }
	T& operator [] (uint32_t inIndex) { return Values[inIndex]; }

	explicit operator Vector2() const { return Vector2((float)x, (float)y); }

	static TVector2 Zero() { return TVector2(0, 0); }
	static TVector2 One() { return TVector2(1, 1); }

	TVector2 operator - (const TVector2& inV2) const { return TVector2(x - inV2.x, y - inV2.y); }

	bool operator == (const TVector2& inRHS) const { return x == inRHS.x && y == inRHS.y; }
	bool operator != (const TVector2& inRHS) const { return !operator==(inRHS); }
};

template<typename T>
struct TVector3
{
	union
	{
		struct
		{
			T x, y, z;
		};
		T Values[3];
	};

	constexpr TVector3() : x(0), y(0), z(0) {}
	constexpr TVector3(T inV) : x(inV), y(inV), z(inV) {}
	constexpr TVector3(T inX, T inY, T inZ) : x(inX), y(inY), z(inZ) {}
	constexpr TVector3(const T* inData) : x(inData[0]), y(inData[1]), z(inData[2]) {}
	constexpr TVector3(const Vector3& inV) : x((T)inV.x), y((T)inV.y), z((T)inV.z) {}

	const T& operator [] (uint32_t inIndex) const { return Values[inIndex]; }
	T& operator [] (uint32_t inIndex) { return Values[inIndex]; }

	explicit operator Vector3() const { return Vector3((float)x, (float)y, (float)z); }

	static TVector3 Zero() { return TVector3(0, 0, 0); }
	static TVector3 One() { return TVector3(1, 1, 1); }

	bool operator == (const TVector3& inRHS) const { return x == inRHS.x && y == inRHS.y && z == inRHS.z; }
	bool operator != (const TVector3& inRHS) const { return !operator==(inRHS); }
};

template<typename T>
struct TVector4
{
	union
	{
		struct
		{
			T x, y, z, w;
		};
		T Values[4];
	};

	constexpr TVector4() : x(0), y(0), z(0), w(0) {}
	constexpr TVector4(T inV) : x(inV), y(inV), z(inV), w(inV) {}
	constexpr TVector4(T inX, T inY, T inZ, T inW) : x(inX), y(inY), z(inZ), w(inW) {}
	constexpr TVector4(const T* inData) : x(inData[0]), y(inData[1]), z(inData[2]), w(inData[3]) {}
	constexpr TVector4(const Vector4& inV) : x((T)inV.x), y((T)inV.y), z((T)inV.z), w((T)inV.w) {}

	const T& operator [] (uint32_t inIndex) const { return Values[inIndex]; }
	T& operator [] (uint32_t inIndex) { return Values[inIndex]; }

	explicit operator Vector4() const { return Vector4((float)x, (float)y, (float)z, (float)w); }

	bool operator == (const TVector4& inRHS) const { return x == inRHS.x && y == inRHS.y && z == inRHS.z && w == inRHS.w; }
	bool operator != (const TVector4& inRHS) const { return !operator==(inRHS); }
};

using Int2 = TVector2<int32_t>;
using Int3 = TVector3<int32_t>;
using Int4 = TVector4<int32_t>;

using Uint2 = TVector2<uint32_t>;
using Uint3 = TVector3<uint32_t>;
using Uint4 = TVector4<uint32_t>;

template<typename T>
struct TRect
{
	T Left;
	T Top;
	T Right;
	T Bottom;

	TRect() : Left(T()), Top(T()), Right(T()), Bottom(T()) {}
	TRect(T inLeft, T inTop, T inRight, T inBottom) : Left(inLeft), Top(inTop), Right(inRight), Bottom(inBottom) {}

	T GetWidth() const { return Right - Left; }
	T GetHeight() const { return Bottom - Top; }
	T GetAspect() const { return GetWidth() / GetHeight(); }

	Int2 GetCenter() const { return Int2(int(Left + (GetWidth() / 2)), int(Top + (GetHeight() / 2))); }

	bool operator == (const TRect& inRHS) const
	{
		return Left == inRHS.Left && Top == inRHS.Top && Right == inRHS.Right && Bottom == inRHS.Bottom;
	}

	bool operator != (const TRect& inRHS) const { return !operator==(inRHS); }
};

using FloatRect = TRect<float>;
using IntRect = TRect<int32_t>;
