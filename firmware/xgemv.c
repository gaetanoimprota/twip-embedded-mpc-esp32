/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * xgemv.c
 *
 * Code generation for function 'xgemv'
 *
 */

/* Include files */
#include "xgemv.h"
#include "rt_nonfinite.h"
#include <string.h>

/* Function Declarations */
static int div_nzp_s32_floor(int numerator);

/* Function Definitions */
static int div_nzp_s32_floor(int numerator)
{
  unsigned int absNumerator;
  int quotient;
  unsigned int tempAbsQuotient;
  boolean_T quotientNeedsNegation;
  if (numerator < 0) {
    absNumerator = ~(unsigned int)numerator + 1U;
  } else {
    absNumerator = (unsigned int)numerator;
  }
  quotientNeedsNegation = (numerator < 0);
  tempAbsQuotient = absNumerator / 7U;
  if (quotientNeedsNegation) {
    absNumerator %= 7U;
    if (absNumerator > 0U) {
      tempAbsQuotient++;
    }
    quotient = -(int)tempAbsQuotient;
  } else {
    quotient = (int)tempAbsQuotient;
  }
  return quotient;
}

void xgemv(int m, int n, const float A[49], int ia0, const float x[49], int ix0,
           float y[7])
{
  float c;
  int i;
  int i1;
  int ia;
  int iac;
  if (n != 0) {
    i = (unsigned char)n;
    memset(&y[0], 0, (unsigned int)i * sizeof(float));
    i = ia0 + 7 * (n - 1);
    for (iac = ia0; iac <= i; iac += 7) {
      c = 0.0F;
      i1 = iac + m;
      for (ia = iac; ia < i1; ia++) {
        c += A[ia - 1] * x[((ix0 + ia) - iac) - 1];
      }
      i1 = div_nzp_s32_floor(iac - ia0);
      y[i1] += c;
    }
  }
}

/* End of code generation (xgemv.c) */
