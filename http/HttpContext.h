#ifndef NETLIB_HTTP_HTTPCONTEXT_H
#define NETLIB_HTTP_HTTPCONTEXT_H

#include "base/Types.h"
#include "net/Buffer.h"
#include <map>

class HttpContext
{
public:
    enum Method
    {
        kInvalid, kGet, kPost, kHead, kPut, kDelete
    };
    enum Version
    {
        kUnknown, kHttp10, kHttp11
    };

    HttpContext()
        : state_(kExpectRequestLine),
          method_(kInvalid),
          version_(kUnknown)
    {
    }

    bool parseRequest(Buffer* buf);

    bool gotAll() const { return state_ == kGotAll; }
    void reset()
    {
        state_ = kExpectRequestLine;
        method_ = kInvalid;
        version_ = kUnknown;
        path_.clear();
        query_.clear();
        headers_.clear();
        body_.clear();
    }

    Method method() const { return method_; }
    Version version() const { return version_; }
    const std::string& path() const { return path_; }
    const std::string& query() const { return query_; }
    const std::string& body() const { return body_; }

    std::string getHeader(const std::string& field) const
    {
        auto it = headers_.find(field);
        return it != headers_.end() ? it->second : std::string();
    }

    const std::map<std::string, std::string>& headers() const { return headers_; }

private:
    enum ParseState
    {
        kExpectRequestLine,
        kExpectHeaders,
        kExpectBody,
        kGotAll,
    };

    bool parseRequestLine(const char* begin, const char* end);
    bool parseHeaders(Buffer* buf);
    bool parseBody(Buffer* buf);

    ParseState state_;
    Method method_;
    Version version_;
    std::string path_;
    std::string query_;
    std::map<std::string, std::string> headers_;
    std::string body_;
    size_t contentLength_ = 0;
};

#endif
