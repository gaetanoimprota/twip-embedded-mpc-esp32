/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * qpkwik.h
 *
 * Code generation for function 'qpkwik'
 *
 */

#ifndef QPKWIK_H
#define QPKWIK_H

/* Include files */
#include "rtwtypes.h"
#include <stddef.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Function Declarations */
int qpkwik(const float Linv[49], const float Hinv[49], const float f[7],
           const float Ac[924], const float b[132], boolean_T iA[132],
           float x[7], float lambda[132]);

#ifdef __cplusplus
}
#endif

#endif
/* End of code generation (qpkwik.h) */
