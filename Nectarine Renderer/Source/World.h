#pragma once

#include "Mesh.h"

struct Material;
struct Texture;
struct Light;

struct World
{
	std::vector<Mesh> Meshes;
	// std::vector<Material> Materials;
	std::vector<Ref<Texture>> Textures;
	// std::vector<Light> Lights;
};
