
#include <common/compiler.h>

#include <exec/types.h>
#include <exec/execbase.h>
#include <proto/exec.h>
#include <proto/expansion.h>
#include <proto/devicetree.h>

#include <libraries/configregs.h>
#include <libraries/configvars.h>
#include <resources/cma.h>

#include "cma.h"

extern UBYTE rom_end;
extern const char deviceName[];
extern const char deviceIdString[];

APTR Init(REGARG(struct ExecBase *SysBase, "a6"))
{
    struct CMABase *CMABase = NULL;
    struct ExpansionBase *ExpansionBase = NULL;
    struct CurrentBinding binding;
    BOOL success = FALSE;

    APTR base_pointer = NULL;

    binding.cb_ConfigDev = NULL;

    ExpansionBase = (struct ExpansionBase *)OpenLibrary("expansion.library", 0);

    if (ExpansionBase != NULL)
    {
        GetCurrentBinding(&binding, sizeof(binding));
    }

    base_pointer = AllocMem(BASE_NEG_SIZE + BASE_POS_SIZE, MEMF_PUBLIC | MEMF_CLEAR);

    if (base_pointer)
    {
        ULONG relFuncTable[NUMBER_OF_FUNCTIONS + 1];

        relFuncTable[0] = (ULONG)&L_AllocMem;
        relFuncTable[1] = (ULONG)&L_AllocAligned;
        relFuncTable[2] = (ULONG)&L_ReallocMem;
        relFuncTable[3] = (ULONG)&L_ReallocAligned;
        relFuncTable[4] = (ULONG)&L_FreeMem;
        relFuncTable[5] = (ULONG)&L_Avail;

        relFuncTable[NUMBER_OF_FUNCTIONS] = (ULONG)-1;

        CMABase = (struct CMABase *)((UBYTE *)base_pointer + BASE_NEG_SIZE);
        MakeFunctions(CMABase, relFuncTable, 0);

        CMABase->cma_Node.lib_Node.ln_Type = NT_RESOURCE;
        CMABase->cma_Node.lib_Node.ln_Pri = CMA_PRIORITY;
        CMABase->cma_Node.lib_Node.ln_Name = (STRPTR)deviceName;

        CMABase->cma_Node.lib_NegSize = BASE_NEG_SIZE;
        CMABase->cma_Node.lib_PosSize = BASE_POS_SIZE;
        CMABase->cma_Node.lib_Version = CMA_VERSION;
        CMABase->cma_Node.lib_Revision = CMA_REVISION;
        CMABase->cma_Node.lib_IdString = (STRPTR)deviceIdString;

        CMABase->cma_ExecBase = SysBase;

        InitSemaphore(&CMABase->cma_Lock);

        APTR DeviceTreeBase = OpenResource("devicetree.resource");

        /* The functions which translate addresses came with version 2 */
        if (DeviceTreeBase != NULL && ((struct Library *)DeviceTreeBase)->lib_Version >= 2)
        {
            /* Emu68 lists the zone in /reserved-memory, if the user asked for one. On an error base and size
               are not changed */
            APTR base = NULL;
            ULONG size = 0;

            DT_GetRegAddress(DT_FindKeyByCompatible(NULL, CMA_DT_COMPATIBLE), 0, &base, &size);

            if (base != NULL && size != 0)
            {
                tlsf_add_memory(&CMABase->cma_TLSF, base, size);

                SumLibrary((struct Library*)CMABase);
                AddResource(CMABase);

                if (binding.cb_ConfigDev != NULL)
                {
                    binding.cb_ConfigDev->cd_Flags &= ~CDF_CONFIGME;
                    binding.cb_ConfigDev->cd_Driver = CMABase;
                }

                success = TRUE;
            }
        }
    }

    /* If anything failed, clean up now */
    if (!success) {
        if (base_pointer)
            FreeMem(base_pointer, BASE_NEG_SIZE + BASE_POS_SIZE);
        CMABase = NULL;
    }

    if (ExpansionBase != NULL)
        CloseLibrary((struct Library*)ExpansionBase);

    return CMABase;
}
