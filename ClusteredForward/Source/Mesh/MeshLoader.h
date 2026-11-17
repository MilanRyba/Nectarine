#pragma once

class Device;
struct World;

class MeshLoader
{
public:
	MeshLoader(Device* inDevice, World& inWorld);
	bool Load(const char* inFilePath);

private:
	bool LoadObj(const char* inFilePath);
	bool LoadGltf(const char* inFilePath);

	Device* mDevice;
	World& mWorld;
};