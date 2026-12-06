/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * norm.c
 *
 * Code generation for function 'norm'
 *
 */

/* Include files */
#include "norm.h"
#include "rt_nonfinite.h"
#include <math.h>

/* Function Definitions */
float b_norm(const float x[7])
{
  float absxk;
  float scale;
  float t;
  float y;
  int k;
  y = 0.0F;
  scale = 1.29246971E-26F;
  for (k = 0; k < 7; k++) {
    absxk = (float)fabs(x[k]);
    if (absxk > scale) {
      t = scale / absxk;
      y = y * t * t + 1.0F;
      scale = absxk;
    } else {
      t = absxk / scale;
      y += t * t;
    }
  }
  return scale * (float)sqrt(y);
}

/* End of code generation (norm.c) */
