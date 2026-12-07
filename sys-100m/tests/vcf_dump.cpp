// vcf_dump fs cutoff res amp hz secs: the 110 VCF fed a sine at its mixer node (IC7A's output), one sample per line.
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "cm/vcf110.h"

int main(int argc, char **argv)
{
	if (argc < 7)
		return 1;
	const double fs = std::atof(argv[1]), cut = std::atof(argv[2]), res = std::atof(argv[3]), amp = std::atof(argv[4]), hz = std::atof(argv[5]),
	             secs = std::atof(argv[6]);
	cm::Vcf110 f;
	f.prepare(fs);
	f.setResonance(res);
	for (int i = 0; i < int(secs * fs); ++i)
		std::printf("%.9f\n", f.tick(amp * std::sin(2 * M_PI * hz * i / fs), cut));
	return 0;
}
