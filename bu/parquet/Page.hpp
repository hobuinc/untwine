#pragma once

struct Page
{
    bool compressed;
    int32_t uncompressedSize;
    int32_t compressedSize;
    int32_t numValues;
};
