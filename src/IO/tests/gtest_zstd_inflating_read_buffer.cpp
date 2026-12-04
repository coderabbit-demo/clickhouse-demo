#include <IO/ReadBufferFromMemory.h>
#include <IO/ZstdInflatingReadBuffer.h>
#include <gtest/gtest.h>

TEST(ZstdInflatingReadBuffer, StartsAtCurrentInputPosition)
{
    const std::string_view payload = "compressed payload";
    std::string data = "prefix";
    const size_t offset = data.size();
    data.resize(offset + ZSTD_compressBound(payload.size()));
    const size_t compressed_size = ZSTD_compress(data.data() + offset, data.size() - offset, payload.data(), payload.size(), 1);
    ASSERT_FALSE(ZSTD_isError(compressed_size)) << ZSTD_getErrorName(compressed_size);
    data.resize(offset + compressed_size);

    auto input = std::make_unique<DB::ReadBufferFromMemory>(data);
    auto & nested = *input;
    input->ignore(offset);
    DB::ZstdInflatingReadBuffer reader(std::move(input));

    std::string decoded(payload.size(), '\0');
    reader.readStrict(decoded.data(), decoded.size());
    EXPECT_EQ(decoded, payload);
    ASSERT_EQ(nested.count(), data.size());
    EXPECT_TRUE(reader.eof());
}
