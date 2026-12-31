/* Linux: RTSS is a program of Windows, so its calls do nothing here. */
#include "../gnos.h"

uint32_t gnos_modifiers(void) { return 0; }
int32_t gnos_front_elevated(void) { return 0; }
uint32_t gnos_front_pid(void) { return 0; }
int32_t gnos_send_key(uint32_t modifiers, uint32_t key) {
    (void)modifiers;
    (void)key;
    return GNOS_ERR_UNSUPPORTED;
}
