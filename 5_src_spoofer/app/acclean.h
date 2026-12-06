#ifndef FELONIOUS_ACCLEAN_H
#define FELONIOUS_ACCLEAN_H

/* Anti-cheat conflict cleanup (Rob Run / EAC 403 pre-flight).
 * Counts drivers and processes that commonly trigger SecurityViolation. */

int rs_ac_audit(void);
int rs_ac_clean(void);

#endif