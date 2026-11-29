/**
 * @file llsound_loading_test.cpp
 * @brief Decoded sound publication and notification residency.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */

#include "linden_common.h"

#include "llaudioengine.h"
#include "lldir.h"
#include "llwavfile.h"
#include "threadpool.h"
#include "workqueue.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>

namespace
{
class TestBuffer final : public LLAudioBuffer
{
public:
    TestBuffer(unsigned& uploads, U8& last_sample)
        : mUploads(uploads), mLastSample(last_sample) {}
    bool loadWAV(std::vector<U8> bytes) override
    {
        ++mUploads;
        LLAudio::WavInfo wav;
        if (!LLAudio::parseWav(bytes, wav))
        {
            return false;
        }
        mLastSample = wav.pcm.front();
        return true;
    }
    U32 getLength() override { return 1; }
    void setInUse(bool used) { mInUse = used; }

private:
    unsigned& mUploads;
    U8& mLastSample;
};

class TestChannel final : public LLAudioChannel
{
public:
    TestChannel(unsigned& plays, unsigned& synced) : mPlays(plays), mSynced(synced) {}
    void play() override
    {
        if (mCurrentSourcep && mCurrentBufferp)
        {
            ++mPlays;
            mPlaying = true;
            mCurrentSourcep->setPlayedOnce(true);
        }
    }
    void playSynced(LLAudioChannel*) override { ++mSynced; play(); }
    void cleanup() override { mPlaying = false; mCurrentBufferp = nullptr; }
    bool isPlaying() override { return mPlaying; }
    void update3DPosition() override {}
    void updateLoop() override {}
    void finish() { mPlaying = false; }
    void loop() { mLoopedThisFrame = true; }

private:
    unsigned& mPlays;
    unsigned& mSynced;
    bool mPlaying = false;
};

class TestEngine final : public LLAudioEngine
{
public:
    ~TestEngine() override { shutdown(); }
    std::string getDriverName(bool) override { return "test"; }
    LLStreamingAudioInterface* createDefaultStreamingAudioImpl() const override { return nullptr; }
    void updateWind(LLVector3, F32) override {}

    LLAudioSource* addSource()
    {
        auto* source = new LLAudioSource(LLUUID::generateNewID(), LLUUID::null, 1.f, AUDIO_TYPE_UI);
        source->setForcedPriority(true);
        addAudioSource(source);
        return source;
    }

    TestChannel* channelFor(const LLAudioSource* source)
    {
        for (auto* channel : mChannels)
        {
            if (channel && channel->getSource() == source)
            {
                return static_cast<TestChannel*>(channel);
            }
        }
        return nullptr;
    }

    std::size_t ordinaryCount() const
    {
        return std::count_if(mBuffers.begin(), mBuffers.end(), [](auto* buffer) { return buffer; });
    }

    void markOrdinaryInUse(bool used)
    {
        for (auto* buffer : mBuffers)
        {
            if (buffer)
            {
                static_cast<TestBuffer*>(buffer)->setInUse(used);
            }
        }
    }

    unsigned uploads = 0;
    unsigned plays = 0;
    unsigned synced = 0;
    U8 last_sample = 0;

private:
    LLAudioBuffer* createBuffer() override { return new TestBuffer(uploads, last_sample); }
    LLAudioChannel* createChannel() override { return new TestChannel(plays, synced); }
    bool initWind() override { return false; }
    void cleanupWind() override {}
    void setInternalGain(F32) override {}
    void allocateListener() override {}
};

struct SoundLoading
{
    LL::WorkQueue main{"mainloop", 16};
    LL::ThreadPool worker{"General", 1, 8, false, true};
    std::filesystem::path cache = std::filesystem::temp_directory_path() / LLUUID::generateNewID().asString();
    std::unique_ptr<TestEngine> engine;

    SoundLoading()
    {
        REQUIRE(gDirUtilp->setCacheDir(cache.string()));
        init();
    }

    ~SoundLoading()
    {
        engine.reset();
        gAudiop = nullptr;
        gDirUtilp->setCacheDir("");
        std::error_code error;
        std::filesystem::remove_all(cache, error);
    }

    void init()
    {
        engine = std::make_unique<TestEngine>();
        gAudiop = engine.get();
        REQUIRE(engine->init(nullptr, "sound loading fixture"));
    }

    std::filesystem::path path(const LLUUID& id)
    {
        return cache / (id.asString() + ".dsf");
    }

    LLUUID writeSound(U8 sample)
    {
        LLUUID id = LLUUID::generateNewID();
        writeSound(id, sample);
        return id;
    }

    void writeSound(const LLUUID& id, U8 sample)
    {
        const U8 wav[] = {
            'R','I','F','F', 38,0,0,0, 'W','A','V','E',
            'f','m','t',' ', 16,0,0,0, 1,0, 1,0, 0x44,0xac,0,0, 0x88,0x58,1,0, 2,0, 16,0,
            'd','a','t','a', 2,0,0,0, sample,0
        };
        std::ofstream file(path(id), std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char*>(wav), sizeof(wav));
        REQUIRE(file.good());
    }

