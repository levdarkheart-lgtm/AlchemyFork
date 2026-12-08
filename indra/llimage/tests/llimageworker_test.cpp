/**
 * @file llimageworker_test.cpp
 * @author Merov Linden
 * @date 2009-04-28
 *
 * $LicenseInfo:firstyear=2006&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2010, Linden Research, Inc.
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
 *
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 */

// Precompiled header: almost always required for newview cpp files
#include "linden_common.h"
// Class to test
#include "../llimageworker.h"
#include "alnativeframebudget.h"
#include "../alimagedecodeestimate.h"
#include "../alpreparedtexturecache.h"
// For timer class
#include "../llcommon/lltimer.h"
// for lltrace class
#include "../llcommon/lltrace.h"
#include "../llcommon/llerrorcontrol.h"
#include "threadpool.h"
// Catch2 header
#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <array>
#include <chrono>
#include <condition_variable>
#include <future>
#include <filesystem>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

// -------------------------------------------------------------------------------------------
// Stubbing: Declarations required to link and run the class being tested
// Notes:
// * Add here stubbed implementation of the few classes and methods used in the class to be tested
// * Add as little as possible (let the link errors guide you)
// * Do not make any assumption as to how those classes or methods work (i.e. don't copy/paste code)
// * A simulator for a class can be implemented here. Please comment and document thoroughly.

LLImageBase::LLImageBase()
: mData(NULL),
mDataSize(0),
mWidth(0),
mHeight(0),
mComponents(0),
mBadBufferAllocation(false),
mAllowOverSize(false)
{
}
LLImageBase::~LLImageBase() {}
void LLImageBase::dump() { }
void LLImageBase::sanityCheck() { }
void LLImageBase::deleteData() { }
U8* LLImageBase::allocateData(S32 size) { return NULL; }
U8* LLImageBase::reallocateData(S32 size) { return NULL; }
// Controlled metadata input for the actual worker, without a pixel allocator.
void LLImageBase::setSize(S32 width, S32 height, S32 components)
{
    mWidth = width; mHeight = height; mComponents = components;
}

LLImageFormatted::LLImageFormatted(S8 codec)
    : LLImageBase(),
      mCodec(codec),
      mDecoding(0),
      mDecoded(0),
      mDiscardLevel(-1),
      mLevels(0)
{
}
LLImageFormatted::~LLImageFormatted(){}
S8 LLImageFormatted::getCodec() const { return mCodec; }
void LLImageFormatted::dump() { }
void LLImageFormatted::sanityCheck() { }
void LLImageFormatted::deleteData() { }
U8* LLImageFormatted::allocateData(S32 size) { return NULL; }
U8* LLImageFormatted::reallocateData(S32 size) { return NULL; }
void LLImageFormatted::resetLastError() { }
void LLImageFormatted::setLastError(const std::string&, const std::string&) { }
S32 LLImageFormatted::calcDataSize(S32 discard_level) { return 0; }
S32 LLImageFormatted::calcDiscardLevelBytes(S32 bytes) { return 0; }
bool LLImageFormatted::decodeChannels(LLImageRaw* raw_image,F32  decode_time, S32 first_channel, S32 max_channel) { return false; }

namespace
{
    std::atomic<bool> inspect_raw_allocation{false}, raw_allocation_accounted{true};
    std::atomic<bool> fail_raw_allocation{false};
    std::atomic<unsigned> inspected_raw_allocations{0};
    struct raw_allocation_controls
    {
        raw_allocation_controls()
        {
            inspected_raw_allocations = 0; raw_allocation_accounted = true;
            inspect_raw_allocation = true; fail_raw_allocation = false;
        }
        ~raw_allocation_controls() { inspect_raw_allocation = false; fail_raw_allocation = false; }
    };
}
LLImageRaw::LLImageRaw(U16 width, U16 height, S8 components)
{
    if (inspect_raw_allocation)
    {
        ++inspected_raw_allocations;
        if (ALNativeFrameBudget::instance().snapshot().decode_estimates_in_flight == 0)
            raw_allocation_accounted = false;
    }
    if (fail_raw_allocation.exchange(false)) throw std::bad_alloc();
}
LLImageRaw::~LLImageRaw() { }
void LLImageRaw::deleteData() { }
U8* LLImageRaw::allocateData(S32 size) { return NULL; }
U8* LLImageRaw::reallocateData(S32 size) { return NULL; }
const U8* LLImageBase::getData() const { return NULL; }
U8* LLImageBase::getData() { return NULL; }
const std::string& LLImage::getLastThreadError() { static std::string msg; return msg; }

// End Stubbing
// -------------------------------------------------------------------------------------------

// -------------------------------------------------------------------------------------------
// Tests
// -------------------------------------------------------------------------------------------

namespace
{
    // Observe diagnostics emitted by the real queued request, not a copy of
    // its exception formatting. The recorder can be called by either worker.
    class decode_exception_log
    {
        struct messages
        {
            std::mutex mutex;
            std::vector<std::string> entries;
        };

    public:
        explicit decode_exception_log(bool throw_on_diagnostic = false,
                                      std::shared_ptr<std::atomic<int>> prepared_permission = {})
            : mSettings(LLError::saveAndResetSettings()),
              mMessages(std::make_shared<messages>())
        {
            LLError::setDefaultLevel(LLError::LEVEL_WARN);
            mRecorder = LLError::addGenericRecorder(
                [state = mMessages, throw_on_diagnostic, prepared_permission](LLError::ELevel, const std::string& message)
                {
                    if (message.find("Unexpected image request exception:") ==
                        std::string::npos)
                        return;
                    std::lock_guard<std::mutex> lock(state->mutex);
                    state->entries.push_back(message);
                    if (prepared_permission)
                        prepared_permission->store(ALPreparedTextureCache::permitted() ? 1 : 0);
                    if (throw_on_diagnostic)
                        throw std::logic_error("controlled diagnostic recorder failure");
                });
        }

        ~decode_exception_log()
        {
            LLError::removeRecorder(mRecorder);
            LLError::restoreSettings(mSettings);
        }

        std::vector<std::string> copy() const
        {
            std::lock_guard<std::mutex> lock(mMessages->mutex);
            return mMessages->entries;
        }

    private:
        LLError::SettingsStoragePtr mSettings;
        std::shared_ptr<messages> mMessages;
        LLError::RecorderPtr mRecorder;
    };

    // Test wrapper declarations

