/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

/**
 * @file audio.c
 * @brief NEMU音频设备实现
 */

#include <common.h>
#include <device/map.h>
#include <SDL2/SDL.h>

// 音频寄存器偏移
enum {
  reg_freq,      // 采样频率
  reg_channels,  // 通道数
  reg_samples,   // 缓冲区大小
  reg_sbuf_size, // 流缓冲区大小
  reg_init,      // 初始化触发
  reg_count,     // 当前数据量
  nr_reg         // 寄存器总数
};

// 全局音频状态
static uint8_t *sbuf = NULL;                    // 音频环形缓冲区
static uint32_t *audio_base = NULL;              // MMIO寄存器基址
static volatile int audio_read_pos = 0;          // 读指针
static volatile int audio_write_pos = 0;         // 写指针
static int audio_buf_size = 0;                   // 缓冲区大小
static SDL_AudioDeviceID audio_device = 0;       // SDL设备句柄
static volatile bool audio_ready = false;        // 音频就绪标志

static int audio_buffer_count();

// SDL音频回调函数：从环形缓冲区读取音频数据
static void audio_callback(void *userdata, uint8_t *stream, int len) {
  memset(stream, 0, len);  // 默认输出静音

  if (!audio_ready || audio_read_pos == audio_write_pos) {
    return;  // 音频未就绪或缓冲区为空
  }

  // 计算可用数据量
  int available;
  if (audio_write_pos > audio_read_pos) {
    available = audio_write_pos - audio_read_pos;
  } else {
    available = audio_buf_size - audio_read_pos;
  }

  int nread = (available < len) ? available : len;

  if (nread > 0) {
    memcpy(stream, sbuf + audio_read_pos, nread);
    audio_read_pos = (audio_read_pos + nread) % audio_buf_size;
  }
}

// MMIO寄存器访问处理
static void audio_io_handler(uint32_t offset, int len, bool is_write) {
  if (!is_write) {
    switch (offset) {
      case reg_sbuf_size * 4:
        audio_base[reg_sbuf_size] = audio_buf_size;
        break;
      case reg_count * 4:
        audio_base[reg_count] = audio_buffer_count();
        break;
    }
    return;
  }

  switch (offset) {
    case reg_freq * 4:
    case reg_channels * 4:
    case reg_samples * 4:
      break;

    case reg_init * 4:
      if (audio_base[reg_init] == 1) {
        SDL_AudioSpec want, have;

        want.freq = audio_base[reg_freq];
        want.format = AUDIO_S16SYS;
        want.channels = audio_base[reg_channels];
        want.samples = audio_base[reg_samples];
        want.callback = audio_callback;
        want.userdata = NULL;

        memset(sbuf, 0, audio_buf_size);
        audio_read_pos = 0;
        audio_write_pos = 0;
        audio_ready = false;

        SDL_InitSubSystem(SDL_INIT_AUDIO);
        audio_device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);

        if (audio_device != 0) {
          SDL_PauseAudioDevice(audio_device, 0);
          audio_base[reg_sbuf_size] = audio_buf_size;
          audio_ready = true;
        }
      }
      break;

    default:
      break;
  }
}

// 流缓冲区MMIO处理：将音频数据写入环形缓冲区
static void audio_sbuf_handler(uint32_t offset, int len, bool is_write) {
  if (is_write && audio_device != 0 && audio_ready) {
    int next_write_pos = (audio_write_pos + len) % audio_buf_size;
    int space_available;

    if (audio_read_pos > audio_write_pos) {
      space_available = audio_read_pos - audio_write_pos;
    } else {
      space_available = audio_buf_size - audio_write_pos;
    }

    if (len <= space_available) {
      memcpy(sbuf + audio_write_pos, sbuf + offset, len);
      audio_write_pos = next_write_pos;
    } else if (len < audio_buf_size) {
      int bytes_to_end = audio_buf_size - audio_write_pos;
      memcpy(sbuf + audio_write_pos, sbuf + offset, bytes_to_end);
      memcpy(sbuf, sbuf + offset + bytes_to_end, len - bytes_to_end);
      audio_write_pos = next_write_pos;
    }
  }
}

// 计算环形缓冲区中可读字节数
static int audio_buffer_count() {
  if (audio_write_pos >= audio_read_pos) {
    return audio_write_pos - audio_read_pos;
  } else {
    return audio_buf_size - audio_read_pos + audio_write_pos;
  }
}

// 初始化音频设备
void init_audio() {
  uint32_t space_size = sizeof(uint32_t) * nr_reg;
  audio_base = (uint32_t *)new_space(space_size);

#ifdef CONFIG_HAS_PORT_IO
  add_pio_map ("audio", CONFIG_AUDIO_CTL_PORT, audio_base, space_size, audio_io_handler);
#else
  add_mmio_map("audio", CONFIG_AUDIO_CTL_MMIO, audio_base, space_size, audio_io_handler);
#endif

  sbuf = (uint8_t *)new_space(CONFIG_SB_SIZE);
  memset(sbuf, 0, CONFIG_SB_SIZE);
  audio_buf_size = CONFIG_SB_SIZE;
  audio_base[reg_sbuf_size] = audio_buf_size;

  add_mmio_map("audio-sbuf", CONFIG_SB_ADDR, sbuf, CONFIG_SB_SIZE, audio_sbuf_handler);
}
