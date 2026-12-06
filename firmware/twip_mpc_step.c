/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * twip_mpc_step.c
 *
 * Code generation for function 'twip_mpc_step'
 *
 */

/* Include files */
#include "twip_mpc_step.h"
#include "mpcmoveCodeGeneration.h"
#include "rt_nonfinite.h"
#include "twip_mpc_step_data.h"
#include "twip_mpc_step_initialize.h"
#include "twip_mpc_step_types.h"

/* Variable Definitions */
static struct5_T stateData;

/* Function Definitions */
float twip_mpc_step(const float x_meas[4], const float ref[4])
{
  if (!isInitialized_twip_mpc_step) {
    twip_mpc_step_initialize();
  }
  stateData.Plant[0] = x_meas[0];
  stateData.Plant[1] = x_meas[1];
  stateData.Plant[2] = x_meas[2];
  stateData.Plant[3] = x_meas[3];
  return mpcmoveCodeGeneration(&stateData, ref);
}

void twip_mpc_step_init(void)
{
  static const struct5_T r = {
      {0.0F, 0.0F, 0.0F, 0.0F}, /* Plant */
      0.0F,                     /* LastMove */
      {false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false, false, false, false, false, false, false, false, false,
       false, false} /* iA */
  };
  stateData = r;
}

/* End of code generation (twip_mpc_step.c) */
