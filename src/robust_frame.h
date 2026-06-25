#pragma once

#ifndef ROBUST_FRAME_H
#define ROBUST_FRAME_H

#include <Stream.h>
#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "crc8.h"

namespace robust_frame {
constexpr inline size_t MaxSerializedLength(size_t data_length) noexcept { return 1 + (data_length + 1) * 2 + 1; }

uint8_t* Serialize(const uint8_t* data, size_t length, uint8_t* output, size_t* output_length) noexcept;
void Serialize(const uint8_t* data, size_t length, Stream& stream) noexcept;

class Parser {
 public:
  explicit Parser(size_t max_payload_size) noexcept;
  ~Parser() noexcept;
  void Reset() noexcept;
  void Process(uint8_t byte) noexcept;
  bool is_complete() const noexcept { return state_ == State::kFrameParsed; }
  const uint8_t* data() const noexcept { return data_; }
  size_t data_length() const noexcept { return data_length_; }

 private:
  enum class State {
    kSyncHeader,
    kCollectData,
    kUnescape,
    kFrameParsed,
  };

  Parser(const Parser&) = delete;
  Parser& operator=(const Parser&) = delete;

  const size_t max_payload_size_ = 0;
  State state_ = State::kSyncHeader;
  uint8_t* const data_ = nullptr;
  size_t data_length_ = 0;
};
}  // namespace robust_frame
#endif