    void load(const LLUUID& id)
    {
        CHECK_FALSE(engine->updateBufferForData(engine->getAudioData(id)));
    }

    void finishReads()
    {
        worker.getQueue().runPending();
        main.runPending();
    }
};
}

TEST_CASE_METHOD(SoundLoading, "Cold notification submission does not read or play until its work and reply run", "[audio-load]")
{
    const LLUUID id = writeSound(23);
    engine->setPreloadedUISounds({id});
    auto* source = engine->addSource();
    const auto begin = std::chrono::steady_clock::now();
    CHECK_FALSE(source->play(id));
    const auto submit = std::chrono::steady_clock::now() - begin;
    CHECK(worker.getQueue().size() == 1);
    CHECK_FALSE(source->getCurrentBuffer());
    CHECK(engine->uploads == 0);
    CHECK(engine->plays == 0);

    // Hold off the worker for a known interval, then change the file. If
    // submission had consumed the sound, it would have seen the old byte.
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    writeSound(id, 47);
    std::thread thread([&] { worker.getQueue().runPending(); });
    thread.join();
    CHECK(engine->uploads == 0);
    CHECK(engine->plays == 0);
    main.runPending();
    CHECK(engine->last_sample == 47);
    CHECK(engine->uploads == 1);
    CHECK(engine->ordinaryCount() == 0);
    CHECK(engine->plays == 0);
    engine->idle();
    CHECK(engine->plays == 1);
    const auto cold = std::chrono::steady_clock::now() - begin;

    source->stop();
    const auto hot_start = std::chrono::steady_clock::now();
    for (int i = 0; i < 20; ++i)
    {
        CHECK(source->play(id));
        source->stop();
    }
    const auto hot = (std::chrono::steady_clock::now() - hot_start) / 20;
    CHECK(engine->plays == 21);
    CHECK(engine->uploads == 1);
    CHECK(worker.getQueue().size() == 0);
    WARN("Cold play submission, delayed readiness, hot play/stop mean in microseconds: "
         << std::chrono::duration_cast<std::chrono::microseconds>(submit).count() << ", "
         << std::chrono::duration_cast<std::chrono::microseconds>(cold).count() << ", "
         << std::chrono::duration_cast<std::chrono::microseconds>(hot).count());
}

TEST_CASE_METHOD(SoundLoading, "Stopped and replaced pending sounds cannot start playback", "[audio-load]")
{
    const auto old = writeSound(13);
    const auto next = writeSound(29);
    auto* source = engine->addSource();
    CHECK_FALSE(source->play(old));
    source->stop();
    finishReads();
    engine->idle();
    CHECK(engine->plays == 0);

    // The old sound is ready this time. Replacing it with a cold sound must
    // detach the channel before its new buffer can be published.
    REQUIRE(source->play(old));
    CHECK_FALSE(source->play(next));
    CHECK_FALSE(engine->channelFor(source));
    CHECK(engine->plays == 1);
    finishReads();
    CHECK(engine->plays == 1);
    engine->idle();
    CHECK(engine->plays == 2);
    CHECK(source->getCurrentData()->getID() == next);
}

TEST_CASE_METHOD(SoundLoading, "Queue waits for the head and retains synchronized starts", "[audio-load]")
{
    const auto first = writeSound(7);
    const auto second = writeSound(11);
    load(second); // Complete the queued sound before the head.
    auto* source = engine->addSource();
    source->setQueueSounds(true);
    CHECK_FALSE(source->play(first));
    CHECK_FALSE(source->play(second));
    worker.getQueue().runOne();
    main.runPending();
    engine->idle();
    REQUIRE(source->getCurrentData()->getID() == first);
    REQUIRE(source->getQueuedData()->getID() == second);
    CHECK(engine->plays == 0);
    finishReads();
    engine->idle();
    REQUIRE(engine->channelFor(source));
    CHECK(engine->plays == 1);

    SECTION("A loop keeps playing until its boundary")
    {
        source->setLoop(true);
        engine->idle();
        REQUIRE(source->getCurrentData()->getID() == first);
        engine->channelFor(source)->loop();
    }
    SECTION("A synchronized replacement stays waiting")
    {
        source->setSyncSlave(true);
        engine->channelFor(source)->finish();
    }
    engine->idle();
    REQUIRE(source->getCurrentData()->getID() == second);
    CHECK_FALSE(source->getQueuedData());
    CHECK(engine->plays == (source->isSyncSlave() ? 1 : 2));

    if (source->isSyncSlave())
    {
        auto* master = engine->addSource();
        master->setLoop(true);
        master->setSyncMaster(true);
        REQUIRE(master->play(first));
        engine->channelFor(master)->loop();
        engine->idle();
        CHECK(engine->synced == 1);
        CHECK(engine->plays == 3);
    }
}

