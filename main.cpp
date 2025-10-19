//Compiler: MSVC Version 19.44.35217
#include "experiment.h"
#include "timeit.h"

int main() {
	run_experiment(1000000);
	cout << endl;
	run_experiment(50000000);
	cout << endl;
	run_experiment(100000000);

	return 0;
}