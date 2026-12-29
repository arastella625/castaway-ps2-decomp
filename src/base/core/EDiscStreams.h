#ifndef BASE_CORE_EDISCSTREAMS_H
#define BASE_CORE_EDISCSTREAMS_H

// PS2 only: the sound streams that read from the disc. Names ours.
struct EDiscStreams {
    bool Init(int a, int b); // 0x42E940
    void WaitForReads();     // 0x439C28  until they are done with the disc
};
extern EDiscStreams _discStreams; // 0x596E90

#endif
