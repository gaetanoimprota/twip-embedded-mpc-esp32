/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * twip_mpc_step_initialize.c
 *
 * Code generation for function 'twip_mpc_step_initialize'
 *
 */

/* Include files */
#include "twip_mpc_step_initialize.h"
#include "rt_nonfinite.h"
#include "twip_mpc_step.h"
#include "twip_mpc_step_data.h"

/* Function Definitions */
void twip_mpc_step_initialize(void)
{
  rt_InitInfAndNaN();
  twip_mpc_step_init();
  isInitialized_twip_mpc_step = true;
}

/* End of code generation (twip_mpc_step_initialize.c) */
