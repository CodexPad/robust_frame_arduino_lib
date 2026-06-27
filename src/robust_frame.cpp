#include "robust_frame.h"

namespace robust_frame {
namespace {

/**
 * 帧头
 */
constexpr uint8_t kFrameHeader = 0xAA;

/**
 * 帧尾
 */
constexpr uint8_t kFrameFooter = 0x55;

/**
 * 转义字符
 */
constexpr uint8_t kEscapeChar = 0xDB;

/**
 * 转义运算符
 */
constexpr uint8_t kXorEscape = 0x20;

/**
# magic: 1 bytes
# data: n bytes
# checksum: 1 bytes
*/
#pragma pack(push, 1)
struct FrameStart {
  uint8_t header;
};

struct FrameEnd {
  uint8_t crc8;
  uint8_t footer;
};
#pragma pack(pop)

void Escape(const uint8_t* data, const uint8_t data_length, uint8_t* buffer, size_t* offset) {
  for (size_t i = 0; i < data_length; ++i) {
    if (data[i] == kFrameHeader || data[i] == kFrameFooter || data[i] == kEscapeChar) {
      buffer[(*offset)++] = kEscapeChar;
      buffer[(*offset)++] = data[i] ^ kXorEscape;
    } else {
      buffer[(*offset)++] = data[i];
    }
  }
}

void Escape(const uint8_t* data, const uint8_t data_length, Stream& stream) {
  for (size_t i = 0; i < data_length; ++i) {
    if (data[i] == kFrameHeader || data[i] == kFrameFooter || data[i] == kEscapeChar) {
      stream.write(kEscapeChar);
      stream.write(data[i] ^ kXorEscape);
    } else {
      stream.write(data[i]);
    }
  }
}

size_t MaxSerializedLength(size_t data_length) noexcept {
  return 1                   // header
         + (data_length + 1  // +1 for crc
            ) * 2 +
         1  // footer
      ;
}
}  // namespace

void Serialize(const uint8_t* data, const size_t length, Stream& stream) noexcept {
  const auto crc = crc8::Calculate(data, length);
  stream.write(kFrameHeader);
  Escape(data, length, stream);
  Escape(&crc, 1, stream);
  stream.write(kFrameFooter);
}

ByteBuffer Serialize(const uint8_t* data, const size_t length) noexcept {
  ByteBuffer buffer = ByteBuffer(MaxSerializedLength(length));
  size_t buffer_length = 0;
  const auto crc = crc8::Calculate(data, length);

  buffer[buffer_length++] = kFrameHeader;
  Escape(data, length, buffer.data(), &buffer_length);
  Escape(&crc, 1, buffer.data(), &buffer_length);
  buffer[buffer_length++] = kFrameFooter;
  buffer.set_length(buffer_length);
  return buffer;
}

Parser::Parser(const size_t max_payload_size) noexcept
    : max_payload_size_(max_payload_size),
      data_(new uint8_t[max_payload_size + 1]  // +1 for CRC
      ) {}

Parser::~Parser() noexcept { delete[] data_; }

void Parser::Reset() {
  data_length_ = 0;
  state_ = State::kSyncHeader;
}

void Parser::Process(const uint8_t byte) {
  switch (state_) {
    case State::kSyncHeader: {
      if (data_length_ != 0) {
        Reset();
      }
      if (byte == kFrameHeader) {
        state_ = State::kCollectData;
      }
      break;
    }
    case State::kCollectData: {
      if (byte == kFrameFooter) {
        constexpr size_t kMinUnescapedSize = 2;
        if (data_length_ >= kMinUnescapedSize) {
          const uint8_t received_crc = data_[data_length_ - 1];
          const uint8_t calculated_crc = crc8::Calculate(data_, data_length_ - 1);
          if (received_crc == calculated_crc) {
            --data_length_;
            state_ = State::kFrameParsed;
          } else {
            Reset();
            return;
          }
        }
      } else if (byte == kFrameHeader || data_length_ == max_payload_size_ + 1) {
        Reset();
        Process(byte);
      } else if (byte == kEscapeChar) {
        state_ = State::kUnescape;
      } else {
        data_[data_length_++] = byte;
      }
      break;
    }
    case State::kUnescape: {
      const uint8_t unescaped_byte = byte ^ kXorEscape;
      if (unescaped_byte != kFrameHeader && unescaped_byte != kFrameFooter && unescaped_byte != kEscapeChar) {
        Reset();
        Process(byte);
      } else {
        data_[data_length_++] = unescaped_byte;
        state_ = State::kCollectData;
      }
      break;
    }
    case State::kFrameParsed: {
      Reset();
      Process(byte);
      break;
    }
    default: {
      break;
    }
  }
}
}  // namespace robust_frame