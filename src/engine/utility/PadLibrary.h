#ifndef ENGINE_UTILITY_PADLIBRARY_H
#define ENGINE_UTILITY_PADLIBRARY_H

// Sony's pad library, by its own names: what each call is given and returns fits only them.
extern "C" {
int scePadInit(int mode);                                      // 0x479260
int scePadEnd();                                               // 0x4794F0
int scePadPortOpen(int port, int slot, void *buffer);          // 0x4796B8
int scePadPortClose(int port, int slot);                       // 0x4798A0
int scePadRead(int port, int slot, unsigned char *data);       // 0x479AB0
int scePadGetState(int port, int slot);                        // 0x479B28  6 stable, 2 another kind of pad
int scePadGetReqState(int port, int slot);                     // 0x479C60  0 when the last request is done
int scePadInfoAct(int port, int slot, int actuator, int term); // 0x479CC0
int scePadInfoMode(int port, int slot, int term, int index);   // 0x479DE0  7 for a DualShock
int scePadSetMainMode(int port, int slot, int mode, int lock); // 0x479F18
int scePadSetActDirect(int port, int slot, const unsigned char *data);  // 0x479FD0
int scePadSetActAlign(int port, int slot, const unsigned char *data);   // 0x47A098
}

#endif
