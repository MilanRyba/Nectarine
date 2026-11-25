#pragma once

#include "Nectarine/Math/MathHelper.h"

/// Camera class representing the eye through which the scene is viewed.
/// A Camera has position, orientation and controls projection.
class Camera
{
public:
	enum class EProjection : uint8_t
	{
		Perspective,
		Orthographic
	};

	/// Denotes a field of view direction.
	enum class EFov : uint8_t
	{
		Vertical,  ///< The field of view angle is defined on the vertical axis.
		Horizontal ///< The field of view angle is defined on the horizontal axis.
	};

	/// A 35mm camera has a 36x24mm wide frame size.
	static constexpr const float cSensorSize = 24.0f;

	/// Return the projection matrix from the focal length.
	/// @param inFocalLengthInMillimeters Lens's focal length in millimeters. Focal length > 0.
	/// @param inAspect                   Aspect ratio (width / height). Aspect > 0.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	static Matrix Projection(float inFocalLengthInMillimeters, float inAspect, float inNear, float inFar);

	/// Return the projection matrix from the field of view.
	/// @param inDirection                Direction of the field of view parameter.
	/// @param inFovInDegress             Field of view in degrees. 0 < fov < 180.
	/// @param inAspect                   Aspect ratio (width / height). Aspect > 0.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	static Matrix Projection(EFov inDirection, float inFovInDegress, float inAspect, float inNear, float inFar);

#pragma region Setters

	/// Set the projection matrix from the focal length.
	/// @param inFocalLengthInMillimeters Lens's focal length in millimeters. Focal length > 0.
	/// @param inAspect                   Aspect ratio (width / height). Aspect > 0.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	void SetLensProjection(float inFocalLengthInMillimeters, float inAspect, float inNear, float inFar);

	/// Set the projection matrix from the field of view.
	/// @param inFovInDegress             Field of view in degrees. 0 < fov < 180.
	/// @param inAspect                   Aspect ratio (width / height). Aspect > 0.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	/// @param inDirection                Direction of the field of view parameter. Defaults to Vertical.
	void SetProjection(float inFovInDegress, float inAspect, float inNear, float inFar, EFov inDirection = EFov::Vertical);

	/// Set field of view and recalculate projection matrix.
	/// @param inFovInDegrees             Field of view in degrees. 0 < fov < 180.
	void SetFieldOfView(float inFovInDegrees);

	/// Set focal length and recalculate projection matrix.
	/// @param inFocalLengthInMillimeters Lens's focal length in millimeters. Focal length > 0.
	void SetFocalLength(float inFocalLengthInMillimeters);

	/// Set the direction of field of view and recalculate projection matrix.
	void SetFovDirection(EFov inDirection);

	/// Set the aspect ratio and recalculate projection matrix.
	void SetAspect(float inAspect);

	/// Set the frustum's near plane and recalculate projection matrix.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	void SetNear(float inNear);

	/// Set the frustum's far plane and recalculate projection matrix.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	void SetFar(float inFar);

	/// Set camera's position.
	/// @param inPosition                 The position of camera in world space.
	void SetPosition(const Vector3& inPosition);

	/// Set the camera's world matrix.
	/// @param inPosition                 The position of camera in world space.
	/// @param inTarget                   The point in world space the camera is looking at.
	/// @param inGlobalUp                 A unit vector denoting the camera's up direction. Defaults to (0, 1, 0).
	void LookAt(const Vector3& inPosition, const Vector3& inTarget, const Vector3& inGlobalUp = Vector3::Up);

	/// Make the camera look at specific location. Basically compute LookAt matrix 
	/// using the current position and (0, 1, 0) as the up vector.
	/// @param inTarget                   The point in world space the camera is looking at.
	void LookAt(const Vector3& inTarget);

	/// Set the camera's world matrix.
	/// @param inPosition                 The position of camera in world space.
	/// @param inTarget                   A unit vector denoting the direction the camera is looking in.
	/// @param inGlobalUp                 A unit vector denoting the camera's up direction. Defaults to (0, 1, 0).
	void LookTo(const Vector3& inPosition, const Vector3& inDirection, const Vector3& inGlobalUp = Vector3::Up);

	/// Set the camera's world matrix.
	void SetWorldMatrix(const Matrix& inMatrix);

#pragma endregion

#pragma region Getters

	/// Return camera's world space transformation.
	const Matrix&        GetWorldMatrix() const { return mWorld; }

	/// Return the camera's view matrix.
	const Matrix&        GetViewMatrix() const { return mView; }

	/// Return the projection matrix (see SetProjection, SetLensProjection).
	const Matrix&        GetProjectionMatrix() const { return mProjection; }

	/// Return the view and projection matrices already multiplied into a single transformation.
	Matrix               GetViewProjectionMatrix() const { return mView * mProjection; }

	/// Return the camera's position in world space.
	Vector3              GetPosition() const { return mWorld.Translation(); }

	/// Return the camera's normalized right vector.
	Vector3              GetRightVector() const { return mWorld.Right(); }

	/// Return the camera's normalized left vector.
	Vector3              GetLeftVector() const { return mWorld.Left(); }

	/// Return the camera's normalized up vector.
	Vector3              GetUpVector() const { return mWorld.Up(); }

	/// Return the camera's normalized down vector.
	Vector3              GetDownVector() const { return mWorld.Down(); }

	/// Return the camera's normalized forward vector.
	Vector3              GetForwardVector() const { return mWorld.Backward(); }

	/// Return the camera's normalized backward vector.
	Vector3              GetBackwardVector() const { return mWorld.Forward(); }

	/// Return the frustum's near plane.
	float                GetNear() const { return mNear; }

	/// Return the frustum's far plane.
	float                GetFar() const { return mFar; }

	/// Return the camera's field of view in degrees.
	/// The returned field of view is in the fov direction that is currently set on the camera.
	float                GetFieldOfViewInDegrees() const { return mFovInDegrees; }

	/// Return the focal length in millimeters for a 35mm camera.
	float                GetFocalLength() const { return mFocalLengthInMillimeters; }

#pragma endregion

	/// Display UI controls to manipulate camera's attributes.
	void DrawUI();

private:

#pragma region CalculateMethods

	/// Recalculate projection matrix from field of view, fov direction, aspect, near and far. After that updates focal length.
	/// Called when at least one of these parameters has changed.
	void RecalculateProjection();

	/// Recalculate projection matrix from focal length, aspect, near and far. After that updates field of view.
	/// Called when the focal length has changed.
	void RecalculateLensProjection();

	/// Calculate the camera's field of view in radians based on the current projection matrix.
	float CalculateFieldOfViewInRadians(EFov inDirection) const;

	/// Calculate the camera's field of view in degrees based on the current projection matrix.
	float CalculateFieldOfViewInDegrees(EFov inDirection) const;

	/// Calculate the focal length in millimeters [mm] for a 35mm camera based on the current projection matrix.
	float CalculateFocalLength() const;

#pragma endregion

	Matrix mWorld = Matrix::Identity;                  ///< Transformation of the camera (inverse of the view matrix).
	Matrix mView = Matrix::Identity;                   ///< Camera's view matrix (inverse of the world matrix).
	Matrix mProjection = Matrix::Identity;

	float mNear = 0.0f;                                ///< Distance in world units from the camera to the near plane.
	float mFar = 0.0f;                                 ///< Distance in world units from the camera to the far plane.

	EProjection mCurrentProjection = EProjection::Perspective;
	EFov mCurrentFovDirection = EFov::Vertical;
	float mFovInDegrees;
	float mFocalLengthInMillimeters;
	float mAspect;
};
