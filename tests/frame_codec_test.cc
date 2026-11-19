// 阶段 5 验收：验证长度前缀帧的编码、半包、粘包和非法长度处理。
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "LoomFrameCodec.h"

namespace
{

bool BuildRequest(std::string *encoded)
{
    Loom::LoomRpcHeader header;
    header.set_service_name("UserServiceRpc");
    header.set_method_name("Login");

    return LoomFrameCodec::EncodeRequest(
        header,
        "serialized-login-request",
        encoded);
}

bool CheckFrame(const LoomDecodedFrame &frame)
{
    return frame.header.service_name() == "UserServiceRpc" &&
           frame.header.method_name() == "Login" &&
           frame.header.args_size() == 24 &&
           frame.args == "serialized-login-request";
}

bool CheckCompleteFrame(const std::string &encoded)
{
    LoomFrameDecoder decoder;
    std::vector<LoomDecodedFrame> frames;

    if (!decoder.Feed(encoded.data(), encoded.size(), &frames))
    {
        return false;
    }

    return frames.size() == 1 && CheckFrame(frames.front()) &&
           decoder.buffered_bytes() == 0;
}

bool CheckByteByByte(const std::string &encoded)
{
    LoomFrameDecoder decoder;
    std::vector<LoomDecodedFrame> frames;

    for (const char byte : encoded)
    {
        if (!decoder.Feed(&byte, 1, &frames))
        {
            return false;
        }
    }

    return frames.size() == 1 && CheckFrame(frames.front()) &&
           decoder.buffered_bytes() == 0;
}

bool CheckHalfFrame(const std::string &encoded)
{
    LoomFrameDecoder decoder;
    std::vector<LoomDecodedFrame> frames;

    const std::size_t half = encoded.size() / 2;
    if (!decoder.Feed(encoded.data(), half, &frames))
    {
        return false;
    }

    return frames.empty() && decoder.buffered_bytes() == half;
}

bool CheckStickyFrames(const std::string &encoded)
{
    LoomFrameDecoder decoder;
    std::vector<LoomDecodedFrame> frames;
    const std::string sticky = encoded + encoded;

    if (!decoder.Feed(sticky.data(), sticky.size(), &frames))
    {
        return false;
    }

    return frames.size() == 2 && CheckFrame(frames[0]) &&
           CheckFrame(frames[1]) && decoder.buffered_bytes() == 0;
}

bool CheckInvalidFrame(const std::string &encoded)
{
    // total_len 小于 header_len 字段本身，必须被拒绝。
    std::string invalid = encoded;
    invalid[0] = 0;
    invalid[1] = 0;
    invalid[2] = 0;
    invalid[3] = 3;

    LoomFrameDecoder decoder;
    std::vector<LoomDecodedFrame> frames;
    return !decoder.Feed(invalid.data(), invalid.size(), &frames) &&
           decoder.has_error();
}

} // namespace

int main()
{
    std::string encoded;
    if (!BuildRequest(&encoded) || encoded.empty())
    {
        std::cerr << "failed to encode request frame" << std::endl;
        return 1;
    }

    if (!CheckCompleteFrame(encoded) ||
        !CheckByteByByte(encoded) ||
        !CheckHalfFrame(encoded) ||
        !CheckStickyFrames(encoded) ||
        !CheckInvalidFrame(encoded))
    {
        std::cerr << "frame codec checks failed" << std::endl;
        return 1;
    }

    std::cout << "stage 5 frame codec passed" << std::endl;
    return 0;
}
