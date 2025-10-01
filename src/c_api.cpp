#include "orderbook/c_api.h"
#include "orderbook/engine.hpp"

#include <memory>

struct ob_engine { std::unique_ptr<ob::Engine> impl; };

extern "C" {

ob_engine* ob_create_engine(size_t queue_capacity) {
	ob_engine* e = new ob_engine{std::make_unique<ob::Engine>(queue_capacity)};
	return e;
}

void ob_destroy_engine(ob_engine* e) {
	if (!e) return;
	delete e;
}

int ob_submit_order(ob_engine* e, ob_order_id_t id, int side, ob_price_t px, ob_qty_t qty, uint64_t ts_ns) {
	if (!e) return 0;
	ob::Order ord{static_cast<ob::OrderId>(id), side==0?ob::Side::Buy:ob::Side::Sell, static_cast<ob::Price>(px), static_cast<ob::Quantity>(qty), ts_ns};
	return e->impl->submit_order(ord) ? 1 : 0;
}

int ob_submit_cancel(ob_engine* e, ob_order_id_t id, uint64_t ts_ns) {
	if (!e) return 0;
	(void)ts_ns;
	return e->impl->submit_cancel(static_cast<ob::OrderId>(id)) ? 1 : 0;
}

void ob_engine_run_once(ob_engine* e) {
	if (!e) return;
	e->impl->run_once();
}

void ob_engine_drain(ob_engine* e) {
	if (!e) return;
	e->impl->drain();
}

void ob_get_metrics(ob_engine* e, double* avg_latency_us, double* p99_latency_us, double* throughput_kops,
					 size_t* total_orders, size_t* total_trades, size_t* live_orders, size_t* memory_bytes) {
	if (!e) return;
	auto& m = e->impl->metrics();
	auto [avg,p99] = m.avg_and_p99_us();
	if (avg_latency_us) *avg_latency_us = avg;
	if (p99_latency_us) *p99_latency_us = p99;
	if (throughput_kops) {
		// Approx throughput = orders / second from last snapshot; here we just derive from total and assume 1s window for demo
		*throughput_kops = (double)m.order_count() / 1000.0;
	}
	if (total_orders) *total_orders = m.order_count();
	if (total_trades) *total_trades = m.trade_count();
	if (live_orders) *live_orders = m.live_orders();
	if (memory_bytes) *memory_bytes = m.memory_bytes();
}

}


