#pragma once
#include <stdint.h>
#include "MotionModel.h"
namespace Demo {
constexpr uint32_t MAGIC=0x534D5031; // separate from V4 swarm protocol
// One fixed peer; gateway sends same command repeatedly as a heartbeat.
struct __attribute__((packed)) Command {uint32_t magic,session,id,duration;uint8_t op;};
struct __attribute__((packed)) Status {uint32_t magic,robotBoot,session,id,seq,elapsed,duration;uint8_t op,state,reason;float x,y,heading,path,moved,turned;};
static_assert(sizeof(Command)==17,"wire size");
static_assert(sizeof(Status)==55,"wire size");
inline bool valid(const Command &c,uint32_t limit){return c.magic==MAGIC&&c.session&&c.id&&c.op<=HOME&&((c.op==STOP||c.op==HOME)?c.duration==0:(c.duration>0&&c.duration<=limit));}
}
