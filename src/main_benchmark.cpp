#include "orderbook/engine.hpp"
#include <cstdio>
#include <random>
#include <chrono>

int main() {
	ob::Engine eng(1u<<20);
	std::mt19937_64 rng(42);
	std::uniform_int_distribution<int> side_dist(0,1);
	std::uniform_int_distribution<int> px_dist(9900,10100);
	std::uniform_int_distribution<int> qty_dist(1,10);

	const std::size_t N = 500000; // half a million orders
	auto t0 = std::chrono::steady_clock::now();
	for (std::size_t i=1;i<=N;++i) {
		ob::Order o{(ob::OrderId)i, side_dist(rng)==0?ob::Side::Buy:ob::Side::Sell, (ob::Price)px_dist(rng), (ob::Quantity)qty_dist(rng), ob::now_ns()};
		while (!eng.submit_order(o)) { eng.run_once(); }
		eng.run_once();
	}
	eng.drain();
	auto t1 = std::chrono::steady_clock::now();
	double sec = std::chrono::duration<double>(t1-t0).count();
	auto& m = eng.metrics();
	auto ap = m.avg_and_p99_us();
	std::printf("Orders: %zu, Trades: %zu, Live: %zu\n", m.order_count(), m.trade_count(), m.live_orders());
	std::printf("Latency avg(us): %.3f p99(us): %.3f\n", ap.first, ap.second);
	std::printf("Throughput (orders/s): %.0f\n", m.order_count() / sec);
	std::printf("Memory (bytes): %zu\n", m.memory_bytes());
	return 0;
}


