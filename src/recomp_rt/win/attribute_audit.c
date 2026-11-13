/* Retained ABI for generated callbacks. The old named-player diagnostic
 * snapshots are retired: no scans, allocations or audit lines in the log. */
#include "historical_attributes.h"
void rt_attribute_audit(const char *stage) { (void)stage; }
