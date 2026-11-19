#include "Pch.h"
#include "Window.h"

#include "imgui_impl_win32.h"

void Window::Initialize()
{
    // Register window class
    WNDCLASSEX wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProcStatic;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = GetModuleHandle(nullptr);
    wcex.hIcon = nullptr;
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = nullptr;
    wcex.lpszMenuName = nullptr;
    wcex.lpszClassName = TEXT("NectarineClass");
    wcex.hIconSm = nullptr;
    NCR_VERIFY_WIN32(RegisterClassEx(&wcex));

    // Create window
    RECT rc = { 0, 0, mWidth, mHeight };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    mhWnd = CreateWindowEx(0, TEXT("NectarineClass"), TEXT(""),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rc.right - rc.left,
        rc.bottom - rc.top,
        nullptr, // We have no parent window
        nullptr, // We are not using menus
        wcex.hInstance,
        this);
    // NCR_VERIFY_WIN32(mhWnd != nullptr);

    // Show window
    ShowWindow(mhWnd, SW_SHOW);
}

bool Window::PollMessages()
{
    MSG msg = {};
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);

        if (msg.message == WM_QUIT)
        {
            return false;
        }
    }

    POINT p;
    NCR_VERIFY_WIN32(::GetCursorPos(&p));
    NCR_VERIFY_WIN32(::ScreenToClient(mhWnd, &p));
    OnMouseMove.Broadcast(Int2(p.x, p.y));

    return true;
}

void Window::SetTitle(const char* inTitle)
{
    NCR_VERIFY_WIN32(SetWindowTextW(mhWnd, TO_WSTRING(inTitle)));
}

void Window::Minimize()
{
    ShowWindow(mhWnd, SW_MINIMIZE);
    mIsMaximized = false;
    mIsMinimized = true;
}

void Window::Maximize()
{
    ShowWindow(mhWnd, SW_MAXIMIZE);
    mIsMaximized = true;
    mIsMinimized = false;
}

void Window::Restore()
{
    ShowWindow(mhWnd, SW_RESTORE);
    mIsMaximized = false;
    mIsMinimized = false;
}

Int2 Window::ClientToScreen(Int2 inClientCoords) const
{
    POINT pos = { (LONG)inClientCoords.x, (LONG)inClientCoords.y };
    NCR_VERIFY_WIN32(::ClientToScreen(mhWnd, &pos));
    return Int2(pos.x, pos.y);
}

Int2 Window::ScreenToClient(Int2 inScreenCoords) const
{
    POINT pos = { (LONG)inScreenCoords.x, (LONG)inScreenCoords.y };
    NCR_VERIFY_WIN32(::ScreenToClient(mhWnd, &pos));
    return Int2(pos.x, pos.y);
}

LRESULT Window::WndProcStatic(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    Window* window = nullptr;
    if (message == WM_NCCREATE)
    {
        window = static_cast<Window*>(reinterpret_cast<CREATESTRUCT*>(lParam)->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    }
    else
    {
        window = reinterpret_cast<Window*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
        return window->WndProc(hWnd, message, wParam, lParam);
    }

    return DefWindowProc(hWnd, message, wParam, lParam);
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT Window::WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, message, wParam, lParam))
    {
        return true;
    }

    switch (message)
    {
    case WM_SIZE:
    {
        int new_width = LOWORD(lParam);
        int new_height = HIWORD(lParam);
        bool resized = new_width != mWidth || new_height != mHeight;
        mWidth = new_width;
        mHeight = new_height;

        bool should_resize = false;
        if (wParam == SIZE_MINIMIZED)
        {
            mIsMaximized = false;
            mIsMinimized = true;
        }
        else if (wParam == SIZE_MAXIMIZED)
        {
            mIsMaximized = true;
            mIsMinimized = false;
            should_resize = true;
        }
        else if (wParam == SIZE_RESTORED)
        {
            // Restoring from maximized state
            if (mIsMaximized)
            {
                mIsMaximized = false;
                should_resize = true;
            }
            // Restoring from minimized state
            else if (mIsMinimized)
            {
                mIsMinimized = false;
                should_resize = true;
            }
            // API calls such as SetWindowPos or mSwapChain->SetFullscreenState
            else if (!mResizing)
            {
                should_resize = true;
            }
        }

        if (should_resize && resized)
        {
            OnWindowResized.Broadcast(new_width, new_height);
        }

        break;
    }
    case WM_ENTERSIZEMOVE: // Sent when the user grabs the resize bars
    {
        mResizing = true;
        break;
    }
    case WM_EXITSIZEMOVE: // Sent when the user releases the resize bars
    {
        mResizing = false;
        OnWindowResized.Broadcast(mWidth, mHeight);
        break;
    }
    case WM_KEYDOWN:
    {

        // ImGuiIO& io = ImGui::GetIO();
        // if (io.WantCaptureKeyboard)
        //     break;

        OnKeyInput.Broadcast((uint32_t)wParam, true);
        break;
    }
    case WM_KEYUP:
        OnKeyInput.Broadcast((uint32_t)wParam, false);
        break;
    case WM_SYSKEYDOWN:
        OnKeyInput.Broadcast((uint32_t)wParam, true);
        // MSDN says: 
        // "If you intercept the WM_SYSKEYDOWN message, call DefWindowProc afterward. 
        // Otherwise, you will block the operating system from handling the command."
        return DefWindowProc(hWnd, message, wParam, lParam);
    case WM_SYSKEYUP:
        OnKeyInput.Broadcast((uint32_t)wParam, false);
        break;

    case WM_LBUTTONDOWN:
        OnMouseInput.Broadcast(VK_LBUTTON, true);
        break;
    case WM_RBUTTONDOWN:
        OnMouseInput.Broadcast(VK_RBUTTON, true);
        break;
    case WM_MBUTTONDOWN:
        OnMouseInput.Broadcast(VK_MBUTTON, true);
        break;
    case WM_LBUTTONUP:
        OnMouseInput.Broadcast(VK_LBUTTON, false);
        break;
    case WM_RBUTTONUP:
        OnMouseInput.Broadcast(VK_RBUTTON, false);
        break;
    case WM_MBUTTONUP:
        OnMouseInput.Broadcast(VK_MBUTTON, false);
        break;
    case WM_MOUSEWHEEL:
        OnMouseScroll.Broadcast((float)GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA);
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hWnd, message, wParam, lParam);
}
