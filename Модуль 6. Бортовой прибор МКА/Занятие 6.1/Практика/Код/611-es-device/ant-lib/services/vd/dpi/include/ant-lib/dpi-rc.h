#pragma once

/*
 * Return codes of a device interface.
 *
 * A method returns DPI_OK or a negated code from this list. A code says what
 * the caller can do about it, not what happened underneath: a driver folds
 * whatever its runtime reported into one of these and logs the detail itself.
 */

enum
{
    DPI_OK = 0,

    DPI_ERR_Pending      = 1, // the answer is not in yet, repeat the same call
    DPI_ERR_Timeout      = 2, // the question ran out, no answer will come
    DPI_ERR_NoData       = 3, // no value has arrived yet
    DPI_ERR_Failed       = 4, // the device ran the call and did not manage
    DPI_ERR_Incompatible = 5, // the device does not agree this is the same declaration
    DPI_ERR_Unsupported  = 6, // this driver does not do that
    DPI_ERR_NotInited    = 7, // the driver cannot even try
    DPI_ERR_InvInput     = 8, // the arguments of the call
    DPI_ERR_Unreachable  = 9, // the call went out and did not get there
    DPI_ERR_NotAssigned  = 10, // nothing implements this: the object was never handed over
};
