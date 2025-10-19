#include "experiment.h"
#include "timeit.h"

using Iterator = vector<double>::const_iterator;

vector <double> random_seq(size_t size) {
	random_device r;
	mt19937 gen(r());
	uniform_real_distribution<double> d(-100, 100);
	vector<double> s(size);
	for (auto& el : s) {
		el = d(gen);
	}
	return s;
}

template <typename Policy>
double avg_adjacent_policy(const vector<double>& v, Policy policy) {
	if (v.size() < 2) {
		return 0;
	}
	vector <double> diff(v.size());
	adjacent_difference(policy, v.begin(), v.end(), diff.begin());
	double sum = 0;
	sum = reduce(policy, diff.begin() + 1, diff.end(), 0.0, [](double a, double b) { return a + abs(b); });
	return sum / (v.size() - 1);
}

double avg_adjacent_nopolicy(const vector<double>& v) {
	if (v.size() < 2) {
		return 0;
	}
	vector <double> diff(v.size());
	adjacent_difference(v.begin(), v.end(), diff.begin());
	double sum = 0;
	for (size_t i = 1; i < diff.size(); i++) {
		sum += abs(diff[i]);
	}
	return sum / (v.size() - 1);
}

template<typename Iterator, typename T>
struct adjacent_difference_block {
	void operator()(Iterator first, Iterator last, bool is_first_block, T& result) const
	{
		T local_sum = 0;
		if (!is_first_block) {
			local_sum += std::abs(*first - *(first - 1));
		}
		Iterator prev = first;
		++first;
		while (first != last) {
			local_sum += std::abs(*first - *prev);
			++first;
			++prev;
		}
		result = local_sum;
	}
};

double avg_adjacent_custom(const vector<double>& v, size_t K) {
	double init = 0;
	size_t const length = v.size();
	if (length < 2) return init;
	if (K <= 0) K = 1;
	size_t const num_threads = K;
	size_t const block_size = length / num_threads;
	vector<double> results(num_threads, 0.0);
	vector<thread> threads(num_threads - 1);
	Iterator block_start = v.begin();
	for (size_t i = 0; i < (num_threads - 1); ++i)
	{
		Iterator block_end = block_start;
		advance(block_end, block_size);
		threads[i] = thread(adjacent_difference_block<Iterator, double>(), block_start,
							block_end, (i == 0), std::ref(results[i]));
		block_start = block_end;
	}
	adjacent_difference_block<Iterator, double>()(block_start, v.end(), (num_threads == 1), results[num_threads - 1]);
	for (auto& entry : threads)
		entry.join();
	double total_sum = accumulate(results.begin(), results.end(), init);
	return total_sum / (length - 1);
}

void output_avg_adjacent_custom(const vector<double>& vec) {
	unsigned int hardware_cores = thread::hardware_concurrency();
	cout << "\n3. Custom Parallel Algorithm (Hardware Threads: " << hardware_cores << ")\n";

	cout << "+-------+-----------------+\n";
	cout << "| K     | Time (ms)       |\n";
	cout << "+-------+-----------------+\n";

	double min_time = 1e30;
	int best_K = 0;
	const size_t N = vec.size();
	if (N <= 1) return;
	int max_K = hardware_cores * 2 + 4;
	if (max_K < 16) max_K = 16;
	if (max_K > 64) max_K = 64;

	for (int K = 1; K <= max_K; K = (K < 16) ? K + 1 : K + 4) {

		auto start_time = chrono::high_resolution_clock::now();

		double result_avg = avg_adjacent_custom(vec, K);

		auto end_time = chrono::high_resolution_clock::now();
		chrono::duration<double, milli> duration = end_time - start_time;
		double time_ms = duration.count();
		cout << std::format("| {:<5} | {:>15.5f} |\n", K, time_ms);

		if (time_ms < min_time) {
			min_time = time_ms;
			best_K = K;
		}
	}
	cout << "+-------+-----------------+\n";
	cout << "Best K: " << best_K << endl;
	cout << "Hardware Threads: " << hardware_cores << endl;
	cout << "Ratio (Best K / Hardware Threads): " << (best_K * 1.0) / hardware_cores << endl;
	double avg = avg_adjacent_custom(vec, best_K);
	cout << "Result for Best K=" << best_K << ": " << avg << endl;
}

void run_experiment(size_t N) {
	cout << "Experiment for N = " << N << " elements"<<endl;
	auto vec = random_seq(N);
	if (N <= 1) return;

	double result_avg = 0.0;

	cout << "\n1. Library Algorithm (No Policy)"<<endl;
	cout << "avg_adjacent_nopolicy	";
	timeit([&]() {
		result_avg = avg_adjacent_nopolicy(vec);
		});
	cout << "Result: " << result_avg << endl;

	cout << "\n2. Library Algorithm (With policies)" << endl;

	cout << "adjacent_difference(seq)	";
	timeit([&]() {
		result_avg = avg_adjacent_policy(vec, execution::seq);
		});
	cout << "Result: " << result_avg << endl << endl;

	cout << "adjacent_difference(unseq)	";
	timeit([&]() {
		result_avg = avg_adjacent_policy(vec, execution::unseq);
		});
	cout << "Result: " << result_avg << endl << endl;

	cout << "adjacent_difference(par)	";
	timeit([&]() {
		result_avg = avg_adjacent_policy(vec, execution::par);
		});
	cout << "Result: " << result_avg << endl << endl;

	cout << "adjacent_difference(par_unseq)	";
	timeit([&]() {
		result_avg = avg_adjacent_policy(vec, execution::par_unseq);
		});
	cout <<	"Result: " << result_avg << endl << endl;

	output_avg_adjacent_custom(vec);
}