/**
 * @file llimageworker.h
 * @brief Object for managing images and their textures.
 *
 * $LicenseInfo:firstyear=2000&license=viewerlgpl$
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

#ifndef LL_LLIMAGEWORKER_H
#define LL_LLIMAGEWORKER_H

#include "llimage.h"
#include "llpointer.h"
#include "threadpool_fwd.h"
#include "alimagedecodescheduler.h"
#include <atomic>

class ALNativeFrameBudget;

class LLImageDecodeThread
{
public:
    class Responder : public LLThreadSafeRefCount
    {
    protected:
        virtual ~Responder();
    public:
        virtual void completed(bool success, const std::string& error_message, LLImageRaw* raw, LLImageRaw* aux, U32 request_id) = 0;
    };

public:
    LLImageDecodeThread(bool threaded = true);
    LLImageDecodeThread(bool threaded, ALImageDecodeScheduler::Limits limits,
                        bool adaptive = true, ALImageDecodeScheduler::Now now = {});
    virtual ~LLImageDecodeThread();

    // meant to resemble LLQueuedThread::handle_t
    typedef U32 handle_t;
    // Shared request interest; cancellation never changes decoder ownership mid-call.
    using Cancellation = std::shared_ptr<std::atomic<bool>>;
    handle_t decodeImage(const LLPointer<LLImageFormatted>& image,
                         S32 discard, bool needs_aux,
                         const LLPointer<Responder>& responder,
                         const Cancellation& cancellation = {},
                         bool prepared_cache_allowed = false);
    size_t getPending();
    size_t update(F32 max_time_ms);
    ALImageDecodeScheduler::Snapshot getDecodeStats() const;
    // Main-thread control tick, also used with an injected clock by the worker
    // regression tests. Normal update() samples Darwin pressure at most 2 Hz.
    void updateConcurrency(const ALImageDecodeScheduler::Pressure& pressure);
    void updateFrameAdmission(const ALNativeFrameBudget& budget);
    S32 getTotalDecodeCount() { return mDecodeCount; }
    void shutdown();

private:
    // As of SL-17483, LLImageDecodeThread is no longer itself an
    // LLQueuedThread - instead this is the API by which we submit work to the
    // "ImageDecode" ThreadPool.
    ALImageDecodeScheduler::Now mNow;
    std::shared_ptr<ALImageDecodeScheduler> mScheduler;
    std::unique_ptr<LL::ThreadPool> mThreadPool;
    LLAtomicU32 mDecodeCount;
    ALImageDecodeScheduler::TimePoint mLastControlUpdate;
    ALImageDecodeScheduler::TimePoint mLastStatsLog;
    bool mHaveControlUpdate = false;
    bool mHaveStatsLog = false;
    unsigned mLastLoggedLimit = 0;
};

#endif
