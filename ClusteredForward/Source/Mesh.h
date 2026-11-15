#pragma once

#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/Texture.h"

#include "Nectarine/Math/MathHelper.h"

struct Material
{
	Color BaseColorFactor = Color(1, 1, 1, 1);
	float RoughnessFactor = 1.0f;
	float MetalnessFactor = 0.0f;
	Texture* AlbedoTexture = nullptr;
	Texture* NormalTexture = nullptr;
	Texture* RoughnessTexture = nullptr;
	Texture* MetalnessTexture = nullptr;
};

struct Mesh
{
	VertexBufferView PositionsStream;
	VertexBufferView NormalsStream;
	VertexBufferView UVsStream;
	VertexBufferView ColorsStream;

	IndexBufferView Indices;

	uint32_t MeshletsLocation;
	uint32_t MeshletVerticesLocation;
	uint32_t MeshletTrianglesLocation;
	uint32_t NumMeshlets;

	DirectX::BoundingBox AABox;
	Ref<Buffer> Buffer;

	uint32_t MaterialId;
};
