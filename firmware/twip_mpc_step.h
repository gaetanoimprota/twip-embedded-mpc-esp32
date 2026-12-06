/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * twip_mpc_step.h
 *
 * Code generation for function 'twip_mpc_step'
 *
 */

#ifndef TWIP_MPC_STEP_H
#define TWIP_MPC_STEP_H

/* Include files */
#include "rtwtypes.h"
#include <stddef.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Function Declarations */
extern float twip_mpc_step(const float x_meas[4], const float ref[4]);

void twip_mpc_step_init(void);

#ifdef __cplusplus
}
#endif

#endif
/* End of code generation (twip_mpc_step.h) */
