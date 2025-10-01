#pragma once

#include "types.hpp"
#include "metrics.hpp"

#include <map>
#include <deque>
#include <unordered_map>

namespace ob {
	class OrderBook {
	public:
		explicit OrderBook(Metrics& metrics) : metrics_(metrics) {}

		// Returns number of trades generated
		std::size_t add_order(const Order& ord, std::vector<Trade>& out_trades);
		bool cancel_order(OrderId id);

		std::size_t live_orders() const { return order_index_.size(); }
		std::size_t memory_bytes() const;
	private:
		// price -> queue of orders (FIFO at each price level)
		std::map<Price, std::deque<Order>, std::greater<Price>> bids_;
		std::map<Price, std::deque<Order>, std::less<Price>> asks_;
		std::unordered_map<OrderId, std::pair<Side, std::pair<Price, std::size_t>>> order_index_;
		Metrics& metrics_;
	};
}


