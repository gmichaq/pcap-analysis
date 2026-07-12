#pragma once

#include "event_sink.hpp"

#include <vector>
#include <iostream>
#include <cstdint>


template <typename T>
class EventDispatcher {
public:
    EventDispatcher() = default;
    
    void add_sink(EventSink<T>* sink) {
        sinks.push_back(sink);
    }

    void dispatch(const T& t) {
        for (auto* s : sinks) {
            s->on_event(t);
        }
    }

    void error() {
        for (auto* s : sinks) {
            s->on_error();
        }
    }

    void end() {
        for (auto* s : sinks) {
            s->on_end_of_stream();
        }
    }

private:
    std::vector<EventSink<T>*> sinks;
};
