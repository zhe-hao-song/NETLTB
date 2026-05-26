#include "HttpContext.h"
#include <algorithm>
#include <string.h>

bool HttpContext::parseRequest(Buffer* buf)
{
    bool ok = true;
    bool hasMore = true;
    while (hasMore)
    {
        switch (state_)
        {
        case kExpectRequestLine:
        {
            const char* crlf = buf->findCRLF();
            if (crlf)
            {
                ok = parseRequestLine(buf->peek(), crlf);
                if (ok)
                {
                    buf->retrieveUntil(crlf + 2);
                    state_ = kExpectHeaders;
                }
                else
                {
                    hasMore = false;
                }
            }
            else
            {
                hasMore = false;
            }
            break;
        }
        case kExpectHeaders:
        {
            const char* crlf = buf->findCRLF();
            if (crlf)
            {
                const char* colon = std::find(buf->peek(), crlf, ':');
                if (colon != crlf)
                {
                    std::string field(buf->peek(), colon);
                    ++colon;
                    while (colon < crlf && *colon == ' ') ++colon;
                    std::string value(colon, crlf);
                    headers_[field] = value;
                }
                else
                {
                    state_ = kGotAll;
                    hasMore = false;
                }
                buf->retrieveUntil(crlf + 2);
            }
            else
            {
                hasMore = false;
            }
            break;
        }
        case kExpectBody:
            hasMore = false;
            break;
        case kGotAll:
            hasMore = false;
            break;
        }
    }
    return ok;
}

bool HttpContext::parseRequestLine(const char* begin, const char* end)
{
    const char* start = begin;
    const char* space = std::find(start, end, ' ');
    if (space == end) return false;

    std::string methodStr(start, space);
    if (methodStr == "GET")
        method_ = kGet;
    else if (methodStr == "POST")
        method_ = kPost;
    else if (methodStr == "HEAD")
        method_ = kHead;
    else if (methodStr == "PUT")
        method_ = kPut;
    else if (methodStr == "DELETE")
        method_ = kDelete;
    else
        method_ = kInvalid;

    start = space + 1;
    space = std::find(start, end, ' ');
    if (space == end) return false;

    const char* question = std::find(start, space, '?');
    if (question != space)
    {
        path_.assign(start, question);
        query_.assign(question + 1, space);
    }
    else
    {
        path_.assign(start, space);
    }

    start = space + 1;
    std::string versionStr(start, end);
    if (versionStr == "HTTP/1.1")
        version_ = kHttp11;
    else if (versionStr == "HTTP/1.0")
        version_ = kHttp10;
    else
        version_ = kUnknown;

    return method_ != kInvalid && version_ != kUnknown;
}
