//
// Created by meriem on 11/29/26.
//
#include "Observable.h"
#include "Observer.h"
#include <algorithm>
namespace state
{
    Observable::Observable () {};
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
        for (auto* observer : observers)
        {
            observer->update();
        }
    }
}
