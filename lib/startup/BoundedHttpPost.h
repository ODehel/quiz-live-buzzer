#ifndef BOUNDED_HTTP_POST_H
#define BOUNDED_HTTP_POST_H

#include <string>
#include "Clock.h"
#include "HttpConnection.h"
#include "HttpPoster.h"
#include "Sleeper.h"

namespace BoundedHttpPost
{
    inline HttpResponse Send(HttpConnection &, const std::string &, const std::string &, Clock &, Sleeper &, unsigned long)
    {
        return HttpResponse{-1, ""};
    }
}

#endif
