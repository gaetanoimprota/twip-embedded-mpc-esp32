/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * mpcmoveCodeGeneration.h
 *
 * Code generation for function 'mpcmoveCodeGeneration'
 *
 */

#ifndef MPCMOVECODEGENERATION_H
#define MPCMOVECODEGENERATION_H

/* Include files */
#include "rtwtypes.h"
#include "twip_mpc_step_types.h"
#include <stddef.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Function Declarations */
float mpcmoveCodeGeneration(struct5_T *statedata,
                            const float onlinedata_signals_ref[4]);

#ifdef __cplusplus
}
#endif

#endif
/* End of code generation (mpcmoveCodeGeneration.h) */
