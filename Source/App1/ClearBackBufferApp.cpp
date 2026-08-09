#include "Pch.h"

#include "ClearBackBufferApp.h"

ClearBackBufferApp::ClearBackBufferApp()
{
}

ClearBackBufferApp::~ClearBackBufferApp()
{
}

void ClearBackBufferApp::Initialize()
{
	mGraphicsContext = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_DIRECT);
}

void ClearBackBufferApp::Shutdown()
{
}

void ClearBackBufferApp::Update()
{
	if (mKeyboard.IsKeyPressed(EKey::A))
		NCR_INFO("A is pressed");

	if (mKeyboard.IsKeyPressed(EKey::B))
		NCR_INFO("B is pressed");

	if (mKeyboard.IsKeyPressed(EKey::C))
		NCR_INFO("C is pressed");

	if (mKeyboard.IsKeyPressed(EKey::D))
		NCR_INFO("D is pressed");

	if (mKeyboard.IsKeyPressed(EKey::E))
		NCR_INFO("E is pressed");

	if (mKeyboard.IsKeyPressed(EKey::F))
		NCR_INFO("F is pressed");

	if (mKeyboard.IsKeyPressed(EKey::G))
		NCR_INFO("G is pressed");

	if (mKeyboard.IsKeyPressed(EKey::H))
		NCR_INFO("H is pressed");

	if (mKeyboard.IsKeyPressed(EKey::I))
		NCR_INFO("I is pressed");

	if (mKeyboard.IsKeyPressed(EKey::J))
		NCR_INFO("J is pressed");

	if (mKeyboard.IsKeyPressed(EKey::K))
		NCR_INFO("K is pressed");

	if (mKeyboard.IsKeyPressed(EKey::L))
		NCR_INFO("L is pressed");

	if (mKeyboard.IsKeyPressed(EKey::M))
		NCR_INFO("M is pressed");

	if (mKeyboard.IsKeyPressed(EKey::N))
		NCR_INFO("N is pressed");

	if (mKeyboard.IsKeyPressed(EKey::O))
		NCR_INFO("O is pressed");

	if (mKeyboard.IsKeyPressed(EKey::P))
		NCR_INFO("P is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Q))
		NCR_INFO("Q is pressed");

	if (mKeyboard.IsKeyPressed(EKey::R))
		NCR_INFO("R is pressed");

	if (mKeyboard.IsKeyPressed(EKey::S))
		NCR_INFO("S is pressed");

	if (mKeyboard.IsKeyPressed(EKey::T))
		NCR_INFO("T is pressed");

	if (mKeyboard.IsKeyPressed(EKey::U))
		NCR_INFO("U is pressed");

	if (mKeyboard.IsKeyPressed(EKey::V))
		NCR_INFO("V is pressed");

	if (mKeyboard.IsKeyPressed(EKey::W))
		NCR_INFO("W is pressed");

	if (mKeyboard.IsKeyPressed(EKey::X))
		NCR_INFO("X is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Y))
		NCR_INFO("Y is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Z))
		NCR_INFO("Z is pressed");


	if (mKeyboard.IsKeyPressed(EKey::Num0))
		NCR_INFO("0 is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Num1))
		NCR_INFO("1 is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Num2))
		NCR_INFO("2 is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Num3))
		NCR_INFO("3 is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Num4))
		NCR_INFO("4 is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Num5))
		NCR_INFO("5 is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Num6))
		NCR_INFO("6 is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Num7))
		NCR_INFO("7 is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Num8))
		NCR_INFO("8 is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Num9))
		NCR_INFO("9 is pressed");


	if (mKeyboard.IsKeyPressed(EKey::Space))
		NCR_INFO("SPACE is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Comma))
		NCR_INFO("COMMA is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Period))
		NCR_INFO("PERIOD is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Escape))
		NCR_INFO("ESCAPE is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Shift))
		NCR_INFO("SHIFT is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Control))
		NCR_INFO("CONTROL is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Alt))
		NCR_INFO("ALT is pressed");


	if (mKeyboard.IsKeyPressed(EKey::Left))
		NCR_INFO("LEFT is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Right))
		NCR_INFO("RIGHT is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Up))
		NCR_INFO("UP is pressed");

	if (mKeyboard.IsKeyPressed(EKey::Down))
		NCR_INFO("DOWN is pressed");

	if (mMouse.IsButtonPressed(EMouseButton::Left))
		NCR_INFO("LMB is pressed");

	if (mMouse.IsButtonPressed(EMouseButton::Right))
		NCR_INFO("RMB is pressed");

	if (mMouse.IsButtonPressed(EMouseButton::Middle))
		NCR_INFO("MMB is pressed");
}

void ClearBackBufferApp::Render()
{
	ID3D12Resource* back_buffer = mDevice->GetSwapChain()->GetCurrentBackBuffer();
	D3D12_CPU_DESCRIPTOR_HANDLE rtv_handle = mDevice->GetSwapChain()->GetCurrentBackBufferView();

	mGraphicsContext->Reset();

	mGraphicsContext->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	mGraphicsContext->FlushBarriers();

	mGraphicsContext->SetDefaultViewportAndScissor(mWindow.GetWidth(), mWindow.GetHeight());

	mGraphicsContext->ClearRenderTarget(rtv_handle, Color(0.082f, 0.09f, 0.678f, 1.0f));

	mGraphicsContext->AddBarrier(back_buffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	mGraphicsContext->FlushBarriers();

	mDevice->SubmitContextWork(mGraphicsContext);
}

void ClearBackBufferApp::AfterResize()
{
}
