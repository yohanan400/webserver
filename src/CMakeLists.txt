add_library(webserver_lib
        net/Socket.cpp
        net/Acceptor.cpp
        #threadpool/ThreadPool.cpp
        utils/Logger.cpp
        utils/RateLimiter.cpp
        utils/RateLimiter.h
        net/SSLSocket.cpp
        net/SSLSocket.h
)

target_include_directories(webserver_lib
        PUBLIC ${CMAKE_SOURCE_DIR}/src
)

add_executable(webserver main.cpp
        threadpool/ThreadPool.cpp
        threadpool/ThreadPool.h
        http/HttpRequest.cpp
        http/HttpRequest.h
        http/HttpParser.cpp
        http/HttpParser.h
        router/Router.cpp
        router/Router.h
        http/HttpResponse.cpp
        http/HttpResponse.h
        middleware/Middleware.cpp
        middleware/Middleware.h
        EventLoop.cpp
        EventLoop.h
        net/Acceptor.h)

find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

target_link_libraries(webserver_lib PUBLIC OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
target_link_libraries(webserver PRIVATE webserver_lib stdc++)