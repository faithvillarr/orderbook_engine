#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace ob {
	class Metrics {
	public:
		void on_order_latency_ns(std::uint64_t ns) {
			order_count_.fetch_add(1, std::memory_order_relaxed);
			total_latency_ns_.fetch_add(ns, std::memory_order_relaxed);
			// Record rough histogram by reservoir sampling of last N
			const std::size_t idx = latencies_head_.fetch_add(1, std::memory_order_relaxed) % kReservoir;
			latencies_[idx].store(ns, std::memory_order_relaxed);
		}

		void on_trade() { trade_count_.fetch_add(1, std::memory_order_relaxed); }
		void on_live_orders(std::size_t n) { live_orders_.store(n, std::memory_order_relaxed); }
		void on_memory(std::size_t bytes) { memory_bytes_.store(bytes, std::memory_order_relaxed); }

		std::size_t order_count() const { return order_count_.load(std::memory_order_relaxed); }
		std::size_t trade_count() const { return trade_count_.load(std::memory_order_relaxed); }
		std::size_t live_orders() const { return live_orders_.load(std::memory_order_relaxed); }
		std::size_t memory_bytes() const { return memory_bytes_.load(std::memory_order_relaxed); }

		std::pair<double,double> avg_and_p99_us() const {
			const std::size_t count = order_count_.load(std::memory_order_relaxed);
			const std::uint64_t total_ns = total_latency_ns_.load(std::memory_order_relaxed);
			double avg_us = count ? (double)total_ns / (double)count / 1000.0 : 0.0;
			// compute approx p99 from reservoir
			std::vector<std::uint64_t> sample;
			sample.reserve(kReservoir);
			for (std::size_t i = 0; i < kReservoir; ++i) {
				sample.push_back(latencies_[i].load(std::memory_order_relaxed));
			}
			std::sort(sample.begin(), sample.end());
			const std::size_t idx = sample.size() ? (sample.size()*99)/100 : 0;
			double p99_us = sample.size() ? (double)sample[idx] / 1000.0 : 0.0;
			return {avg_us, p99_us};
		}
	private:
		static constexpr std::size_t kReservoir = 8192;
		std::atomic<std::size_t> order_count_{0};
		std::atomic<std::size_t> trade_count_{0};
		std::atomic<std::size_t> live_orders_{0};
		std::atomic<std::size_t> memory_bytes_{0};
		std::atomic<std::uint64_t> total_latency_ns_{0};
		std::atomic<std::size_t> latencies_head_{0};
		std::atomic<std::uint64_t> latencies_[kReservoir]{};
	};
}