    // Note: We derive the responder class for 2 reasons:
    // 1. It's a pure virtual class and we can't compile without completed() being implemented
    // 2. We actually need a responder to test that the thread work test completed
    // We implement this making no assumption on what's done in the thread or worker
    // though, just that the responder's completed() method is called in the end.
    // Note on responders: responders are ref counted and *will* be deleted by the request they are
    // attached to when the queued request is deleted. The recommended way of using them is to
    // create them when creating a request, put a callback method in completed() and not rely on
    // anything to survive in the responder object once completed() has been called. Let the request
    // do the deletion and clean up itself.
    class responder_test : public LLImageDecodeThread::Responder
    {
        public:
            responder_test(std::shared_ptr<std::atomic<bool>> res)
                : done(std::move(res))
            {
            }
            virtual void completed(bool success, const std::string& error_message, LLImageRaw* raw, LLImageRaw* aux, U32 request_id)
            {
                done->store(true);
            }
        private:
            // This is what can be thought of as the minimal implementation of a responder
            // Done will be switched to true when completed() is called and can be tested
            // outside the responder. A better way of doing this is to store a callback here.
            // completed() runs on a decode worker thread while the test polls the flag, so
            // the flag is atomic; and the responder shares ownership of it, so a responder
            // that completes after the test has given up waiting writes to a live flag
            // rather than into a stack frame that is gone.
            std::shared_ptr<std::atomic<bool>> done;
    };

    // Test wrapper declaration : decode thread
    struct imagedecodethread_test
    {
        // Instance to be tested
        LLImageDecodeThread* mThread;
        // Constructor and destructor of the test wrapper
        imagedecodethread_test()
        {
            mThread = NULL;
        }
        ~imagedecodethread_test()
        {
            delete mThread;
        }
    };

    // Block in a formatted image's header parser, reached by the production
    // ImageRequest. Each queued request gets its own image/data lock, while
    // the shared gate observes actual admission rather than scheduler math.
    struct decode_gate
    {
        std::mutex mutex;
        std::condition_variable changed;
        unsigned entered = 0;
        unsigned active = 0;
        unsigned peak = 0;
        bool released = false;

        void enter()
        {
            std::unique_lock<std::mutex> lock(mutex);
            ++entered;
            ++active;
            peak = std::max(peak, active);
            changed.notify_all();
            changed.wait(lock, [&] { return released; });
            --active;
        }

        bool waitFor(unsigned count)
        {
            std::unique_lock<std::mutex> lock(mutex);
            return changed.wait_for(lock, std::chrono::seconds(5),
                                    [&] { return entered >= count; });
        }

        void release()
        {
            std::lock_guard<std::mutex> lock(mutex);
            released = true;
            changed.notify_all();
        }
    };

    struct release_decode_gate
    {
        std::shared_ptr<decode_gate> gate;
        ~release_decode_gate() { gate->release(); }
    };

    class controlled_image final : public LLImageFormatted
    {
    public:
        explicit controlled_image(std::shared_ptr<decode_gate> gate)
            : LLImageFormatted(IMG_CODEC_J2C), mGate(std::move(gate)) {}
        std::string getExtension() override { return "controlled"; }
        bool updateData() override
        {
            mGate->enter();
            return false; // A malformed header must still complete once.
        }
        bool decode(LLImageRaw*, F32) override { return false; }
        bool encode(const LLImageRaw*, F32) override { return false; }
    private:
        std::shared_ptr<decode_gate> mGate;
    };

    class cancellable_header_image final : public LLImageFormatted
    {
    public:
        explicit cancellable_header_image(std::shared_ptr<decode_gate> gate,
                                          std::shared_ptr<std::atomic<unsigned>> decoded)
            : LLImageFormatted(IMG_CODEC_J2C), mGate(std::move(gate)), mDecoded(std::move(decoded)) {}
        std::string getExtension() override { return "cancel-header"; }
        bool updateData() override
        {
            mGate->enter();
            setSize(128, 64, 4);
            return true;
        }
        bool decode(LLImageRaw*, F32) override { ++*mDecoded; return true; }
        bool encode(const LLImageRaw*, F32) override { return false; }
    private:
        std::shared_ptr<decode_gate> mGate;
        std::shared_ptr<std::atomic<unsigned>> mDecoded;
    };

    class throwing_image final : public LLImageFormatted
    {
    public:
        throwing_image() : LLImageFormatted(IMG_CODEC_J2C) {}
        std::string getExtension() override { return "throwing"; }
        bool updateData() override
        {
            throw std::runtime_error("controlled decode failure");
        }
        bool decode(LLImageRaw*, F32) override { return false; }
        bool encode(const LLImageRaw*, F32) override { return false; }
    };

    class costed_image final : public LLImageFormatted
    {
    public:
        explicit costed_image(std::shared_ptr<decode_gate> gate = {}, bool fail = false)
            : LLImageFormatted(IMG_CODEC_J2C), mGate(std::move(gate)), mFail(fail) {}
        std::string getExtension() override { return "costed"; }
        bool updateData() override
        {
            setSize(128, 64, 4);
            return true;
        }
        bool decode(LLImageRaw*, F32) override
        {
            if (mGate) mGate->enter();
            if (mFail) throw std::runtime_error("controlled post-estimate decode failure");
            return true;
        }
        bool decodeChannels(LLImageRaw*, F32, S32, S32) override { return true; }
        bool encode(const LLImageRaw*, F32) override { return false; }
    private:
        std::shared_ptr<decode_gate> mGate;
        bool mFail;
    };

    struct nonstandard_decode_exception
    {
        int payload;
    };

    class nonstandard_throwing_image final : public LLImageFormatted
    {
    public:
        nonstandard_throwing_image() : LLImageFormatted(IMG_CODEC_J2C) {}
        std::string getExtension() override { return "nonstandard_throwing"; }
        bool updateData() override { throw nonstandard_decode_exception{73}; }
        bool decode(LLImageRaw*, F32) override { return false; }
        bool encode(const LLImageRaw*, F32) override { return false; }
    };

    class throwing_responder final : public LLImageDecodeThread::Responder
    {
    public:
        explicit throwing_responder(std::shared_ptr<std::atomic<unsigned>> called,
                                    std::shared_ptr<std::atomic<bool>> estimate_seen = {})
            : mCalled(std::move(called)), mEstimateSeen(std::move(estimate_seen)) {}
        void completed(bool, const std::string&, LLImageRaw*, LLImageRaw*, U32) override
        {
            ++*mCalled;
            if (mEstimateSeen)
                *mEstimateSeen = ALNativeFrameBudget::instance().snapshot().decode_estimates_in_flight != 0;
            throw std::runtime_error("controlled responder failure");
        }
    private:
        std::shared_ptr<std::atomic<unsigned>> mCalled;
        std::shared_ptr<std::atomic<bool>> mEstimateSeen;
    };

    struct completion_state
    {
        struct result
        {
            U32 id;
            bool success;
            std::string error;
        };
        std::mutex mutex;
        std::condition_variable changed;
        std::vector<result> results;
        unsigned returned = 0;
        bool block = false;
        bool released = false;

        void complete(U32 id, bool success, const std::string& error)
        {
            std::unique_lock<std::mutex> lock(mutex);
            results.push_back({id, success, error});
            changed.notify_all();
            changed.wait(lock, [&] { return !block || released; });
            ++returned;
            changed.notify_all();
        }

        bool waitFor(unsigned count, bool callbacks_returned = true)
        {
            std::unique_lock<std::mutex> lock(mutex);
            return changed.wait_for(lock, std::chrono::seconds(5), [&]
            {
                return callbacks_returned ? returned >= count : results.size() >= count;
            });
        }

