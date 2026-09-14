#include "Pch.h"
#include "Mouse.h"
#include "Window.h"

void Mouse::Initialize(Window* inWindow)
{
	mWindow = inWindow;
}

void Mouse::Reset()
{
	mCurrentButtonStates.reset();
	mMouseWheel = 0.0f;
	mMouseDelta = Int2::Zero();
}

void Mouse::UpdateMouseButton(uint32_t inButton, bool inIsDown)
{
	mPersistentButtonStates.set(inButton, inIsDown);
	mCurrentButtonStates.set(inButton, inIsDown);
}

void Mouse::UpdateMousePosition(Int2 inNewMousePos)
{
	if (mIsCaptured)
	{
		// When the cursor is captured, we are dealing with screen coordinates 
		// so convert the new position to screen coordinates.
		Int2 screen_pos = mWindow->ClientToScreen(inNewMousePos);

		// mMousePosition does not change but we still want to calculate the change in mouse position
		// (mMousePosition, when captured, is in screen coords)
		mMouseDelta = screen_pos - mMousePosition;

		SetCursorPos(mMousePosition.x, mMousePosition.y);
	}
	else
	{
		mMouseDelta = inNewMousePos - mMousePosition;
		mMousePosition = inNewMousePos;
	}
}

void Mouse::UpdateMouseWheel(float inMouseWheel)
{
	mMouseWheel = inMouseWheel;
}

bool Mouse::IsButtonDown(EMouseButton inButton) const
{
	uint32_t button_idx = FromMouseButton(inButton);
	NCR_ASSERT(button_idx < mPersistentButtonStates.size());
	return mPersistentButtonStates[button_idx];
}

bool Mouse::IsButtonPressed(EMouseButton inButton) const
{
	uint32_t button_idx = FromMouseButton(inButton);
	NCR_ASSERT(button_idx < mPersistentButtonStates.size());
	return mPersistentButtonStates[button_idx] && mCurrentButtonStates[button_idx];
}

void Mouse::CaptureCursor()
{
	// Window's center pixel will be used as anchor point
	Int2 client_center_pixel = Int2(mWindow->GetWidth() / 2, mWindow->GetHeight() / 2);
	CaptureCursor_Internal(mWindow->ClientToScreen(client_center_pixel));
}

void Mouse::CaptureCursor(const Int2& inAnchorScreenCoords)
{
	CaptureCursor_Internal(inAnchorScreenCoords);
}

void Mouse::CaptureCursor(const FloatRect& inScreenCoordsViewport)
{
	CaptureCursor_Internal(inScreenCoordsViewport.GetCenter());
}

void Mouse::ReleaseCursor()
{
	if (mIsCaptured == false)
		return;

	mIsCaptured = false;

	// mRestorePosition is already in screen coordinates
	SetCursorPos(mRestorePosition.x, mRestorePosition.y);

	// Get mouse position in client coordinates
	mMousePosition = mWindow->ScreenToClient(mRestorePosition);

	// Show cursor image
	ShowCursor(true);
}

void Mouse::CaptureCursor_Internal(const Int2& inAnchorScreenCoords)
{
	if (mIsCaptured == true)
		return;

	mIsCaptured = true;

	// Hide cursor image
	// ShowCursor(false);

	// When the cursor is captured, mMousePosition and mRestorePosition are in screen coordinates

	// Save mouse position so that we can restore it when the cursor will be released
	mRestorePosition = mWindow->ClientToScreen(mMousePosition);

	mMousePosition = inAnchorScreenCoords;

	SetCursorPos(mMousePosition.x, mMousePosition.y);
}

uint32_t Mouse::FromMouseButton(EMouseButton inButton) const
{
	switch (inButton)
	{
	case EMouseButton::Left: return VK_LBUTTON;
	case EMouseButton::Right: return VK_RBUTTON;
	case EMouseButton::Middle: return VK_MBUTTON;
	case EMouseButton::NumMouseButtons:
	default: return 0xffffffff;
	}
}
