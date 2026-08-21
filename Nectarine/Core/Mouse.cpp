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
	mMouseDelta = Vector2::Zero;
}

void Mouse::UpdateMouseButton(uint32_t inButton, bool inIsDown)
{
	mPersistentButtonStates.set(inButton, inIsDown);
	mCurrentButtonStates.set(inButton, inIsDown);
}

void Mouse::UpdateMousePosition(int inX, int inY)
{
	if (mIsCaptured)
	{
		// When the cursor is captured, we are dealing with screen coordinates so
		// convert the new position to screen coordinates
		POINT pos = { (LONG)inX, (LONG)inY };
		ClientToScreen(mWindow->GetWindowHandle(), &pos);

		// We still want to calculate the change in mouse position
		mMouseDelta = Vector2(pos.x, pos.y) - mMousePosition;

		SetCursorPos((int)mMousePosition.x, (int)mMousePosition.y);
	}
	else
	{
		mMouseDelta = Vector2(inX, inY) - mMousePosition;
		mMousePosition = Vector2(inX, inY);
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
	if (mIsCaptured == true)
		return;

	mIsCaptured = true;

	// Hide cursor image
	ShowCursor(false);

	// When the cursor is captured, mMousePosition and mRestorePosition are in screen coordinates

	// Save mouse position so that we can restore it when the cursor will be released
	POINT current_mouse_pos = { (LONG)mMousePosition.x, (LONG)mMousePosition.y };
	ClientToScreen(mWindow->GetWindowHandle(), &current_mouse_pos);
	mRestorePosition = Vector2(current_mouse_pos.x, current_mouse_pos.y);

	// Get screen coordinates of window's center pixel
	POINT center_pixel = { mWindow->GetWidth() / 2, mWindow->GetHeight() / 2 };
	ClientToScreen(mWindow->GetWindowHandle(), &center_pixel);
	mMousePosition = Vector2(center_pixel.x, center_pixel.y);

	SetCursorPos(center_pixel.x, center_pixel.y);
}

void Mouse::CaptureCursor(const Vector2& inAnchorScreenCoords)
{
	if (mIsCaptured == true)
		return;

	mIsCaptured = true;

	// Hide cursor image
	ShowCursor(false);

	// When the cursor is captured, mMousePosition and mRestorePosition are in screen coordinates

	// Save mouse position so that we can restore it when the cursor will be released
	POINT current_mouse_pos = { (LONG)mMousePosition.x, (LONG)mMousePosition.y };
	ClientToScreen(mWindow->GetWindowHandle(), &current_mouse_pos);
	mRestorePosition = Vector2(current_mouse_pos.x, current_mouse_pos.y);

	mMousePosition.x = (int)inAnchorScreenCoords.x;
	mMousePosition.y = (int)inAnchorScreenCoords.y;

	SetCursorPos(mMousePosition.x, mMousePosition.y);
}

void Mouse::ReleaseCursor()
{
	if (mIsCaptured == false)
		return;

	mIsCaptured = false;

	// mRestorePosition is already in screen coordinates
	SetCursorPos((int)mRestorePosition.x, (int)mRestorePosition.y);

	// Get mouse position in client coordinates
	POINT restore_pos = { (LONG)mRestorePosition.x, (LONG)mRestorePosition.y };
	ScreenToClient(mWindow->GetWindowHandle(), &restore_pos);
	mMousePosition = Vector2(restore_pos.x, restore_pos.y);

	// Show cursor image
	ShowCursor(true);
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
