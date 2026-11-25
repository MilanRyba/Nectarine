#include "Pch.h"
#include "Camera.h"

#include "Graphics/ImGuiHelper.h"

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

void Camera::SetPosition(const Vector3& inPosition)
{
	mWorld.Translation(inPosition);
	mView = Math::InverseRigidTransform(mWorld);
}

void Camera::LookAt(const Vector3& inPosition, const Vector3& inTarget, const Vector3& inGlobalUp)
{
	mView = Math::CreateLookAtMatrix(inPosition, inTarget, inGlobalUp);
	mWorld = Math::InverseRigidTransform(mView);
}

void Camera::LookAt(const Vector3& inTarget)
{
	LookAt(GetPosition(), inTarget);
}

void Camera::LookTo(const Vector3& inPosition, const Vector3& inDirection, const Vector3& inGlobalUp)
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

void Camera::DrawUI()
{
	ImGui::Begin("Camera");

	ImGuiTabBarFlags tab_bar_flags = ImGuiTabBarFlags_Reorderable;
	if (ImGui::BeginTabBar("Camera", tab_bar_flags))
	{
		if (ImGui::BeginTabItem("Camera"))
		{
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
			ImGui::SameLine(); ImGuiHelper::HelpMarker("Focal length in millimeters [mm] for a 35mm camera.");

			if (dirty)
				RecalculateProjection();

			if (dirty_lens)
				RecalculateLensProjection();

			ImGui::Separator();



			if (ImGui::TreeNode("Camera's State"))
			{
				Vector3 v = GetPosition();
				ImGui::Text("Position: %.2f, %.2f, %.2f", v.x, v.y, v.z);

				v = GetForwardVector();
				ImGui::Text("Forward: %.2f, %.2f, %.2f", v.x, v.y, v.z);

				v = GetRightVector();
				ImGui::Text("Right: %.2f, %.2f, %.2f", v.x, v.y, v.z);

				v = GetUpVector();
				ImGui::Text("Up: %.2f, %.2f, %.2f", v.x, v.y, v.z);

				ImGui::TreePop();
			}

			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}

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
