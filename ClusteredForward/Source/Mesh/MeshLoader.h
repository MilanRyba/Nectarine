#pragma once

class Device;
struct World;

class MeshLoader
{
public:
	MeshLoader(Device* inDevice, World& inWorld);
	void Load(const char* inFilePath);

private:
	void LoadGltf(const char* inFilePath);

	Device* mDevice;
	World& mWorld;
};