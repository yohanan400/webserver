#include "SSLSocket.h"
#include <cerrno>
#include <openssl/err.h>
#include <stdexcept>
#include "utils/Logger.h"

SSL_CTX * SSLSocket::_ctx = nullptr;

SSLSocket::SSLSocket(const int fd, const std::string& ip) : Socket(fd, ip)
{
    _ssl = SSL_new(_ctx);
    SSL_set_fd(_ssl, _fd);

    int ret = SSL_accept(_ssl);
    if (ret <= 0)
        throw std::runtime_error("SSL handshake failed");
}

SSLSocket::SSLSocket(SSLSocket&& other) noexcept : Socket(std::move(other)), _ssl(other._ssl)
{
    other._ssl = nullptr;
}

ssize_t SSLSocket::send(const void *buf, const size_t len, int flags)
{
    (void)flags;
    return SSL_write(_ssl, buf, static_cast<int>(len));
}

ssize_t SSLSocket::recv(void *buf, const size_t len, int flags)
{
    (void)flags;
    ERR_clear_error();
    const int bytes_read = SSL_read(_ssl, buf, static_cast<int>(len));

    if (bytes_read > 0) return bytes_read;

    const int err = SSL_get_error(_ssl, bytes_read);

    if (err == SSL_ERROR_WANT_READ) { // no more bytes to read for now
        Logger::debug("SSL_ERROR_WANT_READ: Waiting for HTTP request (WANT_READ)...");
        errno = EAGAIN;
        return -1;
    }

    if (err == SSL_ERROR_ZERO_RETURN) { // clean close by client
        Logger::debug("SSL_ERROR_ZERO_RETURN: Client closed connection.");
        return 0;
    }

    if (err == SSL_ERROR_SYSCALL)
    {
        /*
         * SSL_ERROR_SYSCALL handling for specific errno values:
         * 1. errno == 0: Unexpected EOF. The peer closed the underlying TCP connection
         *    without sending a TLS close_notify alert (common in OpenSSL < 1.1.1e).
         * 2. errno == EAGAIN / EWOULDBLOCK: Usually caused by a blocking socket hitting
         *    SO_RCVTIMEO/SO_SNDTIMEO, a stale errno from a prior syscall, or a custom BIO
         *    failing to set BIO_FLAGS_SHOULD_RETRY.
         */
        const int savedErrno = errno == 0 || errno == EAGAIN || errno == EWOULDBLOCK ? EIO : errno;
        Logger::debug("SSL_ERROR_SYSCALL: Connection closed improperly.");
        errno = savedErrno;
        return -1;
    }

    if (err == SSL_ERROR_SSL)
    {
        const auto error = ERR_get_error();

        if ( ERR_GET_REASON(error) == SSL_R_UNEXPECTED_EOF_WHILE_READING)
        {
            Logger::debug("SSL_ERROR_SSL: The client had closed the connection without close_notify");
        } else {
            char ssl_err_buf[256];
            ERR_error_string_n(error, ssl_err_buf, sizeof(ssl_err_buf));
            Logger::error("SSL_ERROR_SSL: SSL connection closed improperly: \n" + std::string(ssl_err_buf));
        }

        errno = EPROTO;
        return -1;
    }

    if (err == SSL_ERROR_WANT_WRITE) // As for now treated like error
    {
        Logger::debug("SSL_ERROR_WANT_WRITE: OpenSSL need to write something.. (WANT_WRITE)...");
        errno = EIO;
        return -1;
    }

    const auto error = ERR_get_error();
    char ssl_err_buf[256];
    ERR_error_string_n(error, ssl_err_buf, sizeof(ssl_err_buf));

    Logger::error("SSL read error code: " + std::string(ssl_err_buf) + " Err information: " + std::to_string(err));
    errno = EIO;
    return -1;
}

void SSLSocket::initCTX(const std::string& cert, const std::string& key)
{
    SSL_library_init();
    SSL_load_error_strings();

    _ctx = SSL_CTX_new(TLS_server_method());
    if (!_ctx)
        throw std::runtime_error("Failed to create SSL context");

    if (SSL_CTX_use_certificate_file(_ctx, cert.c_str(), SSL_FILETYPE_PEM) <= 0)
        throw std::runtime_error("Failed to load certificate");

    if (SSL_CTX_use_PrivateKey_file(_ctx, key.c_str(), SSL_FILETYPE_PEM) <= 0)
        throw std::runtime_error("Failed to load private key");
}

void SSLSocket::cleanupCTX()
{
    SSL_CTX_free(_ctx);
    _ctx = nullptr;
}

SSLSocket::~SSLSocket()
{
    if (_ssl)
    {
        SSL_shutdown(_ssl);
        SSL_free(_ssl);
        _ssl = nullptr;
    }
}