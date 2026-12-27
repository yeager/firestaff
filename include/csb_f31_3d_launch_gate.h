#ifndef FIRESTAFF_CSB_F31_3D_LAUNCH_GATE_H
#define FIRESTAFF_CSB_F31_3D_LAUNCH_GATE_H

#include "asset_status_m12.h"

/* Evaluate the selected CSB edition. The caller also checks that the
 * platform's OpenGL presenter was built. */
int csb_f31_3d_launch_available(const M12_AssetStatus *status,
                                int selected_version, int architecture);

#endif
