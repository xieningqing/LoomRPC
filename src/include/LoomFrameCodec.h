#ifndef LOOM_FRAMECODEC_H
#define LOOM_FRAMECODEC_H

#include "rpc_header.pb.h"
#include<cstddef>
#include<cstdint>
#include<string>
#include<vector>

struct LoomDecodedFrame
{
    Loom::LoomRpcHeader header;
    std::string args;
};

class LoomFrameCodec
{
public:
    // 构造请求帧：
    // [total_len][header_len][serialized header][serialized args]
    static bool EncodeRequest(const Loom::LoomRpcHeader &header,const std::string &args,std::string *encoded);
};

class LoomFrameDecoder
{
public:
     // max_frame_size 表示 total_len 的最大允许值。
     explicit LoomFrameDecoder(std::uint32_t max_frame_size = 8*1024*1024);

     // 输入可以是完整帧、半帧或多帧。
    // 返回 false 表示发现非法长度、非法 Header 或参数长度不匹配。
    bool Feed(const void* data,std::size_t size,std::vector<LoomDecodedFrame> *frames);

    bool has_error() const;
    std::size_t buffered_bytes() const;
    void Reset();

private:
    std::string buffer_;
    std::uint32_t max_frame_size_;
    bool error_;
};

#endif