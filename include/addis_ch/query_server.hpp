#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "addis_ch/contraction_hierarchies.hpp"

namespace addis_ch {

/** Immutable request data suitable for a network adapter or direct callers. */
struct RouteRequest {
    NodeId source;
    NodeId target;
};

/**
 * Thread-safe asynchronous CH query service.
 *
 * The hierarchy is immutable after preprocessing, so workers read its CSR
 * arrays without locks. Only the small FIFO submission queue is synchronized.
 * This class is deliberately transport-agnostic: an HTTP, gRPC, or binary
 * protocol adapter can convert a request into `submit` without entering the
 * routing hot path.
 */
class QueryServer {
public:
    /** `hierarchy` must outlive all submitted work; shared ownership enforces it. */
    explicit QueryServer(std::shared_ptr<const ContractionHierarchies> hierarchy,
                         std::size_t worker_count = std::thread::hardware_concurrency());
    ~QueryServer();

    QueryServer(const QueryServer&) = delete;
    QueryServer& operator=(const QueryServer&) = delete;

    /** Queues one route query and returns its result or propagated exception. */
    [[nodiscard]] std::future<ContractionHierarchyResult> submit(RouteRequest request);

    /** Number of worker threads owned by this service. */
    [[nodiscard]] std::size_t worker_count() const noexcept { return workers_.size(); }

private:
    void worker_loop();

    std::shared_ptr<const ContractionHierarchies> hierarchy_;
    std::mutex mutex_;
    std::condition_variable work_available_;
    std::deque<std::function<void()>> tasks_;
    bool stopping_ = false;
    std::vector<std::thread> workers_;
};

}  // namespace addis_ch
