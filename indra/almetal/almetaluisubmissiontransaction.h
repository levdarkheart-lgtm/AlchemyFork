/**
 * @file almetaluisubmissiontransaction.h
 * @brief UI producer settlement before optional drawable-copy work.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once
#include <utility>

// Stack-only transaction used by the actual UI finish owner. A successful
// producer commit is irreversible: later display acquisition/copy failures
// must never abandon that producer's reconstruction/interpolation history.
template<class Settlement>
class ALMetalUISubmissionTransaction final
{
public:
    explicit ALMetalUISubmissionTransaction(Settlement settlement)
        : mSettlement(std::move(settlement)) {}
    ~ALMetalUISubmissionTransaction() { if (!mSettled) mSettlement(false); }
    ALMetalUISubmissionTransaction(const ALMetalUISubmissionTransaction&) = delete;
    ALMetalUISubmissionTransaction& operator=(const ALMetalUISubmissionTransaction&) = delete;

    void markCommitted()
    {
        if (mSettled) return;
        mSettled = true;
        mSettlement(true);
    }

    template<class SubmitProducer, class DrawableWork>
    bool commitBeforeDrawableWork(SubmitProducer&& submit, DrawableWork&& drawables)
    {
        if (mSettled || !std::forward<SubmitProducer>(submit)()) return false;
        markCommitted();
        return std::forward<DrawableWork>(drawables)();
    }

private:
    Settlement mSettlement;
    bool mSettled = false;
};
