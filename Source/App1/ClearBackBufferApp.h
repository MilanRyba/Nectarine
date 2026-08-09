#pragma once

#include "Nectarine/Core/Application.h"
#include "Nectarine/RHI/Context.h"

class ClearBackBufferApp : public Application
{
public:
	ClearBackBufferApp();
	~ClearBackBufferApp();

private:
	void Initialize() override;
	void Shutdown() override;

	void Update() override;
	void Render() override;

	void AfterResize() override;

	Ref<CommandContext> mGraphicsContext;
};