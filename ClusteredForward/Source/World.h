#pragma once

#include "Mesh/Mesh.h"

struct Material;
struct Texture;

enum class LightType
{
	Directional = 0, Point, Spot
};

struct Light
{
	Vector3 Position;
	float Intensity;
	Vector3 Direction;
	float Range;
	Vector3 Color;
	LightType Type;
	Vector2 SpotLightAngles;
};

struct Instance
{
	int MeshIdx = -1;
	uint32_t MaterialIdx;
	Matrix LocalToWorld = Matrix::Identity;
};

struct World
{
	World()
	{
		// Create a default material at index 0
		Material m = Materials.emplace_back();
		m.BaseColorFactor = Vector4(1.0f);
	}

	std::vector<Instance> Instances;
	
	/// Meshes represent only the geometry data such as vertices, 
	/// meshlets stored in a GPU buffer + its bounding box.
	std::vector<Mesh> Meshes;
	
	/// Collection of every material used by meshes in the scene.
	std::vector<Material> Materials;

	/// Collection of every texture used by materials.
	std::vector<Ref<Texture>> Textures;

	/// Collection of every light in the scene.
	std::vector<Light> Lights;

	/// Directional light serving as sun.
	/// More directional lights may be added into Lights.
	Light Sunlight;
};
