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

	bool Update(const Keyboard& inKeyboard, const Mouse& inMouse, [[maybe_unused]] float inDeltaTime);

	void MakeCameraLookAt(Camera* inCamera);

	void DrawUI();

	OrbitBookmark GetCurrentBookmark() const;
	void JumpToBookmark(const OrbitBookmark& inBookmark);

private:
	void UpdateWorldMatrix();

	/// Orbit around pivot.
	void Orbit(Int2 inMouseDelta);

	void Pan(Int2 inMouseDelta);

	/// Move the camera along its forward direction.
	/// Moving the mouse up or left dollies backward whilst moving down and right dollies forward.
	void Dolly(Int2 inMouseDelta);

	void Scroll(int inScrollDelta);
	
	/// Calculate camera's world space position from spherical coordinates and pivot.
	Vector3 CalculatePosition() const;

	float CalculateDollySpeed() const;

	/// Camera's world space matrix.
	Matrix mWorld = Matrix::Identity;

	/// The point around which the camera is orbiting.
	Vector3 mPivot;

	/// Angle of rotation around the Y axis.
	///    Phi=Pi/2 ... +Z
	///                  |
	/// Phi=Pi ... -X ---|--- +X ... Phi=0
	///                  |
	///   Phi=3Pi/2 ... -Z
	float mPhi = 0.0f;

	/// The angle measured from the XZ plane.
	///   +Y ... Theta=Pi/2
	///    |
	/// ---|--- XZ plane ... Theta=0
	///    |
	///   -Y ... Theta=-Pi/2
	float mTheta = 0.0f;

	/// Distance from camera's position to the pivot.
	float mDistance = 5.0f;

	Vector2 mOrbitSpeed;

	const float cDollySpeed = 0.005f;
};
