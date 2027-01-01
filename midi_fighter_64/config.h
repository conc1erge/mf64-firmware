// Configuration functions for DJTechTools Midifighter 64 (2026 reconstruction)

#ifndef _CONFIG_H_INCLUDED
#define _CONFIG_H_INCLUDED

#include <stdint.h>

void config_setup(void);
void send_config_data(void);

// Functions needed from elsewhere
extern void change_bank(uint8_t this_bank);
extern void send_change_bank_notification(uint8_t this_bank);
extern void Midifighter_GetIncomingUsbMidiMessages(void);

#endif // _CONFIG_H_INCLUDED
