#pragma once

#include "Mesh.h"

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

struct World
{
	std::vector<Mesh> Meshes;
	// std::vector<Material> Materials;
	std::vector<Ref<Texture>> Textures;
	std::vector<Light> Lights;

	Light Sunlight;
};
