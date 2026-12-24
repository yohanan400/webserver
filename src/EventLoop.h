#pragma once
#include <memory>

#include "middleware/Middleware.h"
#include "net/Acceptor.h"
#include "threadpool/ThreadPool.h"
#include "router/Router.h"
class EventLoop
{
public:
    EventLoop(MiddlewarePipeline&, ThreadPool&, Acceptor&);
    void removeConnection(std::shared_ptr<SSLSocket> conn);
    void loop(Router&);

private:
    MiddlewarePipeline& _middleware;
    ThreadPool& _threadPool;
    Acceptor& _acceptor;
    int _epollFd;
    std::mutex _mutex;
    std::unordered_map<int, std::shared_ptr<SSLSocket>> _connections;
    void addConnection(std::shared_ptr<SSLSocket> conn);
    void rearmConnection(std::shared_ptr<SSLSocket> conn);

    class Guard
    {
    public:
        Guard(EventLoop &ev, std::shared_ptr<SSLSocket> conn) : _conn(conn), _is_active(true), _ev(ev) {}
        void set_not_active(){_is_active = false;}
        ~Guard()
        {
            if (_is_active)
            {
                _ev.rearmConnection(_conn);
            }
        }
    private:
        std::shared_ptr<SSLSocket> _conn;
        bool _is_active;
        EventLoop &_ev;
    };
};
