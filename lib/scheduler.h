#pragma once

#include <vector>
#include <memory>
#include <queue>
#include <type_traits>
#include <utility>

class Task {
public:
    virtual ~Task() = default;
    void run() {
        if (!executed_) {
            compute();
            executed_ = true;
        }
    }
private:
    bool executed_{false};
    virtual void compute() = 0;
};

struct TaskOrder {
    size_t idx;
    explicit TaskOrder(size_t i) : idx(i) {}
};

template<typename R>
struct FutureResult {
    Task* ptr;
    explicit FutureResult(Task* p) : ptr(p) {}
};

template<typename T>
struct StripFuture { 
    using type = std::decay_t<T>; 
};

template<typename R>
struct StripFuture<FutureResult<R>> { 
    using type = R; 
};

template<typename MemPtr , typename Obj , typename... Args , std::enable_if_t<std::is_member_pointer_v<std::decay_t<MemPtr>>, int> = 0>
decltype(auto) call_custom(MemPtr mp , Obj&& obj , Args&&... args){
    return (std::forward<Obj>(obj).*mp)(std::forward<Args>(args)...);
}

template<typename Fun , typename... Args , std::enable_if_t<!std::is_member_pointer_v<std::decay_t<Fun>>, int> = 0>
decltype(auto) call_custom(Fun&& f , Args&&... args){
    return std::forward<Fun>(f)(std::forward<Args>(args)...);
}

template<typename R>
class TaskImpl : public Task {
public:
    R get() { 
        run(); 
        return value_; 
    }
    void set(R v) { 
        value_ = v; 
    }
private:
    R value_{};
};

class TTaskScheduler {
    std::vector<std::unique_ptr<Task>> tasks_;
    std::vector<std::vector<size_t>> graph_;
    std::vector<int> inDeg_;

    template<typename T>
    static T&& unwrap(T& v) { 
        return std::forward<T>(v); 
    }

    template<typename R>
    static R unwrap(FutureResult<R>& fr) {
        auto* p = static_cast<TaskImpl<R>*>(fr.ptr);
        return p->get();
    }

    template<typename T> 
    void linkDep(const T&, size_t) {}

    template<typename R>
    void linkDep(const FutureResult<R>& fr, size_t to) {
        size_t from = findIndex(fr.ptr);
        graph_[from].push_back(to);
        ++inDeg_[to];
    }

    size_t findIndex(Task* p) const {
        for (size_t i = 0; i < tasks_.size(); ++i){
            if (tasks_[i].get() == p) 
                return i;
            }
        return 0;
    }

public:
    template<typename F>
    TaskOrder add(F&& fn) {
        using R = std::invoke_result_t<F>;
        struct Impl : TaskImpl<R> {
            F func;
            Impl(F&& f) : func(std::forward<F>(f)) {}
            void compute() override {
                this->set(call_custom(func));
            }
        };
        size_t id = tasks_.size();
        tasks_.emplace_back(new Impl(std::forward<F>(fn)));
        graph_.emplace_back();
        inDeg_.push_back(0);
        return TaskOrder(id);
    }

    template<typename F, typename A1>
    TaskOrder add(F&& fn, A1&& a1) {
        using Arg1 = typename StripFuture<std::decay_t<A1>>::type;
        using R = std::invoke_result_t<F, Arg1>;
        struct Impl : TaskImpl<R> {
            F func; 
            std::decay_t<A1> p1;
            Impl(F&& f, A1&& v1) : func(std::forward<F>(f)), p1(std::forward<A1>(v1)) {}
            void compute() override {
                Arg1 v1 = TTaskScheduler::unwrap(p1);
                this->set(call_custom(func, v1));
            }
        };
        size_t id = tasks_.size();
        tasks_.emplace_back(new Impl(std::forward<F>(fn), std::forward<A1>(a1)));
        graph_.emplace_back();
        inDeg_.push_back(0);
        linkDep(a1, id);
        return TaskOrder(id);
    }

    template<typename F, typename A1, typename A2>
    TaskOrder add(F&& fn, A1&& a1, A2&& a2) {
        using Arg1 = typename StripFuture<std::decay_t<A1>>::type;
        using Arg2 = typename StripFuture<std::decay_t<A2>>::type;
        using R = std::invoke_result_t<F, Arg1, Arg2>;
        struct Impl : TaskImpl<R> {
            F func; 
            std::decay_t<A1> p1; 
            std::decay_t<A2> p2;
            Impl(F&& f, A1&& v1, A2&& v2) : func(std::forward<F>(f)), p1 (std::forward<A1>(v1)), p2 (std::forward<A2>(v2)) {}
            void compute() override {
                Arg1 v1 = TTaskScheduler::unwrap(p1);
                Arg2 v2 = TTaskScheduler::unwrap(p2);
                this->set(call_custom(func, v1, v2));
            }
        };
        size_t id = tasks_.size();
        tasks_.emplace_back(new Impl(std::forward<F>(fn), std::forward<A1>(a1), std::forward<A2>(a2)));
        graph_.emplace_back();
        inDeg_.push_back(0);
        linkDep(a1, id);
        linkDep(a2, id);
        return TaskOrder(id);
    }
    template<typename R>
    FutureResult<R> getFutureResult(const TaskOrder& id) {
        return FutureResult<R>(tasks_[id.idx].get());
    }

    template<typename R>
    R getResult(const TaskOrder& id) {
        auto* t = static_cast<TaskImpl<R>*>(tasks_[id.idx].get());
        return t->get();
    }

    void executeAll() {
        auto deg = inDeg_;
        std::queue<size_t> q;
        for (size_t i = 0; i < deg.size(); ++i){
            if (deg[i] == 0) 
                q.push(i);
        }
        while (!q.empty()) {
            size_t u = q.front(); 
            q.pop();
            tasks_[u]->run();
            for (size_t v : graph_[u]){
                if (--deg[v] == 0) 
                    q.push(v);
            }
        }
    }
};
