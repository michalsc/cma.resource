#ifndef RESOURCES_CMA_H
#define RESOURCES_CMA_H
/*
**	$VER: cma.h 1.1
**
**	Public definitions of "cma.resource", the zone of uncached contiguous memory of the Raspberry Pi
**	(PiStorm / Emu68). The vector offsets are in the FD and the sfd. See Autodocs/cma.doc.
**
*/

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

#define CMANAME "cma.resource"

/* The zone in the device tree: the node below /reserved-memory with this "compatible" */
#define CMA_DT_COMPATIBLE "emu68,cma"

/* CMA_AllocAligned(): a larger alignment is taken as this one */
#define CMA_MAX_ALIGNMENT       (0x200000UL)

#endif /* RESOURCES_CMA_H */
