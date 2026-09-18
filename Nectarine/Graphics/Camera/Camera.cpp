#include "Pch.h"
#include "Camera.h"

#include "imgui.h"

Matrix Camera::Projection(float inFocalLengthInMillimeters, float inAspect, float inNear, float inFar)
{
	const float height = (0.5f * inNear) * (cSensorSize / inFocalLengthInMillimeters);
	const float width = height * inAspect;
	return Math::CreatePerspectiveOffCenterMatrix(-width, width, -height, height, inNear, inFar);
}

Matrix Camera::Projection(EFov inDirection, float inFovInDegress, float inAspect, float inNear, float inFar)
{
	float width, height;

	// Size represents either half width or half height
	float size = std::tan(DirectX::XMConvertToRadians(inFovInDegress) * 0.5f) * inNear;
	if (inDirection == EFov::Vertical)
	{
		height = size;
		width = size * inAspect;
	}
	else
	{
		width = size;
		height = size / inAspect;
	}
	return Math::CreatePerspectiveOffCenterMatrix(-width, width, -height, height, inNear, inFar);
}

void Camera::SetLensProjection(float inFocalLengthInMillimeters, float inAspect, float inNear, float inFar)
{
	NCR_ASSERT(inNear > 0.0f && inFar > inNear);

	mCurrentProjection = EProjection::Perspective;
	mFocalLengthInMillimeters = inFocalLengthInMillimeters;
	mAspect = inAspect;
	mNear = inNear;
	mFar = inFar;

	RecalculateLensProjection();
}

void Camera::SetProjection(float inFovInDegress, float inAspect, float inNear, float inFar, EFov inDirection)
{
	NCR_ASSERT(inNear > 0.0f && inFar > inNear);

	mCurrentProjection = EProjection::Perspective;
	mFovInDegrees = inFovInDegress;
	mAspect = inAspect;
	mCurrentFovDirection = inDirection;
	mNear = inNear;
	mFar = inFar;

	RecalculateProjection();
}

void Camera::SetFieldOfView(float inFovInDegrees)
{
	mFovInDegrees = inFovInDegrees;
	RecalculateProjection();
}

void Camera::SetFocalLength(float inFocalLengthInMillimeters)
{
	mFocalLengthInMillimeters = inFocalLengthInMillimeters;
	RecalculateLensProjection();
}

void Camera::SetFovDirection(EFov inDirection)
{
	mCurrentFovDirection = inDirection;
	RecalculateProjection();
}

void Camera::SetAspect(float inAspect)
{
	mAspect = inAspect;
	RecalculateProjection();
}

void Camera::SetNear(float inNear)
{
	mNear = inNear;
	RecalculateProjection();
}

void Camera::SetFar(float inFar)
{
	mFar = inFar;
	RecalculateProjection();
}

void Camera::LookAt(Vector3 inPosition, Vector3 inTarget, Vector3 inGlobalUp)
{
	mView = Math::CreateLookAtMatrix(inPosition, inTarget, inGlobalUp);
	mWorld = Math::InverseRigidTransform(mView);
}

void Camera::LookTo(Vector3 inPosition, Vector3 inDirection, Vector3 inGlobalUp)
{
	mView = Math::CreateLookToMatrix(inPosition, inDirection, inGlobalUp);
	mWorld = Math::InverseRigidTransform(mView);
}

void Camera::SetWorldMatrix(const Matrix& inMatrix)
{
	mWorld = inMatrix;
	mView = Math::InverseRigidTransform(mWorld);
}

void Camera::RecalculateProjection()
{
	mProjection = Projection(mCurrentFovDirection, mFovInDegrees, mAspect, mNear, mFar);
	mFocalLengthInMillimeters = CalculateFocalLength();
}

void Camera::RecalculateLensProjection()
{
	mProjection = Projection(mFocalLengthInMillimeters, mAspect, mNear, mFar);
	mFovInDegrees = CalculateFieldOfViewInDegrees(mCurrentFovDirection);
}

// Helper to display a little (?) mark which shows a tooltip when hovered.
// In your own code you may want to display an actual icon if you are using a merged icon fonts (see docs/FONTS.md)
static void HelpMarker(const char* desc)
{
	ImGui::TextDisabled("(?)");
	if (ImGui::BeginItemTooltip())
	{
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
		ImGui::TextUnformatted(desc);
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}

void Camera::DrawUI()
{
	ImGui::Begin("Camera");

	bool dirty = false;
	bool dirty_lens = false;

	dirty |= ImGui::SliderFloat("Near", &mNear, 0.01f, 1.0f);
	dirty |= ImGui::SliderFloat("Far", &mFar, 10.0f, 1000.0f);

	dirty |= ImGui::SliderFloat("Field Of View [deg]", &mFovInDegrees, 7.5f, 90.0f);

	int fov_direction = (int)mCurrentFovDirection;
	dirty |= ImGui::RadioButton("Vertical", &fov_direction, 0); ImGui::SameLine();
	dirty |= ImGui::RadioButton("Horizontal", &fov_direction, 1);
	mCurrentFovDirection = (EFov)fov_direction;

	dirty_lens |= ImGui::SliderFloat("Focal Length [mm]", &mFocalLengthInMillimeters, 18.0f, 180.0f);
	ImGui::SameLine(); HelpMarker("Focal length in millimeters [mm] for a 35mm camera.");

	if (dirty)
		RecalculateProjection();

	if (dirty_lens)
		RecalculateLensProjection();

	ImGui::Separator();

	Vector3 pos = GetPosition();
	ImGui::Text("Position: %.2f, %.2f, %.2f", pos.x, pos.y, pos.z);

	ImGui::End();
}

float Camera::CalculateFieldOfViewInRadians(EFov inDirection) const
{
	switch (inDirection)
	{
	case EFov::Vertical:
	{
		const float TwoNearDivHeight = mProjection.m[1][1];
		return std::abs(2.0f * std::atan(1.0f / TwoNearDivHeight));
	}
	case EFov::Horizontal:
	{
		const float TwoNearDivWidth = mProjection.m[0][0];
		return std::abs(2.0f * std::atan(1.0f / TwoNearDivWidth));
	}
	}

	return 0.0f;
}

float Camera::CalculateFieldOfViewInDegrees(EFov inDirection) const
{
	return DirectX::XMConvertToDegrees(CalculateFieldOfViewInRadians(inDirection));
}

float Camera::CalculateFocalLength() const
{
	const float TwoNearDivHeight = mProjection.m[1][1];
	return TwoNearDivHeight * 0.5f * cSensorSize;
}
