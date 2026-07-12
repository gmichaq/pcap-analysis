#pragma once


template <typename T>
struct EventSink {
    virtual ~EventSink() = default;
    virtual void on_event(const T&) = 0;
    virtual void on_error() = 0;
    virtual void on_end_of_stream() = 0;
};
