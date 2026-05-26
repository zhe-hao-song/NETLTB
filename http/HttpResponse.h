#ifndef NETLIB_HTTP_HTTPRESPONSE_H
#define NETLIB_HTTP_HTTPRESPONSE_H

#include "base/Types.h"
#include <map>

class Buffer;

class HttpResponse
{
public:
    enum HttpStatusCode
    {
        kUnknown,
        k200Ok = 200,
        k301MovedPermanently = 301,
        k400BadRequest = 400,
        k403Forbidden = 403,
        k404NotFound = 404,
        k500InternalServerError = 500,
    };

    explicit HttpResponse(bool close)
        : statusCode_(kUnknown),
          closeConnection_(close)
    {
    }

    void setStatusCode(HttpStatusCode code) { statusCode_ = code; }
    HttpStatusCode statusCode() const { return statusCode_; }

    void setStatusMessage(const std::string& message) { statusMessage_ = message; }
    const std::string& statusMessage() const { return statusMessage_; }

    void setCloseConnection(bool on) { closeConnection_ = on; }
    bool closeConnection() const { return closeConnection_; }

    void setBody(const std::string& body) { body_ = body; }
    void appendToBody(const std::string& data) { body_ += data; }
    const std::string& body() const { return body_; }

    void addHeader(const std::string& key, const std::string& value)
    {
        headers_[key] = value;
    }

    void setContentType(const std::string& contentType)
    {
        addHeader("Content-Type", contentType);
    }

    const std::map<std::string, std::string>& headers() const { return headers_; }

    void appendToBuffer(Buffer* output) const;

private:
    std::string statusMessageForCode(int code) const;

    HttpStatusCode statusCode_;
    std::string statusMessage_;
    std::map<std::string, std::string> headers_;
    std::string body_;
    bool closeConnection_;
};

#endif
