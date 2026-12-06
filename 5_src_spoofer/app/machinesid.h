#ifndef RS_MACHINESID_H_INCLUDED
#define RS_MACHINESID_H_INCLUDED

#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MachineSid lives in HKLM\SAM\SAM\Domains\Account\V, which is only readable
 * and writable as SYSTEM. These commands elevate through a one-shot scheduled
 * task and are journaled so the original SID can be restored. The worker saves
 * the complete original value to msid.bak before the first write and restores
 * that value; a successful apply also syncs account SIDs, groups and ProfileList
 * so administrator / UAC keep working after a reboot. */
int rs_msid_command(int argc, wchar_t** argv);

/* -1 unknown, 0 original, 1 spoofed. */
int rs_msid_state(void);

#ifdef __cplusplus
}
#endif

#endif
