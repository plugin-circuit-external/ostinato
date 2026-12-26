// Stands in for https://github.com/cameron314/readerwriterqueue, which has no semaphores for WebAssembly. The original only needs
// these two calls: one thread writes, another reads, and neither waits.
#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace moodycamel
{
template <typename Type>
class ReaderWriterQueue
{
public:
    explicit ReaderWriterQueue (size_t maxSize) : fifo ((int) maxSize + 1), items (maxSize + 1) {}

    bool try_enqueue (const Type& item)
    {
        const auto scope = fifo.write (1);
        if (scope.blockSize1 == 0)
            return false;
        items[(size_t) scope.startIndex1] = item;
        return true;
    }

    bool try_dequeue (Type& item)
    {
        const auto scope = fifo.read (1);
        if (scope.blockSize1 == 0)
            return false;
        item = items[(size_t) scope.startIndex1];
        return true;
    }

private:
    juce::AbstractFifo fifo;
    std::vector<Type> items;
};
} // namespace moodycamel
