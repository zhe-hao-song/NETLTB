#ifndef NETLIB_HTTP_HTTPREQUEST_H
#define NETLIB_HTTP_HTTPREQUEST_H

#include "base/Types.h"
#include "base/Timestamp.h"
#include <map>

class HttpRequest
{
public:
    enum Method { kInvalid, kGet, kPost, kHead, kPut, kDelete };
    enum Version { kUnknown, kHttp10, kHttp11 };

    HttpRequest()
        : method_(kInvalid),
          version_(kUnknown)
    {
    }

    void setMethod(Method m) { method_ = m; }
    Method method() const { return method_; }

    std::string methodString() const
    {
        switch (method_)
        {
        case kGet: return "GET";
        case kPost: return "POST";
        case kHead: return "HEAD";
        case kPut: return "PUT";
        case kDelete: return "DELETE";
        default: return "UNKNOWN";
        }
    }

    void setVersion(Version v) { version_ = v; }
    Version version() const { return version_; }

    void setPath(const std::string& path) { path_ = path; }
    const std::string& path() const { return path_; }

    void setQuery(const std::string& query) { query_ = query; }
    const std::string& query() const { return query_; }

    void setBody(const std::string& body) { body_ = body; }
    const std::string& body() const { return body_; }

    void addHeader(const std::string& field, const std::string& value)
    {
        headers_[field] = value;
    }

    std::string getHeader(const std::string& field) const
    {
        auto it = headers_.find(field);
        return it != headers_.end() ? it->second : std::string();
    }

    const std::map<std::string, std::string>& headers() const { return headers_; }

    void setReceiveTime(Timestamp t) { receiveTime_ = t; }
    Timestamp receiveTime() const { return receiveTime_; }

private:
    Method method_;
    Version version_;
    std::string path_;
    std::string query_;
    std::string body_;
    std::map<std::string, std::string> headers_;
    Timestamp receiveTime_;
};

#endif
