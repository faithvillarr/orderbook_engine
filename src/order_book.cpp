#include "orderbook/order_book.hpp"

#include <cassert>

namespace ob {
	std::size_t OrderBook::add_order(const Order& ord, std::vector<Trade>& out_trades) {
		std::size_t trades = 0;
		Order incoming = ord;
		if (incoming.side == Side::Buy) {
			while (incoming.qty > 0 && !asks_.empty()) {
				auto it = asks_.begin();
				if (it->first > incoming.price) break; // best ask worse than limit
				auto& q = it->second;
				while (incoming.qty > 0 && !q.empty()) {
					Order& maker = q.front();
					const Quantity exec = std::min(incoming.qty, maker.qty);
					out_trades.push_back({maker.id, incoming.id, maker.price, exec, now_ns()});
					trades++;
					incoming.qty -= exec;
					maker.qty -= exec;
					metrics_.on_trade();
					if (maker.qty == 0) {
						order_index_.erase(maker.id);
						q.pop_front();
					}
				}
				if (q.empty()) asks_.erase(it);
			}
			if (incoming.qty > 0) {
				auto& lvl = bids_[incoming.price];
				lvl.push_back(incoming);
				order_index_[incoming.id] = {Side::Buy, {incoming.price, lvl.size()-1}};
			}
		} else { // Sell
			while (incoming.qty > 0 && !bids_.empty()) {
				auto it = bids_.begin();
				if (it->first < incoming.price) break; // best bid worse than limit
				auto& q = it->second;
				while (incoming.qty > 0 && !q.empty()) {
					Order& maker = q.front();
					const Quantity exec = std::min(incoming.qty, maker.qty);
					out_trades.push_back({maker.id, incoming.id, maker.price, exec, now_ns()});
					trades++;
					incoming.qty -= exec;
					maker.qty -= exec;
					metrics_.on_trade();
					if (maker.qty == 0) {
						order_index_.erase(maker.id);
						q.pop_front();
					}
				}
				if (q.empty()) bids_.erase(it);
			}
			if (incoming.qty > 0) {
				auto& lvl = asks_[incoming.price];
				lvl.push_back(incoming);
				order_index_[incoming.id] = {Side::Sell, {incoming.price, lvl.size()-1}};
			}
		}
		metrics_.on_live_orders(live_orders());
		metrics_.on_memory(memory_bytes());
		return trades;
	}

	bool OrderBook::cancel_order(OrderId id) {
		auto it = order_index_.find(id);
		if (it == order_index_.end()) return false;
		Side s = it->second.first;
		Price p = it->second.second.first;
		std::size_t idx = it->second.second.second;
		if (s == Side::Buy) {
			auto lvl = bids_.find(p);
			if (lvl == bids_.end() || idx >= lvl->second.size()) return false;
			// linear search to locate since indices shift on fills; remove by id
			auto& dq = lvl->second;
			for (auto dit = dq.begin(); dit != dq.end(); ++dit) {
				if (dit->id == id) { dq.erase(dit); break; }
			}
			if (dq.empty()) bids_.erase(lvl);
		} else {
			auto lvl = asks_.find(p);
			if (lvl == asks_.end() || idx >= lvl->second.size()) return false;
			auto& dq = lvl->second;
			for (auto dit = dq.begin(); dit != dq.end(); ++dit) {
				if (dit->id == id) { dq.erase(dit); break; }
			}
			if (dq.empty()) asks_.erase(lvl);
		}
		order_index_.erase(it);
		metrics_.on_live_orders(live_orders());
		metrics_.on_memory(memory_bytes());
		return true;
	}

	std::size_t OrderBook::memory_bytes() const {
		std::size_t bytes = 0;
		for (const auto& [_, dq] : bids_) bytes += dq.size()*sizeof(Order);
		for (const auto& [_, dq] : asks_) bytes += dq.size()*sizeof(Order);
		bytes += order_index_.size()*(sizeof(OrderId)+sizeof(Side)+sizeof(Price)+sizeof(std::size_t));
		return bytes;
	}
}