        void release()
        {
            std::lock_guard<std::mutex> lock(mutex);
            released = true;
            changed.notify_all();
        }

        std::vector<result> copy()
        {
            std::lock_guard<std::mutex> lock(mutex);
            return results;
        }
    };

    struct release_completion
    {
        std::shared_ptr<completion_state> state;
        ~release_completion() { state->release(); }
    };

    class counting_responder final : public LLImageDecodeThread::Responder
    {
    public:
        explicit counting_responder(std::shared_ptr<completion_state> state)
            : mState(std::move(state)) {}
        void completed(bool success, const std::string& error,
                       LLImageRaw*, LLImageRaw*, U32 id) override
        {
            mState->complete(id, success, error);
        }
    private:
        std::shared_ptr<completion_state> mState;
    };


    // Use the real configured owner, not a stubbed permission result. Every
    // source pixel accessor in this fixture still returns nullptr; these tests
    // observe the real worker's access boundary, not a fabricated pixel success.
    class prepared_worker_cache
    {
    public:
        explicit prepared_worker_cache(LLImageDecodeThread*& thread) : mThread(thread)
        {
            ALPreparedTextureCache::shutdown();
            std::string pattern = (std::filesystem::temp_directory_path() /
                                   "alchemy-prepared-worker-XXXXXX").string();
            char* directory = ::mkdtemp(pattern.data());
            if (!directory) throw std::runtime_error("prepared worker temporary directory failed");
            mDirectory = std::filesystem::canonical(directory).string();
            ALPreparedTextureCache::configure(mDirectory, 8ULL * 1024 * 1024, false);
        }
        ~prepared_worker_cache()
        {
            // Join image calls before stopping the owner, including a failed
            // REQUIRE. Gate-release guards are declared after this owner.
            if (mThread) mThread->shutdown();
            ALPreparedTextureCache::shutdown();
            std::error_code ignored;
            std::filesystem::remove_all(mDirectory, ignored);
        }
        bool waitReady() const
        {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
            while (std::chrono::steady_clock::now() < deadline)
            {
                const auto stats = ALPreparedTextureCache::snapshot();
                if (stats.enabled && stats.ready && !stats.purgePending) return true;
                ms_sleep(1);
            }
            return false;
        }
    private:
        LLImageDecodeThread*& mThread;
        std::string mDirectory;
    };

    struct prepared_permission_observation
    {
        std::atomic<int> metadata{-1}, primary{-1}, primary_after_gate{-1};
        std::atomic<int> auxiliary{-1}, responder{-1};
    };

    class prepared_scope_image final : public LLImageFormatted
    {
    public:
        prepared_scope_image(std::shared_ptr<prepared_permission_observation> observed,
                             S8 codec = IMG_CODEC_J2C,
                             std::shared_ptr<decode_gate> gate = {}, bool throw_primary = false)
            : LLImageFormatted(codec), mObserved(std::move(observed)),
              mGate(std::move(gate)), mThrowPrimary(throw_primary) {}
        std::string getExtension() override { return "prepared-scope"; }
        bool updateData() override
        {
            mObserved->metadata = ALPreparedTextureCache::permitted() ? 1 : 0;
            setSize(128, 64, 4);
            return true;
        }
        bool decode(LLImageRaw*, F32) override
        {
            mObserved->primary = ALPreparedTextureCache::permitted() ? 1 : 0;
            if (mGate) mGate->enter();
            mObserved->primary_after_gate = ALPreparedTextureCache::permitted() ? 1 : 0;
            if (mThrowPrimary) throw std::runtime_error("controlled prepared primary failure");
            return true;
        }
        bool decodeChannels(LLImageRaw*, F32, S32 first, S32 maximum) override
        {
            mObserved->auxiliary = ALPreparedTextureCache::permitted() ? 1 : 0;
            return first == 4 && maximum == 4;
        }
        bool encode(const LLImageRaw*, F32) override { return false; }
    private:
        std::shared_ptr<prepared_permission_observation> mObserved;
        std::shared_ptr<decode_gate> mGate;
        bool mThrowPrimary;
    };

    class prepared_scope_responder final : public LLImageDecodeThread::Responder
    {
    public:
        prepared_scope_responder(std::shared_ptr<prepared_permission_observation> observed,
                                 std::shared_ptr<completion_state> completed)
            : mObserved(std::move(observed)), mCompleted(std::move(completed)) {}
        void completed(bool success, const std::string& error,
                       LLImageRaw*, LLImageRaw*, U32 id) override
        {
            mObserved->responder = ALPreparedTextureCache::permitted() ? 1 : 0;
            mCompleted->complete(id, success, error);
        }
    private:
        std::shared_ptr<prepared_permission_observation> mObserved;
        std::shared_ptr<completion_state> mCompleted;
    };

    class rejected_responder final : public LLImageDecodeThread::Responder
    {
    public:
        rejected_responder(std::shared_ptr<std::atomic<unsigned>> destroyed,
                           std::shared_ptr<completion_state> state)
            : mDestroyed(std::move(destroyed)), mState(std::move(state)) {}
        ~rejected_responder() override { ++*mDestroyed; }
        void completed(bool success, const std::string& error,
                       LLImageRaw*, LLImageRaw*, U32 id) override
        {
            mState->complete(id, success, error);
        }
    private:
        std::shared_ptr<std::atomic<unsigned>> mDestroyed;
        std::shared_ptr<completion_state> mState;
    };

    struct decode_clock
    {
        std::shared_ptr<std::atomic<std::int64_t>> milliseconds =
            std::make_shared<std::atomic<std::int64_t>>(0);
        ALImageDecodeScheduler::Now now() const
        {
            return [value = milliseconds]
            {
                return ALImageDecodeScheduler::TimePoint{} +
                       std::chrono::milliseconds(value->load());
            };
        }
        void set(std::int64_t value) { milliseconds->store(value); }
    };

    ALImageDecodeScheduler::Limits limits(unsigned baseline, unsigned maximum)
    {
        return {2, baseline, maximum, 8, 8, true};
    }

    std::set<U32> enqueue_blocked(LLImageDecodeThread& thread, unsigned count,
                                  const std::shared_ptr<decode_gate>& gate,
                                  const std::shared_ptr<completion_state>& completions)
    {
        std::set<U32> ids;
        for (unsigned index = 0; index < count; ++index)
        {
            LLPointer<LLImageFormatted> image = new controlled_image(gate);
            const auto id = thread.decodeImage(image, 0, false,
                                              new counting_responder(completions));
            CHECK(id != 0);
            CHECK(ids.insert(id).second);
        }
        return ids;
    }

    void check_failed_once(const std::shared_ptr<completion_state>& completions,
                           const std::set<U32>& expected)
    {
        const auto results = completions->copy();
        CHECK(results.size() == expected.size());
        std::set<U32> received;
        for (const auto& result : results)
        {
            CHECK_FALSE(result.success);
            CHECK(received.insert(result.id).second);
        }
        CHECK(received == expected);
    }


