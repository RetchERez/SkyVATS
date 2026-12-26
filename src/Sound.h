#pragma once

// Short electronic sounds, made in code when the game starts. Nothing is taken from any game.
namespace VATS::Sound
{
	enum class Cue
	{
		kClose,
		kMove,
		kAdd,
		kUndo,
		kRefuse,
		kStrike,
		kCritical,
		kTotal
	};

	void Prepare();
	void Play(Cue a_cue);
}
