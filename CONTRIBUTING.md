# Contributing Guidelines

## Development Requirements

This project requires:
- Deterministic performance - no blocking operations in critical paths
- Memory efficiency - cache-friendly data structures and minimal allocations
- Concurrent safety - lock-free algorithms where possible
- Code quality - modern C++ practices with clear documentation

## Prerequisites

- C++23 compatible compiler (MSVC 2022+, GCC 13+, Clang 16+)
- Rust 1.75+ (for API components)
- Docker & Docker Compose
- PostgreSQL client tools

## Development Setup

### Clone Repository

```bash
git clone https://github.com/revitalyr/Low-Latency_Trading_Gateway.git
cd Low-Latency_Trading_Gateway
```

### Build C++ Components

```bash
cd cpp-core
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build --config Release
```

### Run Tests

```bash
./build/Release/trading_gateway_tests
```

## Code Style

### C++ Code
- Use C++23 features where appropriate
- Follow RAII principles consistently
- Use `constexpr` and `noexcept` where possible
- Prefer `std::atomic` over mutexes for synchronization
- Use `alignas(64)` for cache line alignment of critical structures
- Follow snake_case for variables and functions
- Follow PascalCase for types and classes

### Rust Code
- Use `rustfmt` for formatting
- Prefer `?` operator over `unwrap()` in production code
- Use `Arc<Mutex<T>>` sparingly - prefer lock-free alternatives
- Follow conventional Rust naming patterns

### Documentation
- All public APIs must have Doxygen comments (C++) or rustdoc comments (Rust)
- Include performance characteristics in documentation
- Document memory ordering semantics for atomic operations
- Provide usage examples for complex APIs

## Performance Requirements

### Latency Targets
- Order entry: < 20μs average
- Order matching: < 25μs average
- Message parsing: < 5μs average
- Network I/O: < 10μs average

### Throughput Targets
- Message processing: > 500K msg/sec
- Order matching: > 100K orders/sec
- Concurrent connections: > 1000

### Memory Requirements
- Zero dynamic allocation in critical paths
- Pre-allocated memory pools for frequent operations
- Cache-friendly data layout (struct of arrays where beneficial)

## Testing

### Unit Tests
- Use Boost.UT framework for C++ tests
- Test concurrent scenarios with multiple threads
- Include performance benchmarks in test suites
- Verify memory safety with tools like Valgrind/AddressSanitizer

### Integration Tests
- Test end-to-end latency with realistic workloads
- Verify protocol compliance with wire format specifications
- Test error handling and edge cases
- Include load testing scenarios

### Performance Tests
- All performance tests must include:
  - Latency distribution (P50, P90, P99)
  - Throughput measurements
  - Memory usage tracking
  - CPU utilization metrics

## Submission Process

### 1. Create Issue
- Open an issue describing the proposed change
- Discuss implementation approach and performance implications
- Get approval from maintainers before starting work

### 2. Development
- Create feature branch: `git checkout -b feature/description`
- Implement changes with comprehensive tests
- Ensure all tests pass and performance targets are met
- Update documentation as needed

### 3. Code Review
- Submit pull request with detailed description
- Include performance benchmarks in PR description
- Address all review feedback
- Ensure CI/CD pipeline passes

### 4. Merge Requirements
- PR must have at least one approval from maintainer
- All tests must pass
- Performance regression tests must pass
- Documentation must be up to date

## Performance Review Checklist

Before submitting PR, verify:

- [ ] No dynamic memory allocation in critical paths
- [ ] Proper memory ordering for atomic operations
- [ ] Cache line alignment for frequently accessed structures
- [ ] Minimal branching in hot paths
- [ ] Efficient data structure choices
- [ ] Proper benchmarking with realistic workloads
- [ ] No performance regressions in benchmark suite

## License

By contributing to this project, you agree that your contributions will be licensed under the MIT License.
