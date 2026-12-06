// CV OUT and its port, with the bytes caught in a file:  g++ -std=c++17 -I core/src core/tests/cv_test.cpp -o cv_test -ldl
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "cm/cvout.h"
#include "cv_port.h"

static int fails = 0;
static void check(const char *what, double got, double want)
{
	const bool ok = std::fabs(got - want) < 1e-3;
	std::printf("%s %-52s %9.4f (%g)\n", ok ? "PASS" : "FAIL", what, got, want);
	fails += !ok;
}

int main()
{
	cm::CvOut m;
	m.prepare(48000);
	cm::Jack src;
	src.isOutput = true;
	auto feed = [&](double v, int mode) {
		src.out = v;
		m.jacks[0].plugged = true;
		m.jacks[0].net = {&src};
		m.controls[4].value = mode;
		m.tick({});
		return double(m.value(0));
	};
	check("no port chosen to begin with", m.port(0), -1);
	m.controls[0].value = 3;
	check("the third position is port 3 (slot 2)", m.port(0), 2);
	check("CV: 2.5 V is half scale", feed(2.5, 0), 0.5);
	check("CV: below 0 V is 0", feed(-3, 0), 0);
	check("CV: above 5 V is full", feed(9, 0), 1);
	check("BIPOLAR: 0 V sits in the middle", feed(0, 2), 0.5);
	check("BIPOLAR: -1 V is 1.5 V", feed(-1, 2), 0.3);
	check("GATE: on above 1 V", feed(10, 1), 1);
	check("GATE: a short pulse is held for the sender", feed(0, 1), 1);
	for (int i = 0; i < 600; ++i)
		feed(0, 1);
	check("GATE: then off", feed(0, 1), 0);

	const char *path = "cv_test.bytes";
	std::remove(path);
	setenv("MMPC_CV_SINK", path, 1);
	auto bytes = [&] {
		std::vector<unsigned char> b;
		if (FILE *f = std::fopen(path, "rb")) {
			for (int ch; (ch = std::fgetc(f)) != EOF;)
				b.push_back(static_cast<unsigned char>(ch));
			std::fclose(f);
		}
		return b;
	};
	{
		cm::CvPort port;
		check("nothing written before a value is sent", bytes().size(), 0);
		port.send(0, 1.0f);
		port.send(0, 1.0f);
		std::vector<unsigned char> b = bytes();
		check("one message for a value sent twice", b.size(), 6);
		check("slot 0 full: BF 00 7F BF 01 7F", b.size() == 6 && b[0] == 0xBF && b[1] == 0 && b[2] == 0x7F && b[3] == 0xBF && b[4] == 1 && b[5] == 0x7F, 1);
		port.send(3, 0.5f);
		b = bytes();
		check("slot 3 uses CC 6 and 7, high bits first", b.size() == 12 && b[7] == 6 && b[10] == 7 && (b[8] << 7 | b[11]) == 8192, 1);
		port.send(9, 1.0f);
		check("a slot the device does not have is ignored", bytes().size(), 12);
	}
	const std::vector<unsigned char> b = bytes();
	check("closing leaves the used slots at 0 V", b.size() == 24 && b[14] == 0 && b[17] == 0 && b[20] == 0 && b[23] == 0, 1);
	std::remove(path);
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
