#pragma once

#include "Delegates.h"

class Window
{
public:
	void Initialize(const char* inTitle);

	bool PollMessages();

	void SetTitle(const char* inTitle);

	void Minimize();
	void Maximize();

	// Restore window from minimized or maximized state
	void Restore();

	HWND GetWindowHandle() const { return mhWnd; }
	int GetWidth() const { return mWidth; }
	int GetHeight() const { return mHeight; }

	bool IsMinimized() const { return mIsMinimized; }
	bool IsMaximized() const { return mIsMaximized; }

	Int2 ClientToScreen(Int2 inClientCoords) const;
	Int2 ScreenToClient(Int2 inScreenCoords) const;

	MulticastDelegate<uint32_t, uint32_t> OnWindowResized;
	MulticastDelegate<uint32_t, bool> OnKeyInput;
	MulticastDelegate<uint32_t, bool> OnMouseInput;
	MulticastDelegate<Int2> OnMouseMove;
	MulticastDelegate<float> OnMouseScroll;

private:
	static LRESULT CALLBACK WndProcStatic(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
	LRESULT WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

	HWND mhWnd;
	int mWidth = 1280;
	int mHeight = 720;

	bool mIsMinimized = false;
	bool mIsMaximized = false;
	bool mResizing = false;
};