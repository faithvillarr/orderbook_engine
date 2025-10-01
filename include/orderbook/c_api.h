#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t ob_order_id_t;
typedef int64_t ob_price_t;
typedef int64_t ob_qty_t;

typedef struct ob_engine ob_engine;

ob_engine* ob_create_engine(size_t queue_capacity);
void ob_destroy_engine(ob_engine* e);

int ob_submit_order(ob_engine* e, ob_order_id_t id, int side /*0 buy 1 sell*/, ob_price_t px, ob_qty_t qty, uint64_t ts_ns);
int ob_submit_cancel(ob_engine* e, ob_order_id_t id, uint64_t ts_ns);

void ob_engine_run_once(ob_engine* e);
void ob_engine_drain(ob_engine* e);

// metrics
void ob_get_metrics(ob_engine* e, double* avg_latency_us, double* p99_latency_us, double* throughput_kops,
					 size_t* total_orders, size_t* total_trades, size_t* live_orders, size_t* memory_bytes);

#ifdef __cplusplus
}
#endif


