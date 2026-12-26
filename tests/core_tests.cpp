#include "Core.h"

#include <iostream>
#include <set>
#include <sstream>

using namespace VATS::Core;

static int failures = 0;
#define CHECK(x) \
	do { \
		if (!(x)) { \
			++failures; \
			std::cerr << __LINE__ << ": " #x "\n"; \
		} \
	} while (false)

static void Limbs()
{
	std::set<std::string_view> names, nodes;
	auto                       limb = Limb::kHead;
	for (std::size_t i = 0; i < kLimbCount; ++i, limb = Next(limb)) {
		names.insert(Info(limb).name);
		CHECK(Info(limb).nodes[0] != nullptr);
		nodes.insert(Info(limb).nodes[0]);
	}
	CHECK(limb == Limb::kHead);
	CHECK(names.size() == kLimbCount);
	CHECK(nodes.size() == kLimbCount);
}

static void Results()
{
	for (std::size_t chosen = 0; chosen < kLimbCount; ++chosen) {
		const auto limb = static_cast<Limb>(chosen);
		CHECK(Classify(limb, {}, false) == Result::kNothing);
		for (std::size_t lost = 0; lost < kLimbCount; ++lost) {
			std::array<bool, kLimbCount> cut{};
			cut[lost] = true;
			CHECK(Classify(limb, cut, true) == (lost == chosen ? Result::kRight : Result::kWrong));
			cut[chosen] = true;  // the right limb plus an extra one is still a failure
			CHECK(Classify(limb, cut, true) == (lost == chosen ? Result::kRight : Result::kWrong));
		}
	}
	// A head cut that leaves the head bone visible.
	CHECK(Classify(Limb::kHead, {}, true) == Result::kRight);
	CHECK(Classify(Limb::kLeftArm, {}, true) == Result::kWrong);

	Tally tally;
	tally.Add(true);
	tally.Add(false);
	CHECK(tally.right == 1 && tally.total == 2);
}

static void Time()
{
	TimeOwner owner;
	float     game = 1.0f;
	const auto run = [&](TimeOwner::Change c) {
		if (c.apply) {
			game = c.speed;
		}
		return c;
	};
	run(owner.Cycle(game, 0.1f));
	CHECK(owner.Mode() == TimeMode::kSlow && Near(game, 0.1f));
	run(owner.Cycle(game, 0.1f));
	CHECK(owner.Mode() == TimeMode::kStop && game == 0.0f);
	run(owner.Cycle(game, 0.1f));
	CHECK(owner.Mode() == TimeMode::kNormal && game == 1.0f);

	// Another mod already slowed time: refuse and leave it alone.
	game = 0.3f;
	CHECK(run(owner.Cycle(game, 0.1f)).blocked);
	CHECK(owner.Mode() == TimeMode::kNormal && game == 0.3f);

	// Another mod takes over while we are slow: let go without touching its speed.
	game = 1.0f;
	run(owner.Cycle(game, 0.1f));
	game = 0.5f;
	CHECK(owner.Refresh(game));
	CHECK(!owner.Refresh(game));
	CHECK(!run(owner.Release(game)).apply && game == 0.5f);

	// A killmove resets the speed to normal while we are stopped.
	game = 1.0f;
	run(owner.Cycle(game, 0.1f));
	run(owner.Cycle(game, 0.1f));
	game = 1.0f;
	run(owner.Cycle(game, 0.1f));
	CHECK(owner.Mode() == TimeMode::kSlow && Near(game, 0.1f));
	run(owner.Release(game));
	CHECK(game == 1.0f && owner.Mode() == TimeMode::kNormal);
}

static void Config()
{
	std::vector<std::string> problems;
	std::istringstream       good("; note\r\n[Keys]\r\niKeyTime = 30 ; A\r\n\r\nfSlowSpeed=0.25\r\n");
	auto                     s = ReadSettings(good, problems);
	CHECK(problems.empty());
	CHECK(s.keyTime == 30 && s.keyLimb == 48 && s.keyCut == 37 && Near(s.slowSpeed, 0.25f));

	std::istringstream bad("iKeyTime=abc\niKeyCut=0\niKeyLimb=999\nfSlowSpeed=nan\nwhat\nother=1\n");
	s = ReadSettings(bad, problems);
	CHECK(problems.size() == 6);
	CHECK(s.keyTime == 47 && s.keyLimb == 48 && s.keyCut == 37 && Near(s.slowSpeed, 0.1f));

	problems.clear();
	std::istringstream range("fSlowSpeed=0.01\n");
	CHECK(Near(ReadSettings(range, problems).slowSpeed, 0.10f));
}

int main()
{
	Limbs();
	Results();
	Time();
	Config();
	std::cout << (failures ? "FAILED\n" : "all logic tests passed\n");
	return failures != 0;
}
