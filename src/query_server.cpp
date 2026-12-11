#include "addis_ch/query_server.hpp"

#include <algorithm>
#include <exception>
#include <stdexcept>
#include <utility>

namespace addis_ch {

QueryServer::QueryServer(std::shared_ptr<const ContractionHierarchies> hierarchy,
                         std::size_t worker_count)
    : hierarchy_(std::move(hierarchy)) {
    if (!hierarchy_) {
        throw std::invalid_argument("QueryServer requires a hierarchy");
    }
    // hardware_concurrency may legally return zero. One worker preserves a
    // useful service on constrained containers and unusual embedded targets.
    worker_count = std::max<std::size_t>(worker_count, 1U);
    workers_.reserve(worker_count);
    for (std::size_t worker = 0; worker < worker_count; ++worker) {
        workers_.emplace_back(&QueryServer::worker_loop, this);
    }
}

QueryServer::~QueryServer() {
    {
        std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    work_available_.notify_all();
    for (std::thread& worker : workers_) {
        worker.join();
    }
}

std::future<ContractionHierarchyResult> QueryServer::submit(RouteRequest request) {
    auto promise = std::make_shared<std::promise<ContractionHierarchyResult>>();
    std::future<ContractionHierarchyResult> future = promise->get_future();
    {
        std::lock_guard lock(mutex_);
        if (stopping_) {
            throw std::runtime_error("cannot submit to a stopping QueryServer");
        }
        // std::function needs a copyable target. The shared promise makes the
        // queued closure copyable while preserving one-result ownership.
        tasks_.emplace_back([hierarchy = hierarchy_, request, promise] {
            try {
                promise->set_value(hierarchy->query(request.source, request.target));
            } catch (...) {
                promise->set_exception(std::current_exception());
            }
        });
    }
    work_available_.notify_one();
    return future;
}

void QueryServer::worker_loop() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock lock(mutex_);
            work_available_.wait(lock, [this] { return stopping_ || !tasks_.empty(); });
            if (stopping_ && tasks_.empty()) {
                return;
            }
            task = std::move(tasks_.front());
            tasks_.pop_front();
        }
        // Execute outside the mutex so expensive CSR scans never serialize
        // independent clients.
        task();
    }
}

}  // namespace addis_ch
