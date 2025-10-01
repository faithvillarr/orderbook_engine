#pragma once

#include <cstdint>
#include <string>
#include <optional>
#include <chrono>

namespace ob {
	enum class Side : uint8_t { Buy = 0, Sell = 1 };

	using OrderId = std::uint64_t;
	using Price = std::int64_t;      // price in integer ticks
	using Quantity = std::int64_t;   // quantity in integer lots

	struct Order {
		OrderId id;
		Side side;
		Price price;
		Quantity qty;
		std::uint64_t ts_ns; // submission timestamp (ns)
	};

	struct Trade {
		OrderId maker_id;
		OrderId taker_id;
		Price price;
		Quantity qty;
		std::uint64_t ts_ns;
	};

	struct Cancel {
		OrderId id;
		std::uint64_t ts_ns;
	};

	struct MetricsSnapshot {
		double avg_latency_us{0.0};
		double p99_latency_us{0.0};
		double throughput_kops{0.0};
		std::size_t total_orders{0};
		std::size_t total_trades{0};
		std::size_t live_orders{0};
		std::size_t memory_bytes{0};
		std::uint64_t wall_time_ns{0};
	};

	inline std::uint64_t now_ns() {
		using namespace std::chrono;
		return duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
	}
}


