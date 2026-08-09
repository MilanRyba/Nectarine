#pragma once

#include "Nectarine/Core/MathHelper.h"

struct SubmeshGeometry
{
	uint32_t IndexCount = 0;
	uint32_t StartIndexLocation = 0;
	uint32_t BaseVertexLocation = 0;
};

struct PrimitiveMeshVertex
{
	PrimitiveMeshVertex()
		: Position(0.0f), UV(0.0f), Normal(0.0f), Tangent(0.0f) {}

	PrimitiveMeshVertex(const Vector3& inPosition, const Vector2& inUV, 
		const Vector3& inNormal, const Vector3& inTangent)
		: Position(inPosition), UV(inUV), Normal(inNormal), Tangent(inTangent) {}

	Vector3 Position;
	Vector2 UV;
	Vector3 Normal;
	Vector3 Tangent;
};

struct PrimitiveMeshData
{
	std::vector<PrimitiveMeshVertex> Vertices;
	std::vector<uint32_t> Indices;

	SubmeshGeometry AppendSubmesh(const PrimitiveMeshData& inMeshData);
};

class PrimitiveMeshGenerator
{
public:
	/// Creates a cubr centered at the origin with the given dimensions.
	static PrimitiveMeshData CreateCube(float inWidth, float inHeight, float inDepth, uint32_t inSubdivisions);

	static PrimitiveMeshData CreateCylinder(float inBottomRadius, float inTopRadius, float inHeight,
		uint32_t inSubdivisionsAxis, uint32_t inSubdivisionsHeight);

	/// Create a inSubdivisionsWidth x inSubdivisionsDepth plane facing upward, 
	/// centered at the origin with the specified width and depth.
	static PrimitiveMeshData CreatePlane(float inWidth, float inDepth, uint32_t inSubdivisionsWidth, uint32_t inSubdivisionsDepth);

private:
	static void BuildCylinderCap(bool inTopCap, float inRadius, float inHeight, 
		uint32_t inNumSubdivisionsAxis, uint32_t inNumSubdivisionsHeight, PrimitiveMeshData& outMeshData);
};