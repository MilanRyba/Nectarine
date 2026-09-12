#include "Pch.h"
#include "Keyboard.h"

void Keyboard::Reset()
{
	mCurrentKeyStates.reset();
}

void Keyboard::UpdateKey(uint32_t inKeyCode, bool inIsDown)
{
	mPersistentKeyStates.set(inKeyCode, inIsDown);
	mCurrentKeyStates.set(inKeyCode, inIsDown);
}

bool Keyboard::IsKeyDown(EKey inKey) const
{
	uint32_t key_idx = FromKey(inKey);
	NCR_ASSERT(key_idx < mPersistentKeyStates.size());
	return mPersistentKeyStates[key_idx];
}

bool Keyboard::IsKeyPressed(EKey inKey) const
{
	uint32_t key_idx = FromKey(inKey);
	NCR_ASSERT(key_idx < mPersistentKeyStates.size());
	return mPersistentKeyStates[key_idx] && mCurrentKeyStates[key_idx];
}

uint32_t Keyboard::FromKey(EKey inKey) const
{
	switch (inKey)
	{
	case EKey::A: return 65;
	case EKey::B: return 66;
	case EKey::C: return 67;
	case EKey::D: return 68;
	case EKey::E: return 69;
	case EKey::F: return 70;
	case EKey::G: return 71;
	case EKey::H: return 72;
	case EKey::I: return 73;
	case EKey::J: return 74;
	case EKey::K: return 75;
	case EKey::L: return 76;
	case EKey::M: return 77;
	case EKey::N: return 78;
	case EKey::O: return 79;
	case EKey::P: return 80;
	case EKey::Q: return 81;
	case EKey::R: return 82;
	case EKey::S: return 83;
	case EKey::T: return 84;
	case EKey::U: return 85;
	case EKey::V: return 86;
	case EKey::W: return 87;
	case EKey::X: return 88;
	case EKey::Y: return 89;
	case EKey::Z: return 90;
	case EKey::Num0: return 0x60;
	case EKey::Num1: return 0x61;
	case EKey::Num2: return 0x62;
	case EKey::Num3: return 0x63;
	case EKey::Num4: return 0x64;
	case EKey::Num5: return 0x65;
	case EKey::Num6: return 0x66;
	case EKey::Num7: return 0x67;
	case EKey::Num8: return 0x68;
	case EKey::Num9: return 0x69;
	case EKey::Space: return 0x20;
	case EKey::Comma: return 0xBC;
	case EKey::Period: return 0xBE;
	case EKey::Escape: return 0x1B;
	case EKey::Shift: return 0x10;
	case EKey::Control: return 0x11;
	case EKey::Alt: return 0x12;
	case EKey::Left: return 0x25;
	case EKey::Right: return 0x27;
	case EKey::Up: return 0x26;
	case EKey::Down: return 0x28;
	case EKey::NumKeys:
	default: return 0xffffffff;
	}
}