TEST_CASE_METHOD(SoundLoading, "Rejected sound work or reply settles and can retry", "[audio-load]")
{
    const auto id = writeSound(42);
    SECTION("Worker rejects a submission")
    {
        for (int i = 0; i < 8; ++i)
        {
            REQUIRE(worker.getQueue().tryPost([] {}));
        }
        load(id);
        CHECK(worker.getQueue().size() == 8);
    }
    SECTION("Main loop rejects a reply")
    {
        for (int i = 0; i < 16; ++i)
        {
            REQUIRE(main.tryPost([] {}));
        }
        load(id);
    }
    finishReads();
    CHECK_FALSE(engine->getAudioData(id)->getBuffer());
    CHECK_FALSE(engine->getAudioData(id)->hasWAVLoadFailed());
    engine->idle();
    load(id);
    finishReads();
    CHECK(engine->getAudioData(id)->getBuffer());
    CHECK(engine->uploads == 1);
}

TEST_CASE_METHOD(SoundLoading, "Removed and corrupt WAV files settle without publishing", "[audio-load]")
{
    const auto id = writeSound(19);
    auto* data = engine->getAudioData(id);
    load(id);
    SECTION("File disappears before the read")
    {
        std::filesystem::remove(path(id));
        finishReads();
        CHECK_FALSE(data->hasDecodedData());
        CHECK_FALSE(data->hasWAVLoadFailed());
        CHECK(engine->uploads == 0);
    }
    SECTION("File is truncated before the read")
    {
        std::ofstream(path(id), std::ios::binary | std::ios::trunc) << "RIFF";
        finishReads();
        CHECK(data->hasWAVLoadFailed());
        CHECK(engine->uploads == 1);
    }
    CHECK_FALSE(data->getBuffer());
    CHECK(engine->ordinaryCount() == 0);
}

TEST_CASE_METHOD(SoundLoading, "Old incarnation replies cannot fill the new engine for the same UUID", "[audio-load]")
{
    const auto id = writeSound(31);
    load(id);
    SECTION("An enqueued read can be canceled before it starts") {}
    SECTION("A completed worker result can arrive after teardown") { worker.getQueue().runPending(); }
    engine.reset();
    init();
    writeSound(id, 53);
    load(id);
    finishReads();
    REQUIRE(engine->getAudioData(id)->getBuffer());
    CHECK(engine->uploads == 1);
    CHECK(engine->last_sample == 53);
}

TEST_CASE_METHOD(SoundLoading, "Configured notification buffers survive ordinary LRU and retire after use", "[audio-load]")
{
    const auto old_pin = writeSound(8);
    engine->setPreloadedUISounds({old_pin});
    finishReads();
    const LLAudioBuffer* old = engine->getAudioData(old_pin)->getBuffer();
    REQUIRE(old);
    CHECK(engine->ordinaryCount() == 0);

    const auto preview = writeSound(9);
    load(preview);
    finishReads();
    REQUIRE(engine->getAudioData(preview)->getBuffer());
    for (int i = 1; i <= LL_MAX_AUDIO_BUFFERS; ++i)
    {
        load(writeSound(U8(i)));
        finishReads();
    }
    CHECK(engine->ordinaryCount() == LL_MAX_AUDIO_BUFFERS);
    CHECK_FALSE(engine->getAudioData(preview)->getBuffer());
    CHECK(engine->getAudioData(old_pin)->getBuffer() == old);

    const auto waiting = writeSound(99);
    engine->markOrdinaryInUse(true);
    for (int i = 0; i < 4; ++i)
    {
        load(waiting);
        CHECK(worker.getQueue().size() == 0);
    }
    CHECK_FALSE(engine->getAudioData(waiting)->hasWAVLoadFailed());
    engine->markOrdinaryInUse(false);
    load(waiting);
    finishReads();
    CHECK(engine->getAudioData(waiting)->getBuffer());

    auto* source = engine->addSource();
    REQUIRE(source->play(old_pin));
    for (int i = 0; i < 4; ++i)
    {
        const auto new_pin = writeSound(42);
        engine->setPreloadedUISounds({new_pin});
        finishReads();
        REQUIRE(engine->getAudioData(new_pin)->getBuffer());
        CHECK(engine->getAudioData(old_pin)->getBuffer() == old);
        CHECK(engine->ordinaryCount() == LL_MAX_AUDIO_BUFFERS);
        engine->setPreloadedUISounds({});
        CHECK_FALSE(engine->getAudioData(new_pin)->getBuffer());
    }
    source->stop();
    engine->idle();
    CHECK_FALSE(engine->getAudioData(old_pin)->getBuffer());
}

TEST_CASE_METHOD(SoundLoading, "Replacing a configured sound retires an unneeded pending preload", "[audio-load]")
{
    const auto old = writeSound(5);
    const auto next = writeSound(12);
    engine->setPreloadedUISounds({old});

    bool needed_by_playback = false;
    SECTION("An unused request retires with the setting") {}
    SECTION("A play request can join the same read")
    {
        load(old);
        needed_by_playback = true;
    }
    engine->setPreloadedUISounds({next});
    finishReads();
    CHECK(engine->getAudioData(next)->getBuffer());
    CHECK(bool(engine->getAudioData(old)->getBuffer()) == needed_by_playback);
    CHECK(engine->ordinaryCount() == (needed_by_playback ? 1 : 0));
}
