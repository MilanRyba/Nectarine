#pragma once

struct FreeFlightBookmark
{
	float Pitch;
	float Yaw;
	Vector3 Position;
};

struct OrbitBookmark
{
	float Phi;
	float Theta;
	float Distance;
	Vector3 Pivot;
};
