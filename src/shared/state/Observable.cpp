//
// Created by meriem on 11/29/26.
//
#include "Observable.h"
#include "Observer.h"
#include <algorithm>
namespace state
{
    Observable::Observable ()
        : notificationBatchDepth(0), notificationPending(false) {}
    Observable::~Observable () {};
    void Observable::addObserver (Observer* observer)
    {
        if (observer != nullptr && std::find(observers.begin(), observers.end(), observer)== observers.end())
        {
            observers.push_back(observer);
        }
    }
    void Observable::removeObserver (Observer* observer)
    {
        observers.erase(
        std::remove(observers.begin(), observers.end(), observer),
        observers.end()
    );
    }

    void Observable::notifyObservers()
    {
        if (notificationBatchDepth > 0) {
            notificationPending = true;
            return;
        }

        // Keep iteration stable if an observer subscribes or unsubscribes
        // while handling its update.
        const auto snapshot = observers;
        for (auto* observer : snapshot)
        {
            if (observer != nullptr &&
                std::find(observers.begin(), observers.end(), observer) != observers.end())
                observer->update();
        }
    }

    void Observable::beginNotificationBatch()
    {
        ++notificationBatchDepth;
    }

    void Observable::endNotificationBatch(bool commit)
    {
        if (notificationBatchDepth == 0)
            return;

        if (!commit)
            notificationPending = false;

        --notificationBatchDepth;
        if (notificationBatchDepth == 0 && notificationPending) {
            notificationPending = false;
            notifyObservers();
        }
    }
}
