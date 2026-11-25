#pragma once

#include <cassert>
#include <cstdlib>
#include <cstring>
#include <zstd.h>

#include "Definitions.hpp"
#include "../../untwine/FatalError.hpp"

class Buffer
{
private:
    static const std::size_t DefaultElts = 10'000;
    static const std::size_t DefaultEltSize = 4;
    static const std::size_t DefaultSize = DefaultElts * DefaultEltSize;

public:
    Buffer()
    {
        m_start = m_pos = (char *)malloc(DefaultSize);
        m_end = m_start + DefaultSize;
    }

    Buffer(Buffer&& other)
    {
        m_start = other.m_start;
        m_end = other.m_end;
        m_pos = other.m_pos;
        other.m_start = nullptr;
        other.m_end = nullptr;
        other.m_pos = nullptr;
    }

    Buffer(std::size_t size)
    {
        m_start = m_pos = (char *)malloc(size);
        m_end = m_start + size;
    }

    ~Buffer()
    {
        release();
    }

    void expand()
    {
        expand(m_end - m_start + DefaultSize);
    }

    void expand(std::size_t size)
    {
        if (capacity() >= size)
            return;

        std::size_t used = m_pos - m_start;
        m_start = (char *)realloc(m_start, size);
        m_end = m_start + size;
        m_pos = m_start + used;
    }

    char *getPos(size_t size)
    {
        assert(size < DefaultSize);
        if (m_pos + size > m_end)
            expand();
        char *pos = m_pos;
        m_pos += size;
        return pos;
    }

    // Right now we just copy the data to the destination buffer.
    void compress(Buffer& dst, CompressionCodec codec)
    {
        // No compression
        if (codec == CompressionCodec::UNCOMPRESSED)
        {
            dst.expand(size());
            std::memcpy(dst.m_start, m_start, size());
            dst.m_end = dst.m_pos = dst.m_start + size();
        }
        else if (codec == CompressionCodec::ZSTD)
        {
            dst.expand(ZSTD_compressBound(size()));
            size_t compressedSize = ZSTD_compress(dst.m_pos, dst.capacity(), m_start, size(), 5);
            if (ZSTD_isError(compressedSize))
                throw untwine::FatalError(std::string("Error during compression: ") +
                        ZSTD_getErrorName(compressedSize) + ".");
            dst.m_pos += compressedSize;
        }
        else
            throw untwine::FatalError("Unsupported compression codec (" +
                std::to_string((int)codec) + ").");
    }

    void release()
    {
        free(m_start);
        m_start = nullptr;
        m_pos = nullptr;
        m_end = nullptr;
    }

    const char *data() const
    { return m_start; }

    char *start()
    { return m_start; }

    std::size_t size() const
    { return m_pos - m_start; }

    std::size_t capacity() const
    { return m_end - m_start; }

private:
    char *m_start;
    char *m_pos;
    char *m_end;
};