    // ---------------------------------------------------------------------------------------
    // Test functions
    // Notes:
    // * Test as many as you possibly can without requiring a full blown simulation of everything
    // ---------------------------------------------------------------------------------------

    // ---------------------------------------------------------------------------------------
    // Test the LLImageDecodeThread interface
    // ---------------------------------------------------------------------------------------

    TEST_CASE_METHOD(imagedecodethread_test, "LLImageDecodeThread: a threaded decodeImage calls the responder", "[LLImageDecodeThread]")
    {
        // Test a *threaded* instance of the class
        mThread = new LLImageDecodeThread(true);
        REQUIRE(mThread != NULL);
        // Insert something in the queue
        const auto done = std::make_shared<std::atomic<bool>>(false);
        LLImageDecodeThread::handle_t decodeHandle = mThread->decodeImage(NULL, 0, false, new responder_test(done));
        // Verifies we get back a valid handle
        CHECK(decodeHandle != 0);
        // Wait till the thread has time to handle the work order (though it doesn't do much per work order...)
        const U32 INCREMENT_TIME = 500;             // 500 milliseconds
        const U32 MAX_TIME = 20 * INCREMENT_TIME;   // Do the loop 20 times max, i.e. wait 10 seconds but no more
        U32 total_time = 0;
        while (!done->load() && (total_time < MAX_TIME))
        {
            ms_sleep(INCREMENT_TIME);
            total_time += INCREMENT_TIME;
        }
        // Verifies that the responder has now been called
        CHECK(done->load());
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: cancelled accepted job completes once without decoder admission",
        "[LLImageDecodeThread][PPD-533]")
    {
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        const auto completed = std::make_shared<completion_state>();
        const auto cancellation = std::make_shared<std::atomic<bool>>(true);
        raw_allocation_controls allocation_controls;
        const auto id = mThread->decodeImage(new throwing_image, 0, true,
                                            new counting_responder(completed), cancellation);
        REQUIRE(id != 0);
        REQUIRE(completed->waitFor(1));
        mThread->shutdown();
        check_failed_once(completed, {id});
        const auto stats = mThread->getDecodeStats();
        CHECK(stats.submitted == 1);
        CHECK(stats.cancelled == 1);
        CHECK(stats.started == 0);
        CHECK(stats.completed == 0);
        CHECK(stats.active == 0);
        CHECK(stats.waiting == 0);
        CHECK(inspected_raw_allocations == 0);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: cancelling queued work drains responder and ticket exactly once",
        "[LLImageDecodeThread][PPD-533]")
    {
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        auto ids = enqueue_blocked(*mThread, 2, gate, completed);
        REQUIRE(gate->waitFor(2));
        const auto cancellation = std::make_shared<std::atomic<bool>>(false);
        const auto id = mThread->decodeImage(new throwing_image, 0, false,
                                            new counting_responder(completed), cancellation);
        REQUIRE(id != 0); ids.insert(id);
        cancellation->store(true, std::memory_order_release);
        gate->release();
        mThread->shutdown();
        check_failed_once(completed, ids);
        const auto stats = mThread->getDecodeStats();
        CHECK(stats.submitted == 3);
        CHECK(stats.cancelled == 1);
        CHECK(stats.started == 2);
        CHECK(stats.completed == 2);
        CHECK(stats.active == 0);
        CHECK(stats.waiting == 0);
        CHECK(mThread->getPending() == 0);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: cancellation during metadata prevents pixels and retires active permit",
        "[LLImageDecodeThread][PPD-533]")
    {
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        const auto decoded = std::make_shared<std::atomic<unsigned>>(0);
        const auto cancellation = std::make_shared<std::atomic<bool>>(false);
        raw_allocation_controls allocation_controls;
        const auto id = mThread->decodeImage(new cancellable_header_image(gate, decoded), 0, true,
                                            new counting_responder(completed), cancellation);
        REQUIRE(id != 0); REQUIRE(gate->waitFor(1));
        cancellation->store(true, std::memory_order_release);
        gate->release();
        mThread->shutdown();
        check_failed_once(completed, {id});
        const auto stats = mThread->getDecodeStats();
        CHECK(stats.started == 1);
        CHECK(stats.completed == 1);
        CHECK(stats.active == 0);
        CHECK(stats.waiting == 0);
        CHECK(stats.decode_wall.count == 0);
        CHECK(inspected_raw_allocations == 0);
        CHECK(decoded->load() == 0);
        CHECK(ALNativeFrameBudget::instance().snapshot().decode_estimates_in_flight == 0);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: pending includes admitted and waiting requests",
        "[LLImageDecodeThread]")
    {
        decode_clock clock;
        mThread = new LLImageDecodeThread(true, limits(2, 2), false, clock.now());
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        const auto ids = enqueue_blocked(*mThread, 6, gate, completed);
        REQUIRE(gate->waitFor(2));
        const auto stats = mThread->getDecodeStats();
        CHECK(stats.current == 2);
        CHECK(stats.active == 2);
        CHECK(stats.waiting == 4);
        CHECK(mThread->getPending() == 6);
        CHECK(completed->copy().empty());

        gate->release();
        mThread->shutdown();
        check_failed_once(completed, ids);
        const auto drained = mThread->getDecodeStats();
        CHECK(mThread->getPending() == 0);
        CHECK(drained.active == 0);
        CHECK(drained.waiting == 0);
        CHECK(drained.completed == 6);
        CHECK(drained.cancelled == 0);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: shared frame backpressure retains accepted requests and drains every responder",
        "[LLImageDecodeThread][native-frame-budget]")
    {
        decode_clock clock;
        mThread = new LLImageDecodeThread(true, limits(4, 4), false, clock.now());
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        const auto ids = enqueue_blocked(*mThread, 6, gate, completed);
        REQUIRE(gate->waitFor(4));
        ALNativeFrameBudget budget;
        ALNativeFrameBudget::FrameInputs input;
        input.frame = 1;
        input.frame_interval_ns = 50'000'000;
        input.required_main_cpu_ns = 45'000'000;
        budget.beginFrame(input);
        // Genuine decoded-primary backlog, independently of main CPU work.
        ALNativeFrameBudget::StreamingBacklog ready;
        ready.queued_input_bytes = 64ULL * 1024 * 1024;
        budget.updateStreaming(ready);
        mThread->updateFrameAdmission(budget);
        CHECK(mThread->getDecodeStats().current == 2);
        CHECK(mThread->getDecodeStats().active == 4);
        CHECK(mThread->getPending() == 6);
        CHECK(completed->copy().empty());
        gate->release();
        mThread->shutdown(); // no additional frame/control tick is supplied
        check_failed_once(completed, ids);
        CHECK(mThread->getPending() == 0);
        CHECK(mThread->getDecodeStats().completed == 6);
        CHECK(mThread->getDecodeStats().cancelled == 0);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: an admitted request remains pending through its responder",
        "[LLImageDecodeThread]")
    {
        decode_clock clock;
        mThread = new LLImageDecodeThread(true, limits(2, 2), false, clock.now());
        const auto completed = std::make_shared<completion_state>();
        completed->block = true;
        release_completion release{completed};
        const auto id = mThread->decodeImage(nullptr, 0, false,
                                            new counting_responder(completed));
        REQUIRE(id != 0);
        REQUIRE(completed->waitFor(1, false));
        const auto during_callback = mThread->getDecodeStats();
        CHECK(during_callback.active == 1);
        CHECK(during_callback.waiting == 0);
        CHECK(during_callback.completed == 0);
        CHECK(during_callback.decode_wall.count == 1);
        CHECK(mThread->getPending() == 1);

        clock.set(100);
        completed->release();
        mThread->shutdown();
        check_failed_once(completed, {id});
        CHECK(mThread->getPending() == 0);
        CHECK(mThread->getDecodeStats().service_wall.count == 1);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: shutdown drains permit waiters without another control tick",
        "[LLImageDecodeThread]")
    {
        decode_clock clock;
        mThread = new LLImageDecodeThread(true, limits(2, 4), true, clock.now());
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        const auto ids = enqueue_blocked(*mThread, 8, gate, completed);
        REQUIRE(gate->waitFor(2));
        CHECK(mThread->getDecodeStats().active == 2);
        auto closing = std::async(std::launch::async, [thread = mThread]
        {
            thread->shutdown();
        });
        // This guard must unwind before the future, whose destructor joins.
        release_decode_gate release_before_join{gate};
        REQUIRE(gate->waitFor(4));
        CHECK(mThread->getDecodeStats().draining);
        CHECK(mThread->getPending() == 8);
        CHECK(closing.wait_for(std::chrono::milliseconds(0)) == std::future_status::timeout);
        gate->release();
        REQUIRE(closing.wait_for(std::chrono::seconds(5)) == std::future_status::ready);
        closing.get();
        check_failed_once(completed, ids);
        CHECK(mThread->getPending() == 0);
        CHECK(mThread->getDecodeStats().completed == 8);
        mThread->shutdown(); // Explicit close and destructor close are idempotent.
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: a closed decoder rejects work without a phantom pending job",
        "[LLImageDecodeThread]")
    {
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        mThread->shutdown();
        const auto before = mThread->getDecodeStats();
        const auto completed = std::make_shared<completion_state>();
        CHECK(mThread->decodeImage(nullptr, 0, false,
                                  new counting_responder(completed)) == 0);
        CHECK(completed->copy().empty());
        CHECK(mThread->getPending() == 0);
        const auto after = mThread->getDecodeStats();
        CHECK(after.submitted == before.submitted);
        CHECK(after.started == before.started);
        CHECK(after.completed == before.completed);
        CHECK(after.waiting == 0);
        CHECK(after.active == 0);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: a closed work queue cancels its admission ticket",
        "[LLImageDecodeThread]")
    {
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        auto pool = LL::ThreadPoolBase::getInstance("ImageDecode");
        REQUIRE(pool);
        // Use the public pool close, which also joins its threads. Closing
        // only its queue would bypass that lifetime contract.
        pool->close();
        const auto before = mThread->getDecodeStats();
        REQUIRE_FALSE(before.draining);
        const auto completed = std::make_shared<completion_state>();
        const auto destroyed = std::make_shared<std::atomic<unsigned>>(0);
        CHECK(mThread->decodeImage(nullptr, 0, false,
              new rejected_responder(destroyed, completed)) == 0);
        const auto after = mThread->getDecodeStats();
        CHECK(after.submitted == before.submitted + 1);
        CHECK(after.cancelled == before.cancelled + 1);
        CHECK(after.started == before.started);
        CHECK(after.completed == before.completed);
        CHECK(after.waiting == 0);
        CHECK(after.active == 0);
        CHECK(mThread->getPending() == 0);
        CHECK(completed->copy().empty());
        CHECK(destroyed->load() == 1);
        mThread->shutdown();
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: codec exceptions preserve WorkQueue propagation and release admission",
        "[LLImageDecodeThread]")
    {
        decode_exception_log diagnostics;
        REQUIRE_FALSE(LL::WorkQueue::getInstance("mainloop"));
        LL::WorkQueue mainloop("mainloop", 1024, false);
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        const auto completed = std::make_shared<completion_state>();
        LLPointer<LLImageFormatted> image = new throwing_image;
        const auto failed = mThread->decodeImage(image, 0, false,
                                                new counting_responder(completed));
        const auto next = mThread->decodeImage(nullptr, 0, false,
                                              new counting_responder(completed));
        REQUIRE(failed != 0);
        REQUIRE(next != 0);
        mThread->shutdown();
        // A codec exception is not a corrupt-texture result: the original
        // WorkQueue path forwards it to the main loop rather than calling
        // the responder with a failure that could evict a valid cache entry.
        check_failed_once(completed, {next});
        const auto messages = diagnostics.copy();
        REQUIRE(messages.size() == 1);
        CHECK(messages[0].find("request=" + std::to_string(failed) + ",") != std::string::npos);
        CHECK(messages[0].find("stage=metadata") != std::string::npos);
        CHECK(messages[0].find("codec=2") != std::string::npos);
        CHECK(messages[0].find("type=std::runtime_error") != std::string::npos);
        CHECK(messages[0].find("what=controlled decode failure") != std::string::npos);
        REQUIRE(mainloop.size() == 1);
        try
        {
            mainloop.runOne();
            FAIL("The original codec exception must reach mainloop");
        }
        catch (const std::runtime_error& error)
        {
            CHECK(std::string(error.what()) == "controlled decode failure");
        }
        CHECK(mainloop.size() == 0);
        const auto stats = mThread->getDecodeStats();
        CHECK(mThread->getPending() == 0);
        CHECK(stats.active == 0);
        CHECK(stats.waiting == 0);
        CHECK(stats.completed == 2);
        CHECK(stats.decode_wall.count == 1);
        CHECK(stats.service_wall.count == 2);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: a diagnostic recorder failure preserves the original exception",
        "[LLImageDecodeThread]")
    {
        decode_exception_log diagnostics(true);
        REQUIRE_FALSE(LL::WorkQueue::getInstance("mainloop"));
        LL::WorkQueue mainloop("mainloop", 1024, false);
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        const auto completed = std::make_shared<completion_state>();
        LLPointer<LLImageFormatted> image = new throwing_image;
        const auto failed = mThread->decodeImage(image, 0, false,
                                                new counting_responder(completed));
        REQUIRE(failed != 0);
        mThread->shutdown();
        CHECK(completed->copy().empty());
        const auto messages = diagnostics.copy();
        REQUIRE(messages.size() == 1);
        CHECK(messages[0].find("request=" + std::to_string(failed) + ",") != std::string::npos);
        REQUIRE(mainloop.size() == 1);
        try
        {
            mainloop.runOne();
            FAIL("A failed diagnostic must not replace the original codec exception");
        }
        catch (const std::runtime_error& error)
        {
            CHECK(std::string(error.what()) == "controlled decode failure");
        }
        CHECK(mainloop.size() == 0);
        const auto stats = mThread->getDecodeStats();
        CHECK(mThread->getPending() == 0);
        CHECK(stats.active == 0);
        CHECK(stats.waiting == 0);
        CHECK(stats.completed == 1);
        CHECK(stats.decode_wall.count == 0);
        CHECK(stats.service_wall.count == 1);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: nonstandard exceptions retain their type stage and payload",
        "[LLImageDecodeThread]")
    {
        decode_exception_log diagnostics;
        REQUIRE_FALSE(LL::WorkQueue::getInstance("mainloop"));
        LL::WorkQueue mainloop("mainloop", 1024, false);
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        const auto completed = std::make_shared<completion_state>();
        LLPointer<LLImageFormatted> image = new nonstandard_throwing_image;
        const auto failed = mThread->decodeImage(image, 0, false,
                                                new counting_responder(completed));
        REQUIRE(failed != 0);
        mThread->shutdown();
        CHECK(completed->copy().empty());
        const auto messages = diagnostics.copy();
        REQUIRE(messages.size() == 1);
        CHECK(messages[0].find("request=" + std::to_string(failed) + ",") != std::string::npos);
        CHECK(messages[0].find("stage=metadata") != std::string::npos);
        CHECK(messages[0].find("type=") != std::string::npos);
        CHECK(messages[0].find("nonstandard_decode_exception") != std::string::npos);
        REQUIRE(mainloop.size() == 1);
        try
        {
            mainloop.runOne();
            FAIL("The original nonstandard exception must reach mainloop");
        }
        catch (const nonstandard_decode_exception& error)
        {
            CHECK(error.payload == 73);
        }
        CHECK(mainloop.size() == 0);
        const auto stats = mThread->getDecodeStats();
        CHECK(mThread->getPending() == 0);
        CHECK(stats.active == 0);
        CHECK(stats.waiting == 0);
        CHECK(stats.completed == 1);
        CHECK(stats.decode_wall.count == 0);
        CHECK(stats.service_wall.count == 1);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: responder exceptions are diagnosed once without retry or conversion",
        "[LLImageDecodeThread]")
    {
        decode_exception_log diagnostics;
        REQUIRE_FALSE(LL::WorkQueue::getInstance("mainloop"));
        LL::WorkQueue mainloop("mainloop", 1024, false);
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        const auto called = std::make_shared<std::atomic<unsigned>>(0);
        const auto failed = mThread->decodeImage(nullptr, 0, false,
                                                new throwing_responder(called));
        REQUIRE(failed != 0);
        mThread->shutdown();
        CHECK(called->load() == 1);
        const auto messages = diagnostics.copy();
        REQUIRE(messages.size() == 1);
        CHECK(messages[0].find("request=" + std::to_string(failed) + ",") != std::string::npos);
        CHECK(messages[0].find("stage=responder") != std::string::npos);
        CHECK(messages[0].find("type=std::runtime_error") != std::string::npos);
        CHECK(messages[0].find("what=controlled responder failure") != std::string::npos);
        REQUIRE(mainloop.size() == 1);
        try
        {
            mainloop.runOne();
            FAIL("The original responder exception must reach mainloop");
        }
        catch (const std::runtime_error& error)
        {
            CHECK(std::string(error.what()) == "controlled responder failure");
        }
        CHECK(called->load() == 1);
        CHECK(mainloop.size() == 0);
        const auto stats = mThread->getDecodeStats();
        CHECK(mThread->getPending() == 0);
        CHECK(stats.active == 0);
        CHECK(stats.waiting == 0);
        CHECK(stats.completed == 1);
        CHECK(stats.decode_wall.count == 1);
        CHECK(stats.service_wall.count == 1);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: control changes admit more work without cancelling active decodes",
        "[LLImageDecodeThread]")
    {
        decode_clock clock;
        mThread = new LLImageDecodeThread(true, limits(2, 4), true, clock.now());
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        const auto ids = enqueue_blocked(*mThread, 8, gate, completed);
        REQUIRE(gate->waitFor(2));
        ALImageDecodeScheduler::Pressure headroom;
        headroom.system_busy = 0.1;
        headroom.main_thread_busy = 0.1;
        headroom.cpu_valid = true;
        headroom.thermal_level = 0;
        headroom.low_power = false;
        clock.set(500);
        mThread->updateConcurrency(headroom);
        REQUIRE(gate->waitFor(3));
        clock.set(1000);
        mThread->updateConcurrency(headroom);
        REQUIRE(gate->waitFor(4));
        CHECK(mThread->getDecodeStats().current == 4);
        CHECK(mThread->getDecodeStats().active == 4);

        auto hot = headroom;
        hot.thermal_level = 3;
        clock.set(1500);
        mThread->updateConcurrency(hot);
        const auto reduced = mThread->getDecodeStats();
        CHECK(reduced.current == 2);
        CHECK(reduced.active == 4);
        CHECK(reduced.waiting == 4);
        CHECK(reduced.cancelled == 0);
        CHECK(mThread->getPending() == 8);
        CHECK(completed->copy().empty());
        gate->release();
        mThread->shutdown();
        check_failed_once(completed, ids);
        CHECK(mThread->getPending() == 0);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: disabling adaptation admits the configured fixed maximum",
        "[LLImageDecodeThread]")
    {
        mThread = new LLImageDecodeThread(true, limits(2, 4), false);
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        const auto ids = enqueue_blocked(*mThread, 8, gate, completed);
        REQUIRE(gate->waitFor(4));
        const auto stats = mThread->getDecodeStats();
        CHECK_FALSE(stats.adaptive);
        CHECK(stats.baseline == 2);
        CHECK(stats.current == 4);
        CHECK(stats.maximum == 4);
        CHECK(LL::ThreadPoolBase::getWidth("ImageDecode", 0) == 4);
        CHECK(stats.active == 4);
        CHECK(stats.waiting == 4);
        CHECK(mThread->getPending() == 8);
        gate->release();
        mThread->shutdown();
        check_failed_once(completed, ids);
        CHECK(mThread->getPending() == 0);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: missing topology retains a bounded fallback through the real queue",
        "[LLImageDecodeThread]")
    {
        decode_clock clock;
        const auto fallback = ALImageDecodeScheduler::Limits::fromTopology(0, {});
        mThread = new LLImageDecodeThread(true, fallback, true, clock.now());
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        const auto ids = enqueue_blocked(*mThread, 4, gate, completed);
        REQUIRE(gate->waitFor(2));
        ALImageDecodeScheduler::Pressure unknown;
        clock.set(5000);
        mThread->updateConcurrency(unknown);
        const auto stats = mThread->getDecodeStats();
        CHECK(stats.maximum == 2);
        CHECK(stats.current == 2);
        CHECK(stats.active == 2);
        CHECK(stats.waiting == 2);
        CHECK(mThread->getPending() == 4);
        gate->release();
        mThread->shutdown();
        check_failed_once(completed, ids);
        CHECK(mThread->getPending() == 0);
    }

