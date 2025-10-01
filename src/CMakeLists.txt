add_library(orderbook_core SHARED
	order_book.cpp
	engine.cpp
	c_api.cpp
)

target_include_directories(orderbook_core PUBLIC
	${CMAKE_CURRENT_LIST_DIR}/../include
)

target_compile_options(orderbook_core PRIVATE
	$<$<CXX_COMPILER_ID:Clang,AppleClang,GNU>:-O3 -march=native -mtune=native -fno-exceptions -fno-rtti>
)

add_executable(ob_benchmark
	main_benchmark.cpp
)

target_link_libraries(ob_benchmark PRIVATE orderbook_core)

install(TARGETS orderbook_core ob_benchmark
	RUNTIME DESTINATION bin
	LIBRARY DESTINATION lib
	ARCHIVE DESTINATION lib
)
