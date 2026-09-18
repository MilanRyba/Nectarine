#pragma once

#include "Camera.h"
#include "Bookmark.h"

#include "Nectarine/Core/Keyboard.h"
#include "Nectarine/Core/Mouse.h"

struct OrbitSettings
{
	Vector3 Position = Vector3(0, 0, -5);
	Vector3 TargetPosition = Vector3::Zero;
	Vector3 UpVector = Vector3::Up;
	Vector2 OrbitSpeed;
	float ZoomSpeed;
};

class OrbitManipulator
{
public:
	OrbitManipulator(const OrbitSettings& inSettings);

	bool Update(const Keyboard& inKeyboard, const Mouse& inMouse, float inDeltaTime);

	void MakeCameraLookAt(Camera* inCamera);

	void DrawUI();

	OrbitBookmark GetCurrentBookmark() const;
	void JumpToBookmark(const OrbitBookmark& inBookmark);

private:
	void UpdateOrientation();

	void Orbit(Int2 inMouseDelta);

	void Pan(Int2 inMouseDelta);

	/// Move the camera along its forward direction.
	/// Moving the mouse up or left dollies backward whilst moving down and right dollies forward.
	void Dolly(Int2 inMouseDelta);

	void Scroll(float inScrollDelta);

	void EnterOrbiting();
	void StopOrbiting();

	Vector3 mPosition;    ///< Position of the camera in world space
	Vector3 mPivot;
	Matrix mWorld = Matrix::Identity;

	float mPhi = 0.0f;
	float mTheta = 0.0f;
	float mDistance = 5.0f;

	Vector2 mOrbitSpeed;
	float mZoomSpeed = 0.01f;
	float mPhiDirection = 1.0f;
	bool mOrbiting = false;
	// float mPitch = 0.0f;  ///< Rotation around the X axis
	// float mYaw = 0.0f;    ///< Rotation around the Y axis
};