    TEST_CASE("Transient decode estimates check all known full-resolution allocations",
              "[LLImageDecodeThread][PPD-486]")
    {
        const auto primary = ALImageDecodeEstimate::metadata(128, 64, 4, false, false);
        REQUIRE(primary.known); CHECK(primary.bytes == 128 * 64 * 4);
        const auto openht = ALImageDecodeEstimate::metadata(128, 64, 4, false, true);
        REQUIRE(openht.known); CHECK(openht.bytes == 128 * 64 * 4 * 5);
        const auto aux = ALImageDecodeEstimate::metadata(128, 64, 4, true, true);
        REQUIRE(aux.known); CHECK(aux.bytes == 128 * 64 * (4 * 5 + 1));
        CHECK_FALSE(ALImageDecodeEstimate::metadata(0, 64, 4, true, true).known);
        CHECK_FALSE(ALImageDecodeEstimate::metadata(128, 64, 0, true, true).known);
        CHECK_FALSE(ALImageDecodeEstimate::metadata(UINT64_MAX, 2, 4, false, true).known);
        CHECK_FALSE(ALImageDecodeEstimate::metadata(UINT64_MAX / 4, 1, 4, false, true).known);
        CHECK_FALSE(ALImageDecodeEstimate::metadata(UINT64_MAX, 1, 1, true, false).known);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: actual metadata accounts overlapping estimates through responders",
        "[LLImageDecodeThread][PPD-486]")
    {
        auto& budget = ALNativeFrameBudget::instance();
        REQUIRE(budget.snapshot().decode_estimates_in_flight == 0);
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        release_completion release_callbacks{completed};
        completed->block = true;
        mThread = new LLImageDecodeThread(true, limits(4, 6), false);
        raw_allocation_controls allocation_controls;
        const auto first = mThread->decodeImage(new costed_image(gate), 4, true, new counting_responder(completed));
        const auto second = mThread->decodeImage(new costed_image(gate), 0, false, new counting_responder(completed));
        REQUIRE(first != 0); REQUIRE(second != 0); REQUIRE(gate->waitFor(2));
        constexpr U64 expected = 128 * 64 * (4 * 5 + 1) + 128 * 64 * 4 * 5;
        auto active = budget.snapshot();
        CHECK(active.decode_estimates_in_flight == 2);
        CHECK(active.decode_estimated_bytes_in_flight == expected);
        CHECK(active.decode_unknown_estimates_in_flight == 0);
        CHECK_FALSE(active.decode_estimate_saturated);
        CHECK(inspected_raw_allocations == 2); CHECK(raw_allocation_accounted);
        budget.updateStreaming({});
        CHECK(budget.snapshot().decode_estimated_bytes_in_flight == expected);
        gate->release(); REQUIRE(completed->waitFor(2, false));
        CHECK(budget.snapshot().decode_estimates_in_flight == 2);
        CHECK(budget.snapshot().decode_estimated_bytes_in_flight == expected);
        completed->release(); mThread->shutdown();
        CHECK(budget.snapshot().decode_estimates_in_flight == 0);
        CHECK(budget.snapshot().decode_estimated_bytes_in_flight == 0);
        CHECK(mThread->getPending() == 0);
        check_failed_once(completed, {first, second}); // Raw-data boundary is stubbed.
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: accounted allocation decode and responder throws release every estimate",
        "[LLImageDecodeThread][PPD-486]")
    {
        auto& budget = ALNativeFrameBudget::instance();
        decode_exception_log diagnostics;
        REQUIRE_FALSE(LL::WorkQueue::getInstance("mainloop"));
        LL::WorkQueue mainloop("mainloop", 1024, false);
        for (unsigned failure = 0; failure < 3; ++failure)
        {
            REQUIRE(budget.snapshot().decode_estimates_in_flight == 0);
            mThread = new LLImageDecodeThread(true, limits(2, 2), false);
            const auto completed = std::make_shared<completion_state>();
            const auto called = std::make_shared<std::atomic<unsigned>>(0);
            const auto estimate_seen = std::make_shared<std::atomic<bool>>(false);
            raw_allocation_controls allocation_controls;
            fail_raw_allocation = failure == 0;
            LLPointer<LLImageDecodeThread::Responder> responder = failure == 2
                ? static_cast<LLImageDecodeThread::Responder*>(new throwing_responder(called, estimate_seen))
                : static_cast<LLImageDecodeThread::Responder*>(new counting_responder(completed));
            const auto id = mThread->decodeImage(new costed_image({}, failure == 1), 0, false, responder);
            REQUIRE(id != 0); mThread->shutdown();
            CHECK(budget.snapshot().decode_estimates_in_flight == 0);
            CHECK(budget.snapshot().decode_estimated_bytes_in_flight == 0);
            CHECK(budget.snapshot().decode_unknown_estimates_in_flight == 0);
            CHECK(mThread->getPending() == 0);
            CHECK(inspected_raw_allocations == 1); CHECK(raw_allocation_accounted);
            if (failure == 2) CHECK(estimate_seen->load());
            REQUIRE(mainloop.size() == 1);
            if (failure == 0) CHECK_THROWS_AS(mainloop.runOne(), std::bad_alloc);
            else CHECK_THROWS_AS(mainloop.runOne(), std::runtime_error);
            CHECK(mainloop.size() == 0);
            CHECK(called->load() == (failure == 2 ? 1u : 0u));
            delete mThread; mThread = nullptr;
        }
        CHECK(diagnostics.copy().size() == 3);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: retained ready bytes permit a bounded six-worker burst with ample headroom",
        "[LLImageDecodeThread][PPD-486][decode-ahead-burst]")
    {
        ALNativeFrameBudget budget;
        ALNativeFrameBudget::FrameInputs input;
        input.frame = 1;
        input.os_available_bytes = input.process_headroom_bytes = 8ULL * 1024 * 1024 * 1024;
        budget.beginFrame(input);
        // Retain real controlled pixel buffers throughout the experiment.
        // Their logical primary bytes are the downstream input; the viewer's
        // publication queue/codec/GPU owners are outside this worker fixture.
        const std::vector<std::array<U8, 512>> retained_ready(128);
        ALNativeFrameBudget::StreamingBacklog ready;
        ready.queued_requests = retained_ready.size();
        for (const auto& pixels : retained_ready) ready.queued_input_bytes += pixels.size();
        REQUIRE(ready.queued_requests >= ALNativeFrameBudget::Limits{}.uploads_in_flight);
        REQUIRE(ready.queued_input_bytes == 64 * 1024);
        budget.updateStreaming(ready);
        CHECK_FALSE(budget.snapshot().memory_pressure);

        auto& estimates = ALNativeFrameBudget::instance();
        REQUIRE(estimates.snapshot().decode_estimates_in_flight == 0);
        mThread = new LLImageDecodeThread(true, limits(4, 6), false);
        mThread->updateFrameAdmission(budget);
        const auto admitted_limit = mThread->getDecodeStats().current;
        REQUIRE(admitted_limit >= 2); REQUIRE(admitted_limit <= 6);
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto completed = std::make_shared<completion_state>();
        std::set<U32> ids;
        for (unsigned i = 0; i < 6; ++i)
        {
            const auto id = mThread->decodeImage(new costed_image(gate), 2, false,
                                                new counting_responder(completed));
            REQUIRE(id != 0); REQUIRE(ids.insert(id).second);
        }
        // The exact original ceiling control reaches two; do not wait for
        // six under that control and turn a policy failure into a timeout.
        REQUIRE(gate->waitFor(admitted_limit));
        const auto running = mThread->getDecodeStats();
        CHECK(admitted_limit == 6);
        CHECK(running.active == 6);
        CHECK(running.waiting == 0);
        CHECK(estimates.snapshot().decode_estimates_in_flight == 6);
        CHECK(estimates.snapshot().decode_estimated_bytes_in_flight == 6 * 128 * 64 * 4 * 5);
        CHECK(completed->copy().empty());
        gate->release(); mThread->shutdown();
        CHECK(mThread->getPending() == 0);
        CHECK(mThread->getDecodeStats().completed == 6);
        CHECK(estimates.snapshot().decode_estimates_in_flight == 0);
        CHECK(estimates.snapshot().decode_estimated_bytes_in_flight == 0);
        check_failed_once(completed, ids); // Pixels/codec are controlled boundaries.
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: prepared permission is explicit primary-only J2C access",
        "[LLImageDecodeThread][prepared-cache-scope]")
    {
        prepared_worker_cache cache(mThread);
        REQUIRE(cache.waitReady());
        CHECK_FALSE(ALPreparedTextureCache::permitted());
        {
            ALPreparedTextureCache::AccessScope access(true);
            REQUIRE(ALPreparedTextureCache::permitted());
        }
        struct scenario { const char* name; bool explicit_argument, allowed, aux; S8 codec; int primary; };
        const std::array<scenario, 5> cases{{
            {"default argument", false, false, false, IMG_CODEC_J2C, 0},
            {"explicit allowed", true, true, false, IMG_CODEC_J2C, 1},
            {"explicit denied", true, false, false, IMG_CODEC_J2C, 0},
            {"aux overrides allowed", true, true, true, IMG_CODEC_J2C, 0},
            {"non J2C overrides allowed", true, true, false, IMG_CODEC_PNG, 0}
        }};
        for (const auto& test : cases)
        {
            CAPTURE(test.name);
            const auto observed = std::make_shared<prepared_permission_observation>();
            const auto completed = std::make_shared<completion_state>();
            mThread = new LLImageDecodeThread(true, limits(2, 2), false);
            LLPointer<LLImageFormatted> image = new prepared_scope_image(observed, test.codec);
            LLPointer<LLImageDecodeThread::Responder> responder = new prepared_scope_responder(observed, completed);
            const auto id = test.explicit_argument
                ? mThread->decodeImage(image, 0, test.aux, responder, {}, test.allowed)
                : mThread->decodeImage(image, 0, test.aux, responder);
            REQUIRE(id != 0);
            REQUIRE(completed->waitFor(1));
            mThread->shutdown();
            CHECK(observed->metadata.load() == 0);
            CHECK(observed->primary.load() == test.primary);
            CHECK(observed->primary_after_gate.load() == test.primary);
            CHECK(observed->auxiliary.load() == (test.aux ? 0 : -1));
            CHECK(observed->responder.load() == 0);
            // The original fixture deliberately provides no pixel buffer.
            check_failed_once(completed, {id});
            REQUIRE(ALPreparedTextureCache::snapshot().ready);
            delete mThread; mThread = nullptr;
        }
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: prepared permission remains thread-local across overlapping requests",
        "[LLImageDecodeThread][prepared-cache-scope]")
    {
        prepared_worker_cache cache(mThread);
        REQUIRE(cache.waitReady());
        const auto gate = std::make_shared<decode_gate>();
        release_decode_gate release{gate};
        const auto allowed = std::make_shared<prepared_permission_observation>();
        const auto denied = std::make_shared<prepared_permission_observation>();
        const auto completed = std::make_shared<completion_state>();
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        const auto first = mThread->decodeImage(new prepared_scope_image(allowed, IMG_CODEC_J2C, gate),
            0, false, new prepared_scope_responder(allowed, completed), {}, true);
        const auto second = mThread->decodeImage(new prepared_scope_image(denied, IMG_CODEC_J2C, gate),
            0, false, new prepared_scope_responder(denied, completed), {}, false);
        REQUIRE(first != 0); REQUIRE(second != 0); REQUIRE(first != second);
        REQUIRE(gate->waitFor(2));
        CHECK(allowed->primary.load() == 1);
        CHECK(denied->primary.load() == 0);
        gate->release();
        REQUIRE(completed->waitFor(2));
        mThread->shutdown();
        CHECK(allowed->primary_after_gate.load() == 1);
        CHECK(denied->primary_after_gate.load() == 0);
        CHECK(allowed->metadata.load() == 0); CHECK(denied->metadata.load() == 0);
        CHECK(allowed->responder.load() == 0); CHECK(denied->responder.load() == 0);
        check_failed_once(completed, {first, second});
        REQUIRE(ALPreparedTextureCache::snapshot().ready);
    }

