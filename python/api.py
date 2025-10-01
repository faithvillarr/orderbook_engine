import ctypes
import os
from ctypes import c_size_t, c_uint64, c_int64, c_int, c_double, c_void_p

_lib = None

def _load_lib():
	global _lib
	if _lib is not None:
		return _lib
	root = os.path.dirname(os.path.dirname(__file__))
	candidates = [
		os.path.join(root, 'build', 'src', 'liborderbook_core.dylib'),
		os.path.join(root, 'build', 'liborderbook_core.dylib'),
		os.path.join(root, 'install', 'lib', 'liborderbook_core.dylib'),
	]
	for libpath in candidates:
		if os.path.exists(libpath):
			_lib = ctypes.cdll.LoadLibrary(libpath)
			return _lib
	raise FileNotFoundError("liborderbook_core.dylib not found. Build the project first.")

class Engine:
	def __init__(self, capacity: int = 1<<20):
		lib = _load_lib()
		lib.ob_create_engine.restype = c_void_p
		self._e = c_void_p(lib.ob_create_engine(c_size_t(capacity)))

	def __del__(self):
		lib = _load_lib()
		if getattr(self, '_e', None):
			lib.ob_destroy_engine(self._e)
			self._e = None

	def submit_order(self, order_id: int, side: int, price: int, qty: int, ts_ns: int) -> bool:
		lib = _load_lib()
		return bool(lib.ob_submit_order(self._e, c_uint64(order_id), c_int(side), c_int64(price), c_int64(qty), c_uint64(ts_ns)))

	def submit_cancel(self, order_id: int, ts_ns: int) -> bool:
		lib = _load_lib()
		return bool(lib.ob_submit_cancel(self._e, c_uint64(order_id), c_uint64(ts_ns)))

	def run_once(self):
		_load_lib().ob_engine_run_once(self._e)

	def drain(self):
		_load_lib().ob_engine_drain(self._e)

	def metrics(self):
		lib = _load_lib()
		avg = c_double(); p99 = c_double(); thr = c_double()
		to = c_size_t(); tt = c_size_t(); lo = c_size_t(); mem = c_size_t()
		lib.ob_get_metrics(self._e, ctypes.byref(avg), ctypes.byref(p99), ctypes.byref(thr), ctypes.byref(to), ctypes.byref(tt), ctypes.byref(lo), ctypes.byref(mem))
		return {
			"avg_latency_us": avg.value,
			"p99_latency_us": p99.value,
			"throughput_kops": thr.value,
			"total_orders": to.value,
			"total_trades": tt.value,
			"live_orders": lo.value,
			"memory_bytes": mem.value,
		}

if __name__ == "__main__":
	import csv, time
	eng = Engine()
	start = time.time()
	csv_path = os.environ.get("ORDERS_CSV")
	if csv_path and os.path.exists(csv_path):
		with open(csv_path) as f:
			for row in csv.DictReader(f):
				eng.submit_order(int(row['id']), int(row['side']), int(row['price']), int(row['qty']), int(time.time_ns()))
				eng.run_once()
		eng.drain()
	m = eng.metrics()
	elapsed = time.time() - start
	print("Python stress complete in %.3fs" % elapsed)
	print(m)
