/**
 * @file llcorehttputil_test.cpp
 * @brief An HTTP coroutine's handler, and the pump its reply is posted to.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Rye <rye@alchemyviewer.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 * $/LicenseInfo$
 */

#include "linden_common.h"

#include "../llcorehttputil.h"

#include "httpresponse.h"
#include "llcoros.h"
#include "llevents.h"
#include "_httpopcancel.h"
#include "_httprequestqueue.h"

#include <boost/fiber/operations.hpp>
#include <catch2/catch_test_macros.hpp>

#include <memory>

namespace
{
    class ReplyHandler : public LLCoreHttpUtil::HttpCoroHandler
    {
    public:
        explicit ReplyHandler(LLEventStream& reply) : HttpCoroHandler(reply) {}

    protected:
        LLSD handleSuccess(LLCore::HttpResponse*, LLCore::HttpStatus&) const override
        {
            LLSD result = LLSD::emptyMap();
            result["answer"] = 42;
            return result;
        }

        LLSD parseBody(LLCore::HttpResponse*, bool& success) const override
        {
            success = true;
            return LLSD();
        }
    };

    // A successful reply with no body, as the HTTP library hands it over.
    void deliver(LLCoreHttpUtil::HttpCoroHandler& handler)
    {
        LLCore::HttpResponse* response = new LLCore::HttpResponse();
        response->setStatus(LLCore::HttpStatus());
        handler.onCompleted(LLCORE_HTTP_HANDLE_INVALID, response);
        response->release();
    }

    TEST_CASE("llcorehttputil: a coroutine waiting on its pump gets its reply", "[llcorehttputil]")
    {
        LLEventStream pump("llcorehttputil_test", true);
        auto handler = std::make_shared<ReplyHandler>(pump);

        // The reply comes once this, the main coroutine, waits for it.
        LLCoros::instance().launch("llcorehttputil_test reply",
                                   [handler]()
                                   {
                                       boost::this_fiber::yield();
                                       deliver(*handler);
                                   });
        const LLSD reply = handler->suspendUntilReply();
        CHECK(reply["answer"].asInteger() == 42);
        CHECK(reply[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS][LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS_SUCCESS].asBoolean());
    }

    TEST_CASE("llcorehttputil: a reply its coroutine no longer waits for goes nowhere", "[llcorehttputil]")
    {
        // The coroutine is stopped, as the viewer quits, and takes its pump with it while
        // the reply is parsed on the General queue. By the time the reply arrives, the
        // pump's name is the next coroutine's, waiting on a request of its own.
        auto first = std::make_unique<LLEventStream>("llcorehttputil_test", true);
        const std::string name = first->getName();
        auto handler = std::make_shared<ReplyHandler>(*first);
        first.reset();

        LLEventStream second("llcorehttputil_test", true);
        REQUIRE(second.getName() == name);
        LLSD heard;
        LLTempBoundListener listening(second.listen("llcorehttputil_test",
                                                    [&heard](const LLSD& event)
                                                    {
                                                        heard = event;
                                                        return false;
                                                    }));

        deliver(*handler);
        CHECK(heard.isUndefined());
    }

    TEST_CASE("llcorehttputil: cancellation targets the suspended request once", "[llcorehttputil]")
    {
        struct Service
        {
            Service() { LLCore::HttpRequest::createService(); }
            ~Service() { LLCore::HttpRequest::destroyService(); }
        } service;

        auto request = std::make_shared<LLCore::HttpRequest>();
        LLCoreHttpUtil::HttpCoroutineAdapter adapter(
            "llcorehttputil cancellation", LLCore::HttpRequest::DEFAULT_POLICY_ID,
            LLCoreHttpUtil::HttpCoroutineAdapter::Destination::Outside);
        LLSD result;
        bool completed = false;

        // The real adapter queues a GET and suspends on its reply pump. No
        // service thread is started: inspect the real request queue instead of
        // making a network request or racing a fast server response.
        LLCoros::instance().launch("llcorehttputil cancellation",
                                   [&]
                                   {
                                       result = adapter.getAndSuspend(request, "http://127.0.0.1/cancel");
                                       completed = true;
                                   });
        auto* queue = LLCore::HttpRequestQueue::instanceOf();
        auto original = queue->fetchOp(false);
        REQUIRE(original);
        CHECK_FALSE(completed);

        // Retire the real operation even if a later assertion fails, then let
        // its waiter finish before the adapter and local state leave scope.
        struct Completion
        {
            LLCore::HttpOperation::ptr_t operation;
            LLCore::HttpRequest::ptr_t request;
            bool& completed;
            ~Completion()
            {
                operation->cancel();
                request->update(0);
                for (unsigned turn = 0; turn < 8 && !completed; ++turn)
                {
                    boost::this_fiber::yield();
                }
            }
        } completion{original, request, completed};

        adapter.cancelSuspendedOperation();
        auto cancellation = std::dynamic_pointer_cast<LLCore::HttpOpCancel>(queue->fetchOp(false));
        REQUIRE(cancellation);
        CHECK(cancellation->mHandle == original->getHandle());
        CHECK(cancellation->mHandle != LLCORE_HTTP_HANDLE_INVALID);

        // State is retired by cancellation, even before its completion arrives.
        adapter.cancelSuspendedOperation();
        CHECK_FALSE(queue->fetchOp(false));
    }
}