    TEST_CASE_METHOD(imagedecodethread_test,
        "LLImageDecodeThread: prepared permission restores before exception diagnostics",
        "[LLImageDecodeThread][prepared-cache-scope]")
    {
        prepared_worker_cache cache(mThread);
        REQUIRE(cache.waitReady());
        REQUIRE_FALSE(LL::WorkQueue::getInstance("mainloop"));
        LL::WorkQueue mainloop("mainloop", 1024, false);
        const auto diagnostic_permission = std::make_shared<std::atomic<int>>(-1);
        decode_exception_log diagnostics(false, diagnostic_permission);
        const auto observed = std::make_shared<prepared_permission_observation>();
        const auto completed = std::make_shared<completion_state>();
        mThread = new LLImageDecodeThread(true, limits(2, 2), false);
        const auto id = mThread->decodeImage(new prepared_scope_image(observed, IMG_CODEC_J2C, {}, true),
            0, false, new prepared_scope_responder(observed, completed), {}, true);
        REQUIRE(id != 0);
        mThread->shutdown();
        REQUIRE(ALPreparedTextureCache::snapshot().ready);
        CHECK(observed->metadata.load() == 0);
        CHECK(observed->primary.load() == 1);
        CHECK(observed->primary_after_gate.load() == 1);
        CHECK(observed->auxiliary.load() == -1);
        CHECK(observed->responder.load() == -1);
        CHECK(diagnostic_permission->load() == 0);
        REQUIRE(diagnostics.copy().size() == 1);
        REQUIRE(mainloop.size() == 1);
        CHECK_THROWS_AS(mainloop.runOne(), std::runtime_error);
        CHECK(mainloop.size() == 0);
        CHECK(completed->copy().empty());
        CHECK(mThread->getPending() == 0);
    }
}
