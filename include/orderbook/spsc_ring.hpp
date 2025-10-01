#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <type_traits>
#include <vector>

namespace ob {
	template <typename T>
	class SpscRing {
		static_assert(std::is_trivially_copyable<T>::value || std::is_move_constructible<T>::value,
			"T must be trivially copyable or move constructible");
	public:
		explicit SpscRing(std::size_t capacity)
			: capacity_(capacity), mask_(capacity - 1), buffer_(capacity) {
			// capacity must be power of two
		}

		bool try_push(const T& v) {
			const auto head = head_.load(std::memory_order_relaxed);
			const auto next = head + 1;
			if (next - tail_.load(std::memory_order_acquire) > capacity_) return false;
			buffer_[head & mask_] = v;
			head_.store(next, std::memory_order_release);
			return true;
		}

		bool try_push(T&& v) {
			const auto head = head_.load(std::memory_order_relaxed);
			const auto next = head + 1;
			if (next - tail_.load(std::memory_order_acquire) > capacity_) return false;
			buffer_[head & mask_] = std::move(v);
			head_.store(next, std::memory_order_release);
			return true;
		}

		std::optional<T> try_pop() {
			const auto tail = tail_.load(std::memory_order_relaxed);
			if (head_.load(std::memory_order_acquire) == tail) return std::nullopt;
			T v = std::move(buffer_[tail & mask_]);
			tail_.store(tail + 1, std::memory_order_release);
			return v;
		}

		bool empty() const { return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire); }
		std::size_t size() const { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
		std::size_t capacity() const { return capacity_; }
	private:
		std::size_t capacity_;
		std::size_t mask_;
		std::vector<T> buffer_;
		std::atomic<std::size_t> head_{0};
		std::atomic<std::size_t> tail_{0};
	};
}


