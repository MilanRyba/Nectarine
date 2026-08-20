#pragma once

#include "Nectarine/Core/MathHelper.h"
#include "Nectarine/Core/Keyboard.h"
#include "Nectarine/Core/Mouse.h"

/// Base 3D camera class providing common properties like position, orientation and matrices
class Camera
{
public:
	/// Initalize the camera
	/// @param inNearZ Camera's near plane
	/// @param inFarZ Camera's far plane
	void Initialize(float inNearZ, float inFarZ);

	/// Getters
	const Matrix&        GetViewMatrix() const              { return mView; };
	const Matrix&        GetProjectionMatrix() const        { return mProjection; };
	const Matrix&        GetViewProjectionMatrix() const    { return mViewProjection; };
	const Matrix&        GetWorldMatrix() const             { return mWorld; };
	const Vector3&       GetPosition() const                { return mPosition; };
	const Quaternion&    GetOrientation() const             { return mOrientation; };
	float                GetNearClip() const                { return mNearZ; };
	float                GetFarClip() const                 { return mFarZ; };

	/// Functions to access the current right, left... vectors of the camera, based on it's orientation
	Vector3              Right() const                      { return mWorld.Right(); }
	Vector3              Left() const                       { return mWorld.Left(); }
	Vector3              Up() const                         { return mWorld.Up(); }
	Vector3              Down() const                       { return mWorld.Down(); }
	Vector3              Forward() const                    { return mWorld.Backward(); }
	Vector3              Backward() const                   { return mWorld.Forward(); }

	void                 SetPosition(const Vector3& inPosition);
	void                 SetOrientation(const Quaternion& inOrientation);

protected:
	/// When world matrix changes(e.g.camera moved), call this function to recalculate view matrix
	void                 WorldMatrixChanged();

	/// Derived class implements this based on the projection it uses
	virtual void         CalculateProjection() = 0;

	Matrix mWorld = Matrix::Identity;                  ///< Transformation of the camera (and inverse of the view matrix)
	Matrix mView = Matrix::Identity;
	Matrix mProjection = Matrix::Identity;
	Matrix mViewProjection = Matrix::Identity;         ///< Premultiplied view and projection matrices

	Vector3 mPosition = Vector3::Zero;                  ///< Position of the camera in world space
	Quaternion mOrientation = Quaternion::Identity; ///< Orientation of camera store as a quaternion

	float mNearZ = 0.0f; ///< Near plane
	float mFarZ = 0.0f;  ///< Far plane
};

/// Implements a perspective camera with free flight controls
class PerspectiveCamera : public Camera
{
public:
	/// Initialize perspective camera.
	/// Camera will be at origin looking in the forward direction (0, 0, 1).
	void Initialize(float inAspect, float inFOV, float inNearZ, float inFarZ);

	/// Update camera based on input from keyboard and mouse
	void Update(Keyboard& inKeyboard, Mouse& inMouse, float inDelta);

	void SetAspectRatio(float inAspect);

	/// Set field of view in degrees.
	void SetFieldOfView(float inFOV);

	// Free flight camera
	void SetPitch(float inPitch);
	void SetYaw(float inYaw);

	float GetAspectRatio() const { return mAspect; }
	float GetFieldOfView() const { return mFOV; }
	// Free flight camera
	float GetPitch() const { return mPitch; }
	float GetYaw() const { return mYaw; }


	/// Get camera's current state as a bookmark
	// Bookmark CurrentBookmark() const;

	/// Sets the camera position and orientation to based on a bookmark
	// void JumpToBookmark(const Bookmark& inBookmark);

private:
	virtual void CalculateProjection() override;

	float mAspect = 0.0f; ///< Current aspect ratio
	float mFOV = 0.0f;    ///< Current vertical field of view. Stored in degrees.

	// Free flight camera
	float mPitch = 0.0f;  ///< Rotation around the X axis
	float mYaw = 0.0f;    ///< Rotation around the Y axis
};