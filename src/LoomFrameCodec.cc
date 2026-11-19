#include "LoomFrameCodec.h"
#include "rpc_header.pb.h"

#include<algorithm>
#include <atomic>
#include<limits>

namespace  {
    std::uint32_t ReadUint32BE(const char *data)
    {
    const unsigned char *bytes =
        reinterpret_cast<const unsigned char *>(data);

    return (static_cast<std::uint32_t>(bytes[0]) << 24) |
           (static_cast<std::uint32_t>(bytes[1]) << 16) |
           (static_cast<std::uint32_t>(bytes[2]) << 8) |
           static_cast<std::uint32_t>(bytes[3]);
    }

    void AppendUint32BE(std::uint32_t value, std::string *output)
    {
        output->push_back(static_cast<char>((value >> 24) & 0xff));
        output->push_back(static_cast<char>((value >> 16) & 0xff));
        output->push_back(static_cast<char>((value >> 8) & 0xff));
        output->push_back(static_cast<char>(value & 0xff));
    }
}

bool LoomFrameCodec::EncodeRequest(const Loom::LoomRpcHeader &header, const std::string &args, std::string *encoded)
{
    if(encoded == nullptr || args.size() > std::numeric_limits<std::uint32_t>::max()){
        return false;
    }

    // 使用副本自动修正 args_size，避免调用方传入错误长度。
    std::string serialized_header;
    Loom::LoomRpcHeader header_copy = header;
    header_copy.set_args_size(static_cast<std::uint32_t>(args.size()));

    if(!header_copy.SerializeToString(&serialized_header)){
        return false;
    }

    if(serialized_header.size() > std::numeric_limits<std::uint32_t>::max() - 4 - static_cast<std::uint32_t>(args.size())){
        return false;
    }

    const std::uint32_t header_size = static_cast<std::uint32_t>(serialized_header.size());
    const std::uint32_t total_size = 4 + header_size + static_cast<std::uint32_t>(args.size());

    encoded->clear();
    encoded->reserve(4 + header_size);

    AppendUint32BE(total_size, encoded);
    AppendUint32BE(header_size, encoded);
    encoded->append(serialized_header);
    encoded->append(args);

    return true;
}


LoomFrameDecoder::LoomFrameDecoder(std::uint32_t max_frame_size) : max_frame_size_(max_frame_size),error_(false){}

bool LoomFrameDecoder::Feed(const void* data,std::size_t size,std::vector<LoomDecodedFrame> *frames)
{
    if(frames == nullptr || error_){
        return false;
    }

    if(size > 0 && data == nullptr)
    {
        error_ = true;
        buffer_.clear();
        return false;
    }

    if(size > 0){
        buffer_.append(static_cast<const char*>(data),size);
    }

    while(true){
        // 还没有完整的 total_len 字段，等待后续输入。
        if(buffer_.size() < 4){
            return true;
        }

        const std::uint32_t total_size = ReadUint32BE(buffer_.data());
         // total_size 至少要包含 header_len 字段。
        if(total_size < 4 || total_size > max_frame_size_){
            error_ = true;
            buffer_.clear();
            return false;
        }

        const std::uint32_t frame_size = static_cast<std::uint32_t>(total_size) + 4;

        //等待下次feed
        if(buffer_.size() < frame_size){
            return true;
        }
        const std::uint32_t header_size = ReadUint32BE(buffer_.data() + 4);

        if(header_size > total_size - 4){
            error_ = true;
            buffer_.clear();
            return false;
        }

        const std::uint32_t args_size = total_size - 4 - header_size;
        const char* header_data = buffer_.data() + 8;

        Loom::LoomRpcHeader header;
        if(!header.ParseFromArray(header_data, static_cast<int>(header_size))){
            error_ = true;
            buffer_.clear();
            return false;
        }

        if(header.args_size() != args_size){
            error_ = true;
            buffer_.clear();
            return false;
        }

        LoomDecodedFrame frame;
        frame.header = std::move(header);
        const char* args_data = header_data + header_size;

        frame.args.assign(args_data,static_cast<std::size_t>(args_size));

        frames->push_back(std::move(frame));
        buffer_.erase(0,frame_size);
    }
}

bool LoomFrameDecoder::has_error() const
{
    return error_;
}

std::size_t LoomFrameDecoder::buffered_bytes() const
{
    return buffer_.size();
}

void LoomFrameDecoder::Reset()
{
    buffer_.clear();
    error_ = false;
}
