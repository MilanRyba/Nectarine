#pragma once

#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/Texture.h"

#include "Nectarine/Math/MathHelper.h"

enum class MaterialAlphaMode
{
	Opaque, Masked, Blend
};

struct Material
{
	std::string Name = "Unnamed Material";
	Color BaseColorFactor = Color(1, 1, 1, 1);
	float RoughnessFactor = 1.0f;
	float MetalnessFactor = 0.0f;
	float AlphaCutoff = 1.0f;

	Texture* AlbedoTexture = nullptr;
	Texture* NormalTexture = nullptr;
	Texture* RoughnessMetalnessTexture = nullptr;
	MaterialAlphaMode AlphaMode = MaterialAlphaMode::Opaque;
};

struct Mesh
{
	VertexBufferView PositionsStream;
	VertexBufferView NormalsStream;
	VertexBufferView TangentsStream;
	VertexBufferView UVsStream;
	VertexBufferView ColorsStream;

	IndexBufferView Indices;

	uint32_t MeshletsLocation;
	uint32_t MeshletVerticesLocation;
	uint32_t MeshletTrianglesLocation;
	uint32_t NumMeshlets;

	DirectX::BoundingBox AABox;
	Ref<Buffer> Buffer;
};
